#pragma once

#include "PluginProcessor.h"

// Текст с кириллицей: строки в исходниках в UTF-8
inline juce::String ru (const char* utf8) { return juce::String::fromUTF8 (utf8); }

//==============================================================================
// Палитра. Цвет несёт смысл: три стадии сведения вокала
//   синий  = чистка и динамика (Clean, Leveler, De-ess, Punch)
//   жёлтый = цвет звука (Saturation, Tone)
//   фиолет = пространство (Doubler, Delay, Reverb)
//   белый  = ручка Mix (она всегда в правом нижнем углу карточки)
namespace Col
{
    inline const juce::Colour bg      { 0xff14161b };
    inline const juce::Colour card    { 0xff1d2027 };
    inline const juce::Colour border  { 0xff2c313c };
    inline const juce::Colour text    { 0xffece8df };
    inline const juce::Colour dim     { 0xff8e96a7 };
    inline const juce::Colour track   { 0xff2c313c };
    inline const juce::Colour fix     { 0xff5aa9e6 };
    inline const juce::Colour warm    { 0xffe8a838 };
    inline const juce::Colour space   { 0xffa78bfa };
    inline const juce::Colour neutral { 0xffb8bfcc };
    inline const juce::Colour mix     { 0xfff2efe9 };
    inline const juce::Colour ledOn   { 0xff7bd88f };
    inline const juce::Colour red     { 0xffff6b6b };
    inline const juce::Colour knobTop { 0xff3a404d };
    inline const juce::Colour knobBot { 0xff22262e };
}

//==============================================================================
class VFLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VFLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                           float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                           bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    juce::Font getLabelFont (juce::Label&) override;
};

//==============================================================================
// Одна ручка: подпись сверху, значение снизу, двойной клик = сброс
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState& s, const char* paramID, const juce::String& labelText,
          bool isMix, juce::Colour accent)
        : text (labelText), mix (isMix)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
        slider.setColour (juce::Slider::rotarySliderFillColourId, isMix ? Col::mix : accent);
        addAndMakeVisible (slider);

        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, paramID, slider);

        if (auto* p = s.getParameter (paramID))
            slider.setDoubleClickReturnValue (true, (double) p->convertFrom0to1 (p->getDefaultValue()));
    }

    void paint (juce::Graphics& g) override
    {
        g.setColour (mix ? Col::mix : Col::dim);
        g.setFont ((float) juce::jmax (10, labelH() - 2));
        g.drawText (text, getLocalBounds().removeFromTop (labelH()), juce::Justification::centred, true);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        r.removeFromTop (labelH());
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false,
                                juce::jmax (50, getWidth() - 6), juce::jlimit (14, 22, getHeight() / 6));
        slider.setBounds (r);
    }

private:
    int labelH() const { return juce::jmax (13, getHeight() / 8); }

    juce::String text;
    bool mix;
    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

//==============================================================================
// Вертикальный измеритель уровня
class LevelMeter : public juce::Component
{
public:
    explicit LevelMeter (const juce::String& n) : name (n) {}

    void setLevel (float db)
    {
        shown = juce::jmax (db, shown - 2.0f);      // быстрый подъём, плавное падение
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        const float labelH = juce::jmax (12.0f, b.getHeight() * 0.09f);
        auto lab = b.removeFromBottom (labelH);

        g.setColour (Col::dim);
        g.setFont (labelH - 2.0f);
        g.drawText (name, lab.toNearestInt(), juce::Justification::centred, false);

        auto bar = b.reduced (b.getWidth() * 0.3f, 2.0f);
        g.setColour (Col::bg);
        g.fillRoundedRectangle (bar, 3.0f);

        const float norm = juce::jlimit (0.0f, 1.0f, (shown + 60.0f) / 60.0f);
        auto fill = bar.withTrimmedTop (bar.getHeight() * (1.0f - norm));
        g.setColour (shown > -1.0f ? Col::red : (shown > -9.0f ? Col::warm : Col::ledOn));
        g.fillRoundedRectangle (fill, 3.0f);
    }

private:
    juce::String name;
    float shown = -100.0f;
};

//==============================================================================
// Карточка одного модуля: название (клик = вкл/выкл), подсказка, ручки, Mix
class ModulePanel : public juce::Component
{
public:
    ModulePanel (juce::AudioProcessorValueTreeState& s, const juce::String& title, const juce::String& hint,
                 const char* onParam, juce::Colour accentColour)
        : apvts (s), hintText (hint), accent (accentColour), hasPower (onParam != nullptr)
    {
        power.setButtonText (title);
        power.getProperties().set ("led", hasPower);
        addAndMakeVisible (power);

        if (hasPower)
            powerAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, onParam, power);
        else
            power.setInterceptsMouseClicks (false, false);
    }

    void addKnob (const char* id, const juce::String& name, bool isMix = false)
    {
        auto k = std::make_unique<Knob> (apvts, id, name, isMix, accent);
        addAndMakeVisible (*k);
        if (isMix) mixKnob = k.get(); else normal.push_back (k.get());
        knobs.push_back (std::move (k));
    }

    void addCombo (const char* id)
    {
        combo = std::make_unique<juce::ComboBox>();
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (id)))
            combo->addItemList (c->choices, 1);
        addAndMakeVisible (*combo);
        comboAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, id, *combo);
    }

    void setGainReductionSource (std::atomic<float>* src) { grSource = src; }

    void addMeter (const juce::String& name, std::atomic<float>* src)
    {
        meters.push_back (std::make_unique<LevelMeter> (name));
        meterSrc.push_back (src);
        addAndMakeVisible (*meters.back());
    }

    // Вызывается таймером редактора ~30 раз в секунду
    void tick()
    {
        if (hasPower && power.getToggleState() != lastOn)
        {
            lastOn = power.getToggleState();
            repaint();
        }

        if (grSource != nullptr)
        {
            grShown = juce::jmax (grSource->load(), grShown * 0.88f);
            repaint (grRect);
        }

        for (size_t i = 0; i < meters.size(); ++i)
            meters[i]->setLevel (meterSrc[i]->load());
    }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat().reduced (1.5f);
        g.setColour (Col::card);
        g.fillRoundedRectangle (b, 9.0f);
        g.setColour (Col::border);
        g.drawRoundedRectangle (b, 9.0f, 1.0f);

        // цветная полоска сверху = к какой стадии сведения относится модуль
        g.setColour (accent);
        g.fillRoundedRectangle (b.getX() + 14.0f, b.getY(), b.getWidth() - 28.0f, 3.0f, 1.5f);

        g.setColour (Col::dim);
        g.setFont ((float) juce::jmax (10, hintRect.getHeight() - 5));
        g.drawText (hintText, hintRect, juce::Justification::centredLeft, true);

        if (grSource != nullptr)
        {
            auto gr = grRect.toFloat();
            g.setColour (Col::bg);
            g.fillRoundedRectangle (gr, gr.getHeight() * 0.5f);

            const float amt = juce::jlimit (0.0f, 1.0f, grShown / 18.0f);
            if (amt > 0.01f)
            {
                g.setColour (accent);
                g.fillRoundedRectangle (gr.withWidth (juce::jmax (gr.getHeight(), gr.getWidth() * amt)),
                                        gr.getHeight() * 0.5f);
            }
        }
    }

    // Выключенный модуль затемняется (ручки остаются доступными)
    void paintOverChildren (juce::Graphics& g) override
    {
        if (hasPower && ! power.getToggleState())
        {
            g.setColour (Col::card.withAlpha (0.66f));
            g.fillRect (bodyRect.reduced (4, 0).withTrimmedBottom (4));
        }
    }

    void resized() override
    {
        const int H = getHeight();
        const int pad = juce::jmax (6, H / 40);
        auto r = getLocalBounds().reduced (pad);

        power.setBounds (r.removeFromTop (juce::jmax (20, H / 9)));
        bodyRect = r;
        hintRect = r.removeFromTop (juce::jmax (16, H / 14)).withTrimmedLeft (4);

        if (grSource != nullptr)
        {
            r.removeFromTop (2);
            grRect = r.removeFromTop (juce::jmax (5, H / 50)).reduced (4, 0);
            r.removeFromTop (4);
        }

        if (combo != nullptr)
            combo->setBounds (r.removeFromTop (juce::jmax (24, H / 9)).reduced (4, 2));

        auto grid = r;
        if (! meters.empty())
        {
            auto mArea = grid.removeFromRight (grid.getWidth() * 4 / 10);
            const int mw = mArea.getWidth() / (int) meters.size();
            for (auto& m : meters)
                m->setBounds (mArea.removeFromLeft (mw).reduced (3, 4));
        }

        const int cols = meters.empty() ? 3 : 2, rows = 2;
        const int cw = grid.getWidth() / cols, ch = grid.getHeight() / rows;

        for (size_t i = 0; i < normal.size(); ++i)
            normal[i]->setBounds (grid.getX() + ((int) i % cols) * cw,
                                  grid.getY() + ((int) i / cols) * ch, cw, ch);

        // Mix всегда в правом нижнем углу
        if (mixKnob != nullptr)
            mixKnob->setBounds (grid.getX() + (cols - 1) * cw, grid.getY() + (rows - 1) * ch, cw, ch);
    }

private:
    juce::AudioProcessorValueTreeState& apvts;
    juce::String hintText;
    juce::Colour accent;
    bool hasPower;
    bool lastOn = true;

    juce::ToggleButton power;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> powerAttach;

    std::unique_ptr<juce::ComboBox> combo;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> comboAttach;

    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<Knob*> normal;
    Knob* mixKnob = nullptr;

    std::vector<std::unique_ptr<LevelMeter>> meters;
    std::vector<std::atomic<float>*> meterSrc;

    std::atomic<float>* grSource = nullptr;
    float grShown = 0.0f;

    juce::Rectangle<int> hintRect, grRect, bodyRect;
};

//==============================================================================
class VocalForgeEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VocalForgeEditor (VocalForgeProcessor&);
    ~VocalForgeEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    VocalForgeProcessor& proc;
    VFLookAndFeel lnf;
    juce::ComboBox presetBox;
    std::vector<std::unique_ptr<ModulePanel>> panels;
    juce::Rectangle<int> topBar, titleArea, legendArea, presetLabelArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalForgeEditor)
};
