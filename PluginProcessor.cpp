#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
// Форматирование значений на ручках: "80 Hz", "-2.0 dB", "25 %" ...
namespace
{
enum class Unit { None, dB, Hz, ms, Percent, Ratio };

juce::String fmt (Unit u, float v)
{
    switch (u)
    {
        case Unit::dB:
            if (std::abs (v) < 0.05f) v = 0.0f;
            return juce::String (v, 1) + " dB";
        case Unit::Hz:
            return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " kHz"
                                : juce::String ((int) std::round (v)) + " Hz";
        case Unit::ms:
            return juce::String (v, v < 10.0f ? 1 : 0) + " ms";
        case Unit::Percent:
            return juce::String ((int) std::round (v)) + " %";
        case Unit::Ratio:
            return juce::String (v, 1) + " : 1";
        default:
            return juce::String (v, 2);
    }
}

float parse (const juce::String& t, Unit u)
{
    float v = t.retainCharacters ("-0123456789.").getFloatValue();
    if (u == Unit::Hz && t.containsIgnoreCase ("k"))
        v *= 1000.0f;
    return v;
}

//==============================================================================
// Пресеты: значения, которые отличаются от настроек по умолчанию.
// dlTime: 0 Slap, 1 1/16, 2 1/8, 3 1/8 dotted, 4 1/4, 5 1/4 dotted, 6 1/2
// saType: 0 Tape, 1 Tube, 2 Crunch
struct PresetDef
{
    const char* name;
    std::vector<std::pair<const char*, float>> values;
};

const std::vector<PresetDef>& presetList()
{
    static const std::vector<PresetDef> list =
    {
        { "Старт: базовая цепочка", {} },

        { "Поп: женский вокал", {
            { PID::clHpf, 110 }, { PID::clMud, -3 }, { PID::clHarsh, -1 },
            { PID::c1Thresh, -20 }, { PID::c1Ratio, 2.5f }, { PID::c1Attack, 25 }, { PID::c1Release, 180 },
            { PID::deFreq, 7500 }, { PID::deThresh, -32 }, { PID::deRange, 8 },
            { PID::c2Thresh, -22 }, { PID::c2Ratio, 4 }, { PID::c2Mix, 45 },
            { PID::saType, 1 }, { PID::saDrive, 4 }, { PID::saMix, 20 },
            { PID::toPresence, 2 }, { PID::toAir, 4 },
            { PID::drMix, 18 },
            { PID::dlTime, 2 }, { PID::dlMix, 14 },
            { PID::rvSize, 55 }, { PID::rvPre, 30 }, { PID::rvMix, 14 } } },

        { "Поп: мужской вокал", {
            { PID::clHpf, 80 }, { PID::clMud, -3 },
            { PID::c1Thresh, -20 }, { PID::c1Ratio, 3 },
            { PID::deFreq, 6000 }, { PID::deThresh, -30 }, { PID::deRange, 6 },
            { PID::c2Thresh, -22 }, { PID::c2Ratio, 4 }, { PID::c2Mix, 45 },
            { PID::saType, 0 }, { PID::saDrive, 5 }, { PID::saMix, 22 },
            { PID::toBody, 1.5f }, { PID::toPresence, 2 }, { PID::toAir, 2.5f },
            { PID::drMix, 12 },
            { PID::dlTime, 4 }, { PID::dlFeedback, 25 }, { PID::dlMix, 10 },
            { PID::rvSize, 45 }, { PID::rvMix, 10 } } },

        { "Рэп / хип-хоп", {
            { PID::clHpf, 90 }, { PID::clMud, -3 }, { PID::clHarsh, -1.5f },
            { PID::c1Thresh, -24 }, { PID::c1Ratio, 4 }, { PID::c1Attack, 15 }, { PID::c1Release, 120 },
            { PID::deThresh, -34 }, { PID::deRange, 9 },
            { PID::c2Thresh, -26 }, { PID::c2Ratio, 6 }, { PID::c2Attack, 2 }, { PID::c2Release, 60 }, { PID::c2Mix, 60 },
            { PID::saType, 1 }, { PID::saDrive, 8 }, { PID::saMix, 30 },
            { PID::toBody, 1 }, { PID::toPresence, 2.5f }, { PID::toAir, 3 },
            { PID::drMix, 22 }, { PID::drWidth, 100 },
            { PID::dlTime, 4 }, { PID::dlFeedback, 18 }, { PID::dlDuck, 80 }, { PID::dlMix, 12 },
            { PID::rvSize, 30 }, { PID::rvDamp, 65 }, { PID::rvPre, 15 }, { PID::rvMix, 8 } } },

        { "Рок: мощный вокал", {
            { PID::clHpf, 100 }, { PID::clMud, -3 }, { PID::clHarsh, -2 },
            { PID::c1Thresh, -22 }, { PID::c1Ratio, 3.5f },
            { PID::c2Thresh, -24 }, { PID::c2Ratio, 8 }, { PID::c2Attack, 1.5f }, { PID::c2Release, 70 }, { PID::c2Mix, 70 },
            { PID::saType, 2 }, { PID::saDrive, 10 }, { PID::saMix, 28 },
            { PID::toBody, 1 }, { PID::toPresence, 3 }, { PID::toAir, 2 },
            { PID::drMix, 20 },
            { PID::dlTime, 0 }, { PID::dlFeedback, 15 }, { PID::dlMix, 10 },
            { PID::rvSize, 60 }, { PID::rvMix, 14 } } },

        { "Речь / подкаст", {
            { PID::clHpf, 90 }, { PID::clMud, -4 },
            { PID::c1Thresh, -22 }, { PID::c1Ratio, 3 },
            { PID::deThresh, -30 },
            { PID::c2Thresh, -24 }, { PID::c2Ratio, 4 }, { PID::c2Mix, 40 },
            { PID::saDrive, 3 }, { PID::saMix, 10 },
            { PID::toBody, 1 }, { PID::toPresence, 2 }, { PID::toAir, 1.5f },
            { PID::drMix, 0 }, { PID::dlMix, 0 }, { PID::rvMix, 0 } } },

        { "Lo-fi: тёмный и тёплый", {
            { PID::clHpf, 120 },
            { PID::c1Thresh, -24 }, { PID::c1Ratio, 4 },
            { PID::saType, 0 }, { PID::saDrive, 12 }, { PID::saTone, 5000 }, { PID::saMix, 45 },
            { PID::toBody, 2 }, { PID::toPresence, -1 }, { PID::toAir, -4 },
            { PID::drMix, 10 },
            { PID::dlTime, 5 }, { PID::dlFeedback, 35 }, { PID::dlTone, 2500 }, { PID::dlMix, 18 },
            { PID::rvSize, 65 }, { PID::rvDamp, 80 }, { PID::rvMix, 18 } } },
    };
    return list;
}
} // namespace

//==============================================================================
VocalForgeProcessor::VocalForgeProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VocalForge", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout VocalForgeProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto addF = [&layout] (const char* id, const char* name, float lo, float hi, float def,
                           Unit u, float centre = 0.0f)
    {
        juce::NormalisableRange<float> range (lo, hi);
        if (centre > 0.0f)
            range.setSkewForCentre (centre);

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, range, def,
            juce::AudioParameterFloatAttributes()
                .withStringFromValueFunction ([u] (float v, int) { return fmt (u, v); })
                .withValueFromStringFunction ([u] (const juce::String& t) { return parse (t, u); })));
    };

    auto addB = [&layout] (const char* id, const char* name, bool def)
    {
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def));
    };

    auto addC = [&layout] (const char* id, const char* name, juce::StringArray items, int def)
    {
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, items, def));
    };

    using namespace PID;

    // Общие
    addF (inGain,    "Input",       -24, 24,  0,   Unit::dB);
    addF (outGain,   "Output",      -24, 24,  0,   Unit::dB);
    addF (masterMix, "Master Mix",    0, 100, 100, Unit::Percent);
    addF (ceiling,   "Ceiling",     -12, 0,  -1,   Unit::dB);

    // 1 Clean
    addB (clOn,    "Clean On", true);
    addF (clHpf,   "Clean Low Cut", 20, 400, 80, Unit::Hz, 100.0f);
    addF (clMud,   "Clean Mud",    -12, 0, -2, Unit::dB);
    addF (clHarsh, "Clean Harsh",  -12, 0,  0, Unit::dB);
    addF (clMix,   "Clean Mix",      0, 100, 100, Unit::Percent);

    // 2 Leveler
    addB (c1On,      "Leveler On", true);
    addF (c1Thresh,  "Leveler Threshold", -60, 0, -18, Unit::dB);
    addF (c1Ratio,   "Leveler Ratio",       1, 20, 2.5f, Unit::Ratio, 4.0f);
    addF (c1Attack,  "Leveler Attack",   0.1f, 100, 25, Unit::ms, 10.0f);
    addF (c1Release, "Leveler Release",    10, 1000, 200, Unit::ms, 150.0f);
    addF (c1Mix,     "Leveler Mix",         0, 100, 100, Unit::Percent);

    // 3 De-ess
    addB (deOn,     "De-Ess On", true);
    addF (deFreq,   "De-Ess Frequency", 3000, 12000, 7000, Unit::Hz, 6500.0f);
    addF (deThresh, "De-Ess Threshold",  -60, 0, -30, Unit::dB);
    addF (deRange,  "De-Ess Range",        0, 18, 6, Unit::dB);
    addF (deMix,    "De-Ess Mix",          0, 100, 100, Unit::Percent);

    // 4 Punch
    addB (c2On,      "Punch On", true);
    addF (c2Thresh,  "Punch Threshold", -60, 0, -20, Unit::dB);
    addF (c2Ratio,   "Punch Ratio",       1, 20, 4, Unit::Ratio, 5.0f);
    addF (c2Attack,  "Punch Attack",   0.1f, 100, 4, Unit::ms, 10.0f);
    addF (c2Release, "Punch Release",    10, 1000, 80, Unit::ms, 150.0f);
    addF (c2Mix,     "Punch Mix",         0, 100, 50, Unit::Percent);

    // 5 Saturation
    addB (saOn,    "Saturation On", true);
    addC (saType,  "Saturation Type", { "Tape", "Tube", "Crunch" }, 0);
    addF (saDrive, "Saturation Drive", 0, 24, 6, Unit::dB);
    addF (saTone,  "Saturation Tone", 1000, 20000, 12000, Unit::Hz, 6000.0f);
    addF (saMix,   "Saturation Mix",   0, 100, 20, Unit::Percent);

    // 6 Tone
    addB (toOn,       "Tone On", true);
    addF (toBody,     "Tone Body",     -9, 9, 0,    Unit::dB);
    addF (toPresence, "Tone Presence", -9, 9, 1.5f, Unit::dB);
    addF (toAir,      "Tone Air",      -9, 9, 2.5f, Unit::dB);
    addF (toMix,      "Tone Mix",       0, 100, 100, Unit::Percent);

    // 7 Doubler
    addB (drOn,    "Doubler On", true);
    addF (drTime,  "Doubler Time",   8, 45, 22, Unit::ms);
    addF (drDepth, "Doubler Depth",  0, 100, 50, Unit::Percent);
    addF (drWidth, "Doubler Width",  0, 100, 80, Unit::Percent);
    addF (drMix,   "Doubler Mix",    0, 100, 15, Unit::Percent);

    // 8 Delay
    addB (dlOn,       "Delay On", true);
    addC (dlTime,     "Delay Time", { "Slap", "1/16", "1/8", "1/8 dotted", "1/4", "1/4 dotted", "1/2" }, 2);
    addF (dlFeedback, "Delay Feedback",  0, 90, 28, Unit::Percent);
    addF (dlTone,     "Delay Tone",    500, 16000, 5000, Unit::Hz, 4000.0f);
    addF (dlDuck,     "Delay Duck",      0, 100, 70, Unit::Percent);
    addF (dlPing,     "Delay Ping-Pong", 0, 100, 50, Unit::Percent);
    addF (dlMix,      "Delay Mix",       0, 100, 12, Unit::Percent);

    // 9 Reverb
    addB (rvOn,   "Reverb On", true);
    addF (rvSize, "Reverb Size",      0, 100, 50, Unit::Percent);
    addF (rvDamp, "Reverb Damping",   0, 100, 55, Unit::Percent);
    addF (rvPre,  "Reverb Pre-delay", 0, 200, 25, Unit::ms);
    addF (rvLow,  "Reverb Low Cut",  20, 800, 250, Unit::Hz, 200.0f);
    addF (rvHigh, "Reverb High Cut", 2000, 20000, 9000, Unit::Hz, 8000.0f);
    addF (rvMix,  "Reverb Mix",       0, 100, 12, Unit::Percent);

    return layout;
}

float VocalForgeProcessor::param (const char* id) const noexcept
{
    if (auto* p = apvts.getRawParameterValue (id))
        return p->load();
    return 0.0f;
}

//==============================================================================
void VocalForgeProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;

    for (auto* s : { &sInGain, &sOutGain, &sMaster, &mClean, &mLeveler, &mDeEss, &mPunch,
                     &mSat, &mTone, &mDoubler, &mEcho, &mReverb })
        s->prepare (sr);

    comp1.prepare (sr);
    comp2.prepare (sr);
    deess.prepare (sr);
    sat.prepare (sr);
    doubler.prepare (sr);
    echo.prepare (sr);
    reverb.prepare (sr, samplesPerBlock);

    for (auto* b : { &hp1, &hp2, &mud, &harsh, &toneLow, &toneMid, &toneHigh })
        b->reset();

    limGain = 1.0f;
    firstBlock = true;

    dryBuf.setSize (2, juce::jmax (1, samplesPerBlock));
    sendBuf.setSize (2, juce::jmax (1, samplesPerBlock));
}

bool VocalForgeProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

//==============================================================================
void VocalForgeProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int n = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2 || n <= 0)
        return;

    if (dryBuf.getNumSamples() < n)  dryBuf.setSize (2, n, false, false, true);
    if (sendBuf.getNumSamples() < n) sendBuf.setSize (2, n, false, false, true);

    float* l = buffer.getWritePointer (0);
    float* r = buffer.getWritePointer (1);

    // ---- Параметры читаем один раз за блок. Выключенный модуль = Mix 0 (с плавным переходом)
    auto setTarget = [this] (vf::Smooth& s, float v) { s.set (v); if (firstBlock) s.snap (v); };
    auto mixOf = [this] (const char* on, const char* mix) { return param (on) > 0.5f ? param (mix) * 0.01f : 0.0f; };

    setTarget (sInGain,  vf::dbToGain (param (PID::inGain)));
    setTarget (sOutGain, vf::dbToGain (param (PID::outGain)));
    setTarget (sMaster,  param (PID::masterMix) * 0.01f);
    setTarget (mClean,   mixOf (PID::clOn, PID::clMix));
    setTarget (mLeveler, mixOf (PID::c1On, PID::c1Mix));
    setTarget (mDeEss,   mixOf (PID::deOn, PID::deMix));
    setTarget (mPunch,   mixOf (PID::c2On, PID::c2Mix));
    setTarget (mSat,     mixOf (PID::saOn, PID::saMix));
    setTarget (mTone,    mixOf (PID::toOn, PID::toMix));
    setTarget (mDoubler, mixOf (PID::drOn, PID::drMix));
    setTarget (mEcho,    mixOf (PID::dlOn, PID::dlMix));
    setTarget (mReverb,  mixOf (PID::rvOn, PID::rvMix));

    // ---- Input gain + измеритель входа
    float inPeak = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float g = sInGain.next();
        l[i] *= g;
        r[i] *= g;
        inPeak = std::max (inPeak, std::max (std::abs (l[i]), std::abs (r[i])));
    }
    meterIn.store (vf::gainToDb (inPeak));

    // Копия входного сигнала для Master Mix (общий баланс сухого/обработанного)
    dryBuf.copyFrom (0, 0, l, n);
    dryBuf.copyFrom (1, 0, r, n);

    // ---- 1 Clean: фильтр низа 24 дБ/окт + срез "мути" и "резкости"
    {
        const float hpf = param (PID::clHpf);
        hp1.highPass (sr, hpf, 0.54119610);
        hp2.highPass (sr, hpf, 1.30656296);
        mud.peak     (sr, 300.0,  1.0, param (PID::clMud));
        harsh.peak   (sr, 3200.0, 1.2, param (PID::clHarsh));

        for (int i = 0; i < n; ++i)
        {
            const float m = mClean.next();
            const float a = l[i], b = r[i];
            const float wa = harsh.process (0, mud.process (0, hp2.process (0, hp1.process (0, a))));
            const float wb = harsh.process (1, mud.process (1, hp2.process (1, hp1.process (1, b))));
            l[i] = a + (wa - a) * m;
            r[i] = b + (wb - b) * m;
        }
    }

    // ---- 2 Leveler (мягкий, медленный компрессор)
    grLeveler.store (comp1.process (l, r, n, param (PID::c1Thresh), param (PID::c1Ratio),
                                    param (PID::c1Attack), param (PID::c1Release), mLeveler));

    // ---- 3 De-ess
    grDeEss.store (deess.process (l, r, n, param (PID::deFreq), param (PID::deThresh),
                                  param (PID::deRange), mDeEss));

    // ---- 4 Punch (быстрый компрессор, обычно с Mix < 100 = параллельная компрессия)
    grPunch.store (comp2.process (l, r, n, param (PID::c2Thresh), param (PID::c2Ratio),
                                  param (PID::c2Attack), param (PID::c2Release), mPunch));

    // ---- 5 Saturation
    sat.process (l, r, n, (int) param (PID::saType), param (PID::saDrive), param (PID::saTone), mSat);

    // ---- 6 Tone: Body (низкая полка), Presence (середина), Air (высокая полка)
    {
        toneLow.lowShelf  (sr, 150.0, param (PID::toBody));
        toneMid.peak      (sr, 3500.0, 0.9, param (PID::toPresence));
        toneHigh.highShelf (sr, 11000.0, param (PID::toAir));

        for (int i = 0; i < n; ++i)
        {
            const float m = mTone.next();
            const float a = l[i], b = r[i];
            const float wa = toneHigh.process (0, toneMid.process (0, toneLow.process (0, a)));
            const float wb = toneHigh.process (1, toneMid.process (1, toneLow.process (1, b)));
            l[i] = a + (wa - a) * m;
            r[i] = b + (wb - b) * m;
        }
    }

    // ---- 7-9: Doubler, Delay и Reverb работают как параллельные посылы
    //      от одного и того же сигнала и добавляются к нему
    sendBuf.copyFrom (0, 0, l, n);
    sendBuf.copyFrom (1, 0, r, n);
    const float* sendL = sendBuf.getReadPointer (0);
    const float* sendR = sendBuf.getReadPointer (1);

    doubler.process (sendL, sendR, l, r, n, param (PID::drTime),
                     param (PID::drDepth) * 0.01f, param (PID::drWidth) * 0.01f, mDoubler);

    // Время эха берём из темпа проекта
    double bpm = 120.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm())
                bpm = *b;
    bpm = juce::jlimit (30.0, 300.0, bpm);

    static constexpr float beats[] = { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f };
    const int div = juce::jlimit (0, 6, (int) param (PID::dlTime));
    const double seconds = (div == 0) ? 0.095 : (double) beats[div] * 60.0 / bpm;
    const float delaySamples = juce::jlimit (32.0f, (float) echo.maxSamples(), (float) (seconds * sr));

    echo.process (sendL, sendR, l, r, n, delaySamples,
                  param (PID::dlFeedback) * 0.01f, param (PID::dlTone),
                  param (PID::dlDuck) * 0.01f, param (PID::dlPing) * 0.01f, mEcho);

    reverb.process (sendL, sendR, l, r, n, param (PID::rvSize) * 0.01f, param (PID::rvDamp) * 0.01f,
                    param (PID::rvPre), param (PID::rvLow), param (PID::rvHigh), mReverb);

    // ---- Выход: Output gain, страховочный лимитер, Master Mix
    const float ceilGain = vf::dbToGain (param (PID::ceiling));
    const float rel  = std::exp (-1.0f / (0.08f * (float) sr));
    const float* dl = dryBuf.getReadPointer (0);
    const float* dr = dryBuf.getReadPointer (1);

    float outPeak = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float og = sOutGain.next();
        float a = l[i] * og, b = r[i] * og;

        const float peak = std::max (std::abs (a), std::abs (b));
        const float need = peak > ceilGain ? ceilGain / peak : 1.0f;
        limGain = need < limGain ? need : need + (limGain - need) * rel;
        a *= limGain;
        b *= limGain;

        const float mm = sMaster.next();
        l[i] = dl[i] + (a - dl[i]) * mm;
        r[i] = dr[i] + (b - dr[i]) * mm;

        outPeak = std::max (outPeak, std::max (std::abs (l[i]), std::abs (r[i])));
    }
    meterOut.store (vf::gainToDb (outPeak));

    firstBlock = false;
}

//==============================================================================
juce::StringArray VocalForgeProcessor::presetNames()
{
    juce::StringArray names;
    for (auto& p : presetList())
        names.add (juce::String::fromUTF8 (p.name));
    return names;
}

void VocalForgeProcessor::loadPreset (int index)
{
    const auto& list = presetList();
    if (index < 0 || index >= (int) list.size())
        return;

    currentPreset = index;

    // Сначала всё по умолчанию (кроме общих уровней, чтобы пресет не сбивал вашу громкость)
    for (auto* p : getParameters())
    {
        if (auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*> (p))
        {
            const juce::String id = withId->paramID;
            if (id == PID::inGain || id == PID::outGain || id == PID::masterMix || id == PID::ceiling)
                continue;
        }
        p->setValueNotifyingHost (p->getDefaultValue());
    }

    for (auto& [id, value] : list[(size_t) index].values)
        if (auto* rp = apvts.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
}

//==============================================================================
void VocalForgeProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
    {
        xml->setAttribute ("preset", currentPreset);
        copyXmlToBinary (*xml, destData);
    }
}

void VocalForgeProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            currentPreset = xml->getIntAttribute ("preset", 0);
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
        }
}

juce::AudioProcessorEditor* VocalForgeProcessor::createEditor()
{
    return new VocalForgeEditor (*this);
}

// Точка входа, которую вызывает хост (FL Studio)
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VocalForgeProcessor();
}
