#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <algorithm>
#include <cmath>
#include <vector>

// VocalForge: строительные блоки обработки звука.
// Все блоки работают без задержки (latency = 0), поэтому ручка Mix у каждого
// эффекта смешивает сигналы без фазовых проблем.

namespace vf
{
constexpr double kPi = 3.14159265358979323846;

inline float dbToGain (float db) noexcept { return std::pow (10.0f, db * 0.05f); }
inline float gainToDb (float g) noexcept  { return 20.0f * std::log10 (std::max (g, 1.0e-6f)); }
inline float clampf (float v, float lo, float hi) noexcept { return std::min (std::max (v, lo), hi); }

//==============================================================================
// Плавное изменение значения: нет щелчков при включении модуля и автоматизации
struct Smooth
{
    float v = 0.0f, t = 0.0f, c = 0.01f;

    void prepare (double fs, float ms = 15.0f) noexcept { c = 1.0f - std::exp (-1.0f / (0.001f * ms * (float) fs)); }
    void set (float x) noexcept  { t = x; }
    void snap (float x) noexcept { v = t = x; }
    float next() noexcept        { v += (t - v) * c; return v; }
};

//==============================================================================
// Биквадратный фильтр (формулы RBJ Audio EQ Cookbook), стерео, двойная точность
struct Biquad
{
    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
    double z1[2] = { 0.0, 0.0 }, z2[2] = { 0.0, 0.0 };

    void reset() noexcept { z1[0] = z1[1] = z2[0] = z2[1] = 0.0; }

    inline float process (int ch, float in) noexcept
    {
        const double x = (double) in;
        const double y = b0 * x + z1[ch];
        z1[ch] = b1 * x - a1 * y + z2[ch];
        z2[ch] = b2 * x - a2 * y;
        return (float) y;
    }

    static double clampFreq (double f, double fs) noexcept { return std::min (std::max (f, 10.0), fs * 0.45); }

    void set (double nb0, double nb1, double nb2, double a0, double na1, double na2) noexcept
    {
        b0 = nb0 / a0;  b1 = nb1 / a0;  b2 = nb2 / a0;
        a1 = na1 / a0;  a2 = na2 / a0;
    }

    void lowPass (double fs, double f, double q = 0.70710678) noexcept
    {
        f = clampFreq (f, fs);
        const double w = 2.0 * kPi * f / fs, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        set ((1.0 - c) * 0.5, 1.0 - c, (1.0 - c) * 0.5, 1.0 + al, -2.0 * c, 1.0 - al);
    }

    void highPass (double fs, double f, double q = 0.70710678) noexcept
    {
        f = clampFreq (f, fs);
        const double w = 2.0 * kPi * f / fs, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        set ((1.0 + c) * 0.5, -(1.0 + c), (1.0 + c) * 0.5, 1.0 + al, -2.0 * c, 1.0 - al);
    }

    // полосовой фильтр, усиление в центре = 0 дБ
    void bandPass (double fs, double f, double q) noexcept
    {
        f = clampFreq (f, fs);
        const double w = 2.0 * kPi * f / fs, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        set (al, 0.0, -al, 1.0 + al, -2.0 * c, 1.0 - al);
    }

    void peak (double fs, double f, double q, double gainDb) noexcept
    {
        f = clampFreq (f, fs);
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * kPi * f / fs, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        set (1.0 + al * A, -2.0 * c, 1.0 - al * A, 1.0 + al / A, -2.0 * c, 1.0 - al / A);
    }

    void lowShelf (double fs, double f, double gainDb, double q = 0.70710678) noexcept
    {
        f = clampFreq (f, fs);
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * kPi * f / fs, c = std::cos (w), s = std::sin (w);
        const double beta = 2.0 * std::sqrt (A) * (s / (2.0 * q));
        set (A * ((A + 1.0) - (A - 1.0) * c + beta),
             2.0 * A * ((A - 1.0) - (A + 1.0) * c),
             A * ((A + 1.0) - (A - 1.0) * c - beta),
             (A + 1.0) + (A - 1.0) * c + beta,
             -2.0 * ((A - 1.0) + (A + 1.0) * c),
             (A + 1.0) + (A - 1.0) * c - beta);
    }

    void highShelf (double fs, double f, double gainDb, double q = 0.70710678) noexcept
    {
        f = clampFreq (f, fs);
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * kPi * f / fs, c = std::cos (w), s = std::sin (w);
        const double beta = 2.0 * std::sqrt (A) * (s / (2.0 * q));
        set (A * ((A + 1.0) + (A - 1.0) * c + beta),
             -2.0 * A * ((A - 1.0) + (A + 1.0) * c),
             A * ((A + 1.0) + (A - 1.0) * c - beta),
             (A + 1.0) - (A - 1.0) * c + beta,
             2.0 * ((A - 1.0) - (A + 1.0) * c),
             (A + 1.0) - (A - 1.0) * c - beta);
    }
};

//==============================================================================
// Линия задержки с линейной интерполяцией
struct DelayLine
{
    std::vector<float> buf;
    int size = 0, w = 0;

    void prepare (int maxSamples)
    {
        size = std::max (maxSamples, 8) + 4;
        buf.assign ((size_t) size, 0.0f);
        w = 0;
    }

    inline void push (float x) noexcept
    {
        buf[(size_t) w] = x;
        if (++w >= size) w = 0;
    }

    // d: задержка в семплах (дробная). 0 = только что записанный семпл
    inline float read (float d) const noexcept
    {
        d = clampf (d, 0.0f, (float) (size - 3));
        float pos = (float) w - 1.0f - d;
        if (pos < 0.0f) pos += (float) size;
        const int i0 = (int) pos;
        const float fr = pos - (float) i0;
        int i1 = i0 + 1;
        if (i1 >= size) i1 = 0;
        return buf[(size_t) i0] * (1.0f - fr) + buf[(size_t) i1] * fr;
    }
};

//==============================================================================
// Компрессор: стерео-связка, мягкое колено, авто-makeup (половина от сжатия)
struct Compressor
{
    float fs = 44100.0f, gr = 0.0f;   // gr: текущее изменение усиления в дБ (<= 0)

    void prepare (double sr) noexcept { fs = (float) sr; gr = 0.0f; }

    // Возвращает максимальное сжатие в блоке (дБ, число >= 0) для индикатора
    float process (float* l, float* r, int n, float thr, float ratio, float atkMs, float relMs, Smooth& mix) noexcept
    {
        const float aA     = std::exp (-1.0f / (0.001f * std::max (atkMs, 0.05f) * fs));
        const float aR     = std::exp (-1.0f / (0.001f * std::max (relMs, 1.0f) * fs));
        const float slope  = 1.0f / ratio - 1.0f;                       // <= 0
        const float makeup = 0.5f * (-thr) * (1.0f - 1.0f / ratio);
        const float knee   = 6.0f;
        float maxGr = 0.0f;

        for (int i = 0; i < n; ++i)
        {
            const float lvl  = gainToDb (std::max (std::abs (l[i]), std::abs (r[i])));
            const float over = lvl - thr;

            float target = 0.0f;
            if (2.0f * over > knee)
                target = slope * over;
            else if (2.0f * over > -knee)
            {
                const float t = over + knee * 0.5f;
                target = slope * t * t / (2.0f * knee);
            }

            const float a = (target < gr) ? aA : aR;                    // атака, если сжатие растёт
            gr = a * gr + (1.0f - a) * target;
            maxGr = std::max (maxGr, -gr);

            // Mix: x * ((1 - m) + g * m) = параллельное сжатие
            const float g  = dbToGain (gr + makeup);
            const float gm = 1.0f + (g - 1.0f) * mix.next();
            l[i] *= gm;
            r[i] *= gm;
        }
        return maxGr;
    }
};

//==============================================================================
// Де-эссер: убирает энергию из узкой полосы только когда там "шипит"
struct DeEsser
{
    Biquad bp;
    float fs = 44100.0f, gr = 0.0f;   // gr: подавление в дБ (>= 0)

    void prepare (double sr) noexcept { fs = (float) sr; bp.reset(); gr = 0.0f; }

    float process (float* l, float* r, int n, float freq, float thr, float range, Smooth& mix) noexcept
    {
        bp.bandPass ((double) fs, (double) freq, 1.2);
        const float aA = std::exp (-1.0f / (0.0005f * fs));   // 0.5 мс
        const float aR = std::exp (-1.0f / (0.060f * fs));    // 60 мс
        float maxGr = 0.0f;

        for (int i = 0; i < n; ++i)
        {
            const float bl = bp.process (0, l[i]);
            const float br = bp.process (1, r[i]);
            const float lvl = gainToDb (std::max (std::abs (bl), std::abs (br)));

            // 4:1 выше порога, но не больше, чем Range
            const float target = clampf ((lvl - thr) * 0.75f, 0.0f, range);
            const float a = (target > gr) ? aA : aR;
            gr = a * gr + (1.0f - a) * target;
            maxGr = std::max (maxGr, gr);

            // y = x - (1 - g) * полоса. В центре полосы усиление = g
            const float k = (1.0f - dbToGain (-gr)) * mix.next();
            l[i] -= k * bl;
            r[i] -= k * br;
        }
        return maxGr;
    }
};

//==============================================================================
// Сатуратор: 0 = Tape (tanh), 1 = Tube (асимметрия, чётные гармоники), 2 = Crunch
struct Saturator
{
    float fs = 44100.0f;
    float dcX[2] = { 0.0f, 0.0f }, dcY[2] = { 0.0f, 0.0f }, lp[2] = { 0.0f, 0.0f };

    void prepare (double sr) noexcept
    {
        fs = (float) sr;
        for (int c = 0; c < 2; ++c) dcX[c] = dcY[c] = lp[c] = 0.0f;
    }

    void process (float* l, float* r, int n, int type, float driveDb, float toneHz, Smooth& mix) noexcept
    {
        const float g     = dbToGain (driveDb);
        const float comp  = std::pow (g, -0.75f);      // почти ровная громкость при любом Drive
        const float a     = 1.0f - std::exp (-2.0f * (float) kPi * toneHz / fs);
        const float bias  = 0.25f, biasT = std::tanh (bias);
        float* ch[2] = { l, r };

        for (int i = 0; i < n; ++i)
        {
            const float m = mix.next();

            for (int c = 0; c < 2; ++c)
            {
                const float x = ch[c][i];
                float y;

                if (type == 1)
                    y = std::tanh (g * x + bias) - biasT;
                else if (type == 2)
                {
                    const float u = clampf (g * x, -1.0f, 1.0f);
                    y = u - u * u * u / 3.0f;
                }
                else
                    y = std::tanh (g * x);

                // убираем постоянную составляющую, которую даёт асимметрия
                const float d = y - dcX[c] + 0.9985f * dcY[c];
                dcX[c] = y;
                dcY[c] = d;

                lp[c] += a * (d * comp - lp[c]);          // Tone: мягкий срез верха
                ch[c][i] = x + (lp[c] - x) * m;
            }
        }
    }
};

//==============================================================================
// Доублер: две коротких задержки с медленной модуляцией (эффект "второго дубля")
struct Doubler
{
    DelayLine da, db;
    float fs = 44100.0f, pa = 0.0f, pb = 0.33f;

    void prepare (double sr)
    {
        fs = (float) sr;
        da.prepare ((int) (0.1 * sr));
        db.prepare ((int) (0.1 * sr));
        pa = 0.0f;
        pb = 0.33f;
    }

    // Эффект ДОБАВЛЯЕТСЯ к сигналу в out* (как посыл): Mix = громкость дублей
    void process (const float* inL, const float* inR, float* outL, float* outR, int n,
                  float timeMs, float depth, float width, Smooth& mix) noexcept
    {
        const float baseA = timeMs * 0.001f * fs;
        const float baseB = baseA * 1.4f;
        const float dep   = depth * 0.003f * fs;               // до +-3 мс
        const float ia = 0.37f / fs, ib = 0.53f / fs;          // медленные LFO, Гц

        for (int i = 0; i < n; ++i)
        {
            const float in = 0.5f * (inL[i] + inR[i]);
            da.push (in);
            db.push (in);

            const float a = da.read (baseA + dep * std::sin (2.0f * (float) kPi * pa));
            const float b = db.read (baseB + dep * std::sin (2.0f * (float) kPi * pb));
            pa += ia;  if (pa >= 1.0f) pa -= 1.0f;
            pb += ib;  if (pb >= 1.0f) pb -= 1.0f;

            const float m = mix.next() * 0.8f;
            outL[i] += m * (a + (1.0f - width) * b);
            outR[i] += m * (b + (1.0f - width) * a);
        }
    }
};

//==============================================================================
// Эхо: стерео / пинг-понг, фильтр в петле, ducking (эхо тише, пока поёт вокал)
struct Echo
{
    DelayLine dl[2];
    float fs = 44100.0f, timeS = 0.0f, env = 0.0f;
    float lpS[2] = { 0.0f, 0.0f }, hpS[2] = { 0.0f, 0.0f };

    void prepare (double sr)
    {
        fs = (float) sr;
        for (auto& d : dl) d.prepare ((int) (4.5 * sr));
        timeS = 0.0f;
        env = 0.0f;
        for (int c = 0; c < 2; ++c) lpS[c] = hpS[c] = 0.0f;
    }

    int maxSamples() const noexcept { return dl[0].size - 8; }

    void process (const float* inL, const float* inR, float* outL, float* outR, int n,
                  float delaySamples, float fb, float toneHz, float duck, float ping, Smooth& mix) noexcept
    {
        if (timeS < 1.0f) timeS = delaySamples;

        const float aLp = 1.0f - std::exp (-2.0f * (float) kPi * toneHz / fs);
        const float aHp = 1.0f - std::exp (-2.0f * (float) kPi * 150.0f / fs);
        const float tc  = 1.0f - std::exp (-1.0f / (0.08f * fs));    // плавная смена времени
        const float eA  = 1.0f - std::exp (-1.0f / (0.005f * fs));   // ducking: атака 5 мс
        const float eR  = 1.0f - std::exp (-1.0f / (0.25f * fs));    // ducking: возврат 250 мс

        auto filt = [&] (int c, float x)
        {
            lpS[c] += aLp * (x - lpS[c]);          // Tone: тёмные повторы
            hpS[c] += aHp * (lpS[c] - hpS[c]);
            return lpS[c] - hpS[c];                // и без лишнего низа
        };

        for (int i = 0; i < n; ++i)
        {
            timeS += (delaySamples - timeS) * tc;

            const float in = 0.5f * (inL[i] + inR[i]);
            const float yL = dl[0].read (timeS - 1.0f);
            const float yR = dl[1].read (timeS - 1.0f);

            const float lvl = std::abs (in);
            env += (lvl > env ? eA : eR) * (lvl - env);
            const float duckAmt = duck * clampf ((gainToDb (env) + 40.0f) / 20.0f, 0.0f, 1.0f);
            const float wet = (1.0f - duckAmt) * mix.next();

            outL[i] += yL * wet;
            outR[i] += yR * wet;

            const float wL = in + fb * ((1.0f - ping) * yL + ping * yR);
            const float wR = (1.0f - ping) * in + fb * ((1.0f - ping) * yR + ping * yL);
            dl[0].push (filt (0, wL));
            dl[1].push (filt (1, wR));
        }
    }
};

//==============================================================================
// Ревербератор-посыл: пред-задержка, фильтры низа и верха на возврате
struct ReverbSend
{
    juce::Reverb rev;
    DelayLine pre;
    Biquad hp, lp;
    std::vector<float> tl, tr;
    float fs = 44100.0f;

    void prepare (double sr, int maxBlock)
    {
        fs = (float) sr;
        rev.setSampleRate (sr);
        rev.reset();
        pre.prepare ((int) (0.3 * sr));
        hp.reset();
        lp.reset();
        tl.assign ((size_t) std::max (maxBlock, 1), 0.0f);
        tr = tl;
    }

    void process (const float* inL, const float* inR, float* outL, float* outR, int n,
                  float size, float damp, float preMs, float lowCut, float highCut, Smooth& mix)
    {
        if ((int) tl.size() < n)
        {
            tl.resize ((size_t) n);
            tr.resize ((size_t) n);
        }

        juce::Reverb::Parameters p;
        p.roomSize   = size;
        p.damping    = damp;
        p.wetLevel   = 0.33f;
        p.dryLevel   = 0.0f;
        p.width      = 1.0f;
        p.freezeMode = 0.0f;
        rev.setParameters (p);

        const float preS = preMs * 0.001f * fs;
        for (int i = 0; i < n; ++i)
        {
            pre.push (0.5f * (inL[i] + inR[i]));
            tl[(size_t) i] = tr[(size_t) i] = pre.read (preS);
        }

        rev.processStereo (tl.data(), tr.data(), n);

        hp.highPass ((double) fs, (double) lowCut);
        lp.lowPass  ((double) fs, (double) highCut);

        for (int i = 0; i < n; ++i)
        {
            const float m = mix.next();
            outL[i] += m * lp.process (0, hp.process (0, tl[(size_t) i]));
            outR[i] += m * lp.process (1, hp.process (1, tr[(size_t) i]));
        }
    }
};

} // namespace vf
