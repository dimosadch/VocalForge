#include "PluginEditor.h"

//==============================================================================
VFLookAndFeel::VFLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, Col::bg);

    setColour (juce::Slider::textBoxTextColourId, Col::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, Col::fix.withAlpha (0.4f));

    setColour (juce::ComboBox::backgroundColourId, Col::card.brighter (0.2f));
    setColour (juce::ComboBox::outlineColourId, Col::border);
    setColour (juce::ComboBox::textColourId, Col::text);
    setColour (juce::ComboBox::arrowColourId, Col::dim);

    setColour (juce::PopupMenu::backgroundColourId, Col::card);
    setColour (juce::PopupMenu::textColourId, Col::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Col::fix.withAlpha (0.35f));
    setColour (juce::PopupMenu::highlightedTextColourId, Col::text);

    // Поле ручного ввода значения (двойной клик по тексту под ручкой)
    setColour (juce::TextEditor::backgroundColourId, Col::bg);
    setColour (juce::TextEditor::textColourId, Col::text);
    setColour (juce::TextEditor::highlightColourId, Col::fix.withAlpha (0.4f));
    setColour (juce::CaretComponent::caretColourId, Col::text);
}

juce::Font VFLookAndFeel::getLabelFont (juce::Label& l)
{
    return juce::Font (juce::FontOptions ((float) juce::jlimit (10, 15, l.getHeight() - 3)));
}

void VFLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                      float a0, float a1, juce::Slider& s)
{
    const auto accent = s.findColour (juce::Slider::rotarySliderFillColourId);
    auto area = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
    const float radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
    if (radius < 6.0f)
        return;

    const auto c = area.getCentre();
    const float tw = juce::jmax (2.5f, radius * 0.14f);
    const float ar = radius - tw * 0.5f;
    const float ang = a0 + pos * (a1 - a0);

    // дорожка
    juce::Path track;
    track.addCentredArc (c.x, c.y, ar, ar, 0.0f, a0, a1, true);
    g.setColour (Col::track);
    g.strokePath (track, juce::PathStrokeType (tw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Заливка дуги идёт от "нуля": для +/- дБ от середины, для срезов (-12..0) от правого края
    const double mn = s.getMinimum(), mx = s.getMaximum();
    float anchor = 0.0f;
    if (mn < 0.0 && mx > 0.0)        anchor = (float) s.valueToProportionOfLength (0.0);
    else if (mn < 0.0 && mx <= 0.0)  anchor = 1.0f;
    const float angA = a0 + anchor * (a1 - a0);

    if (std::abs (ang - angA) > 0.01f)
    {
        juce::Path val;
        val.addCentredArc (c.x, c.y, ar, ar, 0.0f, juce::jmin (angA, ang), juce::jmax (angA, ang), true);
        g.setColour (accent);
        g.strokePath (val, juce::PathStrokeType (tw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // тело ручки
    const float br = radius - tw * 1.7f;
    juce::ColourGradient grad (Col::knobTop, c.x, c.y - br, Col::knobBot, c.x, c.y + br, false);
    g.setGradientFill (grad);
    g.fillEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f);
    g.setColour (Col::border);
    g.drawEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f, 1.0f);

    // указатель
    juce::Path p;
    p.startNewSubPath (c.x + std::sin (ang) * br * 0.38f, c.y - std::cos (ang) * br * 0.38f);
    p.lineTo          (c.x + std::sin (ang) * br * 0.92f, c.y - std::cos (ang) * br * 0.92f);
    g.setColour (Col::text);
    g.strokePath (p, juce::PathStrokeType (juce::jmax (2.0f, br * 0.12f),
                                           juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void VFLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat();
    const bool on  = b.getToggleState();
    const bool led = (bool) b.getProperties()["led"];
    float textX = 4.0f;

    if (led)
    {
        const float d = juce::jmin (r.getHeight() * 0.42f, 14.0f);
        const auto dot = juce::Rectangle<float> (r.getX() + 4.0f, r.getCentreY() - d * 0.5f, d, d);

        if (on)
        {
            g.setColour (Col::ledOn.withAlpha (0.22f));
            g.fillEllipse (dot.expanded (d * 0.35f));
        }
        g.setColour (on ? Col::ledOn : Col::border.brighter (0.25f));
        g.fillEllipse (dot);
        textX = d + 14.0f;
    }

    g.setColour (highlighted || on || ! led ? Col::text : Col::dim);
    g.setFont (g.getCurrentFont().withHeight (r.getHeight() * 0.56f).boldened());
    g.drawText (b.getButtonText(), r.withTrimmedLeft (textX).toNearestInt(),
                juce::Justification::centredLeft, true);
}

//==============================================================================
VocalForgeEditor::VocalForgeEditor (VocalForgeProcessor& p)
    : juce::AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);
    auto& a = proc.apvts;

    auto add = [this] (std::unique_ptr<ModulePanel> m) -> ModulePanel&
    {
        addAndMakeVisible (*m);
        panels.push_back (std::move (m));
        return *panels.back();
    };

    // Порядок карточек = порядок прохождения сигнала (слева направо, сверху вниз)

    // ---- Стадия 1: чистка и динамика
    {
        auto& m = add (std::make_unique<ModulePanel> (a, "1  Clean", ru ("Убирает гул и муть"), PID::clOn, Col::fix));
        m.addKnob (PID::clHpf,   "Low cut");
        m.addKnob (PID::clMud,   "Mud");
        m.addKnob (PID::clHarsh, "Harsh");
        m.addKnob (PID::clMix,   "Mix", true);
    }
    {
        auto& m = add (std::make_unique<ModulePanel> (a, "2  Leveler", ru ("Выравнивает громкость"), PID::c1On, Col::fix));
        m.setGainReductionSource (&proc.grLeveler);
        m.addKnob (PID::c1Thresh,  "Threshold");
        m.addKnob (PID::c1Ratio,   "Ratio");
        m.addKnob (PID::c1Attack,  "Attack");
        m.addKnob (PID::c1Release, "Release");
        m.addKnob (PID::c1Mix,     "Mix", true);
    }
    {
        auto& m = add (std::make_unique<ModulePanel> (a, "3  De-ess", ru ("Смягчает шипящие"), PID::deOn, Col::fix));
        m.setGainReductionSource (&proc.grDeEss);
        m.addKnob (PID::deFreq,   "Freq");
        m.addKnob (PID::deThresh, "Thresh");
        m.addKnob (PID::deRange,  "Range");
        m.addKnob (PID::deMix,    "Mix", true);
    }
    {
        auto& m = add (std::make_unique<ModulePanel> (a, "4  Punch", ru ("Плотность и напор"), PID::c2On, Col::fix));
        m.setGainReductionSource (&proc.grPunch);
        m.addKnob (PID::c2Thresh,  "Threshold");
        m.addKnob (PID::c2Ratio,   "Ratio");
        m.addKnob (PID::c2Attack,  "Attack");
        m.addKnob (PID::c2Release, "Release");
        m.addKnob (PID::c2Mix,     "Mix", true);
    }

    // ---- Стадия 2: цвет звука
    {
        auto& m = add (std::make_unique<ModulePanel> (a, "5  Saturation", ru ("Тепло и насыщенность"), PID::saOn, Col::warm));
        m.addCombo (PID::saType);
        m.addKnob (PID::saDrive, "Drive");
        m.addKnob (PID::saTone,  "Tone");
        m.addKnob (PID::saMix,   "Mix", true);
    }
    {
        auto& m = add (std::make_unique<ModulePanel> (a, "6  Tone", ru ("Тело, чёткость, воздух"), PID::toOn, Col::warm));
        m.addKnob (PID::toBody,     "Body");
        m.addKnob (PID::toPresence, "Presence");
        m.addKnob (PID::toAir,      "Air");
        m.addKnob (PID::toMix,      "Mix", true);
    }

    // ---- Стадия 3: пространство
    {
        auto& m = add (std::make_unique<ModulePanel> (a, "7  Doubler", ru ("Ширина и объём"), PID::drOn, Col::space));
        m.addKnob (PID::drTime,  "Time");
        m.addKnob (PID::drDepth, "Depth");
        m.addKnob (PID::drWidth, "Width");
        m.addKnob (PID::drMix,   "Mix", true);
    }
    {
        auto& m = add (std::make_unique<ModulePanel> (a, "8  Delay", ru ("Эхо в темп проекта"), PID::dlOn, Col::space));
        m.addCombo (PID::dlTime);
        m.addKnob (PID::dlFeedback, "Feedback");
        m.addKnob (PID::dlTone,     "Tone");
        m.addKnob (PID::dlDuck,     "Duck");
        m.addKnob (PID::dlPing,     "Ping-pong");
        m.addKnob (PID::dlMix,      "Mix", true);
    }
    {
        auto& m = add (std::make_unique<ModulePanel> (a, "9  Reverb", ru ("Пространство"), PID::rvOn, Col::space));
        m.addKnob (PID::rvSize, "Size");
        m.addKnob (PID::rvDamp, "Damping");
        m.addKnob (PID::rvPre,  "Pre-delay");
        m.addKnob (PID::rvLow,  "Low cut");
        m.addKnob (PID::rvHigh, "High cut");
        m.addKnob (PID::rvMix,  "Mix", true);
    }

    // ---- Уровни
    {
        auto& m = add (std::make_unique<ModulePanel> (a, "Levels", ru ("Уровни и защита"), nullptr, Col::neutral));
        m.addKnob (PID::inGain,  "Input");
        m.addKnob (PID::outGain, "Output");
        m.addKnob (PID::ceiling, "Ceiling");
        m.addKnob (PID::masterMix, "Master mix", true);
        m.addMeter ("In",  &proc.meterIn);
        m.addMeter ("Out", &proc.meterOut);
    }

    // ---- Пресеты
    presetBox.addItemList (VocalForgeProcessor::presetNames(), 1);
    presetBox.setSelectedItemIndex (juce::jlimit (0, juce::jmax (0, presetBox.getNumItems() - 1), proc.currentPreset),
                                    juce::dontSendNotification);
    presetBox.onChange = [this] { proc.loadPreset (presetBox.getSelectedItemIndex()); };
    addAndMakeVisible (presetBox);

    setResizable (true, true);
    setResizeLimits (900, 523, 1860, 1080);
    getConstrainer()->setFixedAspectRatio (1240.0 / 720.0);
    setSize (1240, 720);

    startTimerHz (30);
}

VocalForgeEditor::~VocalForgeEditor()
{
    setLookAndFeel (nullptr);
}

void VocalForgeEditor::timerCallback()
{
    for (auto& p : panels)
        p->tick();
}

void VocalForgeEditor::paint (juce::Graphics& g)
{
    g.fillAll (Col::bg);

    // Название
    g.setColour (Col::text);
    g.setFont (g.getCurrentFont().withHeight ((float) titleArea.getHeight() * 0.5f).boldened());
    g.drawText ("VocalForge", titleArea, juce::Justification::centredLeft, false);

    // Подпись к списку пресетов
    g.setColour (Col::dim);
    g.setFont ((float) juce::jmax (11, presetLabelArea.getHeight() / 3));
    g.drawText (ru ("Пресет"), presetLabelArea, juce::Justification::centredRight, false);

    // Легенда цветов и подсказка
    auto area = legendArea;
    auto line1 = area.removeFromTop (area.getHeight() / 2);

    const juce::Colour cols[3]  = { Col::fix, Col::warm, Col::space };
    const juce::String names[3] = { ru ("Чистка и динамика"), ru ("Цвет звука"), ru ("Пространство") };
    const int seg = line1.getWidth() / 3;

    g.setFont ((float) juce::jmax (11, line1.getHeight() * 6 / 10));
    for (int i = 0; i < 3; ++i)
    {
        auto cell = line1.removeFromLeft (seg);
        g.setColour (cols[i]);
        g.fillEllipse ((float) cell.getX() + 2.0f, (float) cell.getCentreY() - 4.0f, 8.0f, 8.0f);
        g.setColour (Col::text.withAlpha (0.8f));
        g.drawText (names[i], cell.withTrimmedLeft (16), juce::Justification::centredLeft, true);
    }

    g.setColour (Col::dim);
    g.drawText (ru ("Mix: сколько эффекта слышно  •  двойной клик по ручке: сброс  •  клик по названию: вкл/выкл  •  полоска под названием: сколько эффект срезает"),
                area, juce::Justification::centredLeft, true);
}

void VocalForgeEditor::resized()
{
    auto r = getLocalBounds().reduced (juce::jmax (8, getWidth() / 95));

    topBar = r.removeFromTop (juce::roundToInt ((float) r.getHeight() * 0.09f));
    r.removeFromTop (juce::jmax (6, getHeight() / 80));

    auto tb = topBar;
    titleArea = tb.removeFromLeft (tb.getWidth() * 20 / 100);
    auto right = tb.removeFromRight (tb.getWidth() * 34 / 100);
    presetLabelArea = right.removeFromLeft (right.getWidth() * 22 / 100).withTrimmedRight (8);
    presetBox.setBounds (right.reduced (0, tb.getHeight() / 6));
    legendArea = tb.reduced (8, 0);

    const int gap = juce::jmax (6, getWidth() / 140);
    const int cols = 5, rows = 2;
    const int cw = (r.getWidth() - gap * (cols - 1)) / cols;
    const int ch = (r.getHeight() - gap * (rows - 1)) / rows;

    for (size_t i = 0; i < panels.size(); ++i)
        panels[i]->setBounds (r.getX() + ((int) i % cols) * (cw + gap),
                              r.getY() + ((int) i / cols) * (ch + gap), cw, ch);
}
