#include "PluginEditor.h"

HaasSequencerAudioProcessorEditor::HaasSequencerAudioProcessorEditor (HaasSequencerAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&metalLnf);
    setSize (920, 520);
    generateHeavyMetalBackground();

    for (int i = 0; i < audioProcessor.getNumPrograms(); ++i)
        presetBox.addItem (audioProcessor.getProgramName (i), i + 1);

    presetBox.setSelectedId (audioProcessor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.setTooltip (juce::String::fromUTF8 ("Выбор заводского пресета."));
    presetBox.onChange = [this]
    {
        int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0) audioProcessor.setCurrentProgram (idx);
    };
    addAndMakeVisible (presetBox);

    prevPresetBtn.onClick = [this]
    {
        int next = presetBox.getSelectedId() - 1;
        if (next < 1) next = audioProcessor.getNumPrograms();
        presetBox.setSelectedId (next);
    };
    addAndMakeVisible (prevPresetBtn);

    nextPresetBtn.onClick = [this]
    {
        int next = presetBox.getSelectedId() + 1;
        if (next > audioProcessor.getNumPrograms()) next = 1;
        presetBox.setSelectedId (next);
    };
    addAndMakeVisible (nextPresetBtn);

    randBtn.onClick = [this] { audioProcessor.randomizePattern(); };
    addAndMakeVisible (randBtn);

    mutateBtn.onClick = [this] { audioProcessor.mutatePattern(); };
    addAndMakeVisible (mutateBtn);

    mirrorBtn.onClick = [this] { audioProcessor.mirrorPattern(); };
    addAndMakeVisible (mirrorBtn);

    shiftLeftBtn.onClick = [this] { audioProcessor.shiftPattern (-1); };
    addAndMakeVisible (shiftLeftBtn);

    shiftRightBtn.onClick = [this] { audioProcessor.shiftPattern (1); };
    addAndMakeVisible (shiftRightBtn);

    resetBtn.onClick = [this] { audioProcessor.resetPattern(); };
    addAndMakeVisible (resetBtn);

    auto initLbl = [this] (juce::Label& l, const char* txt, float size = 11.0f)
    {
        l.setText (juce::String::fromUTF8 (txt), juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setColour (juce::Label::textColourId, juce::Colour (0xffd5d8de));
        l.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), size, juce::Font::bold));
        addAndMakeVisible (l);
    };

    // ГЛАВНАЯ БОЛЬШАЯ КРУТИЛКА (ОДНА РУЧКА НА ВСЁ)
    initLbl (masterMacroLabel, "ГЛАВНЫЙ СДВИГ // МАКСИМУМ", 12.5f);
    masterMacroSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    masterMacroSlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 20);
    masterMacroSlider.setTextValueSuffix (juce::String::fromUTF8 (" % МЕТАЛЛ"));
    masterMacroSlider.setTooltip (juce::String::fromUTF8 ("Главная ручка: одновременно разгоняет глубину задержек, ширину, ржавчину, лоу-фай, дрифт и кроссфид."));
    addAndMakeVisible (masterMacroSlider);
    masterMacroAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.apvts, "macro", masterMacroSlider);

    // 5 пирсинг-крутилок вокруг центрального колеса
    const char* ids[5]   = { "width", "sat", "flutter", "dirt", "crossfeed" };
    const char* names[5] = { "ШИРИНА", "РЖАВЧИНА", "ДРИФТ", "ЛОУ-ФАЙ", "КРОССФИД" };
    const char* tips[5]  = {
        "Стерео-база (Mid/Side).",
        "Перегруз и сатурация задержанного канала.",
        "Детонация зажёванной кассеты (Wow & Flutter).",
        "Биткрашер / понижение частоты дискретизации.",
        "Проникновение каналов друг в друга."
    };

    for (int k = 0; k < 5; ++k)
    {
        auto& u = smallKnobs[k];
        initLbl (u.label, names[k], 10.5f);
        u.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        u.slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        u.slider.setTooltip (juce::String::fromUTF8 (tips[k]));
        addAndMakeVisible (u.slider);
        u.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            audioProcessor.apvts, ids[k], u.slider);
    }

    auto initToggle = [this] (juce::TextButton& b, const char* tip)
    {
        b.setClickingTogglesState (true);
        b.setTooltip (juce::String::fromUTF8 (tip));
        addAndMakeVisible (b);
    };

    initToggle (invertRBtn, "Инверсия фазы правого канала на 180°.");
    invertRAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "invertR", invertRBtn);

    initToggle (monoTestBtn, "Проверка микса в МОНО.");
    monoTestAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "monoTest", monoTestBtn);

    initToggle (deltaBtn, "Режим ДЕЛЬТА (слышно только эффект).");
    deltaAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "delta", deltaBtn);

    initToggle (limiterBtn, "Мягкий клиппер на выходе.");
    limiterAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "limiter", limiterBtn);

    for (int i = 0; i < 8; ++i)
    {
        auto& s = steps[i];
        s.channelBox.addItemList ({ juce::String::fromUTF8 ("ВЫКЛ"), "L", "R" }, 1);
        addAndMakeVisible (s.channelBox);
        s.chAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
            audioProcessor.apvts, "ch" + juce::String (i), s.channelBox);

        s.delaySlider.setSliderStyle (juce::Slider::LinearVertical);
        s.delaySlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 18);
        s.delaySlider.setTextValueSuffix (juce::String::fromUTF8 (" мс"));
        addAndMakeVisible (s.delaySlider);
        s.delAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            audioProcessor.apvts, "del" + juce::String (i), s.delaySlider);
    }

    startTimerHz (30);
}

HaasSequencerAudioProcessorEditor::~HaasSequencerAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

// Процедурная генерация текстуры бетона, ржавчины, цепей, штанг, колючей проволоки и септума
void HaasSequencerAudioProcessorEditor::generateHeavyMetalBackground()
{
    backgroundCache = juce::Image (juce::Image::RGB, getWidth(), getHeight(), true);
    juce::Graphics g (backgroundCache);

    // 1. Базовый мокрый бетон
    g.fillAll (juce::Colour (0xff191a1d));
    juce::Random rng (729);
    for (int i = 0; i < 28000; ++i)
    {
        int x = rng.nextInt (getWidth());
        int y = rng.nextInt (getHeight());
        g.setColour (rng.nextBool() ? juce::Colours::white.withAlpha (0.025f)
                                    : juce::Colours::black.withAlpha (0.16f));
        g.fillRect (x, y, 2, 2);
    }

    // 2. Ржавые пятна и потёки
    for (int i = 0; i < 65; ++i)
    {
        float x = (float) rng.nextInt (getWidth());
        float y = (float) rng.nextInt (getHeight() / 2);
        float h = (float) (30 + rng.nextInt (120));
        juce::ColourGradient rust (juce::Colour (0xff4d2818).withAlpha (0.28f), x, y,
                                   juce::Colours::transparentBlack, x, y + h, false);
        g.setGradientFill (rust);
        g.fillRect (x, y, (float) (3 + rng.nextInt (8)), h);
    }

    // 3. Металлические рамы панелей и заклёпки по периметру
    g.setColour (juce::Colour (0xff2b2e34));
    g.drawRect (6, 6, getWidth() - 12, getHeight() - 12, 3);
    for (int rx = 18; rx < getWidth() - 12; rx += 38)
    {
        HeavyMetalPiercingLnF::drawChromeBall (g, (float) rx, 12.0f, 3.2f);
        HeavyMetalPiercingLnF::drawChromeBall (g, (float) rx, (float) getHeight() - 12.0f, 3.2f);
    }

    // 4. Цепи, натянутые от центральной крутилки во все стороны
    auto drawChain = [&] (float x1, float y1, float x2, float y2)
    {
        float dist = std::hypot (x2 - x1, y2 - y1);
        int links = (int) (dist / 10.0f);
        float ang = std::atan2 (y2 - y1, x2 - x1);
        for (int i = 0; i <= links; ++i)
        {
            float t = (float) i / (float) juce::jmax (1, links);
            float lx = x1 + (x2 - x1) * t;
            float ly = y1 + (y2 - y1) * t;
            g.saveState();
            g.addTransform (juce::AffineTransform::rotation (ang, lx, ly));
            g.setColour (i % 2 == 0 ? juce::Colour (0xffb5bcc4) : juce::Colour (0xff6e737b));
            g.drawRoundedRectangle (lx - 6.0f, ly - 3.2f, 12.0f, 6.4f, 3.0f, 2.2f);
            g.restoreState();
        }
        HeavyMetalPiercingLnF::drawChromeBall (g, x1, y1, 5.0f);
        HeavyMetalPiercingLnF::drawChromeBall (g, x2, y2, 5.0f);
    };

    float centerKnobX = 290.0f;
    float centerKnobY = 205.0f;
    drawChain (45.0f, 95.0f, centerKnobX - 75.0f, centerKnobY - 55.0f);
    drawChain (45.0f, 315.0f, centerKnobX - 75.0f, centerKnobY + 55.0f);
    drawChain (centerKnobX + 75.0f, centerKnobY - 55.0f, 540.0f, 95.0f);
    drawChain (centerKnobX + 75.0f, centerKnobY + 55.0f, 540.0f, 315.0f);
    drawChain (395.0f, 205.0f, 520.0f, 205.0f);

    // 5. Массивный СЕПТУМ сбоку (между центральной секцией и векторскопом)
    float sepX = 595.0f;
    float sepY = 175.0f;
    // Крепление септума
    g.setColour (juce::Colour (0xff7d838c));
    g.fillRect (sepX - 14.0f, sepY - 46.0f, 28.0f, 22.0f);
    g.setColour (juce::Colours::black);
    g.drawRect (sepX - 14.0f, sepY - 46.0f, 28.0f, 22.0f, 1.5f);
    HeavyMetalPiercingLnF::drawChromeBall (g, sepX, sepY - 35.0f, 4.5f);

    // Толстая подкова септума с шипами
    juce::Path septumArc;
    septumArc.addCentredArc (sepX, sepY, 38.0f, 38.0f, 0.0f, -2.35f, 2.35f, true);
    g.setColour (juce::Colour (0xffd5dae2));
    g.strokePath (septumArc, juce::PathStrokeType (10.0f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.strokePath (septumArc, juce::PathStrokeType (11.5f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
    g.setColour (juce::Colour (0xffaeb5bf));
    g.strokePath (septumArc, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));

    // Острые конусы-накрутки на концах септума
    HeavyMetalPiercingLnF::drawChromeSpike (g, sepX - 27.0f, sepY + 27.0f, 2.35f, 18.0f, 7.5f);
    HeavyMetalPiercingLnF::drawChromeSpike (g, sepX + 27.0f, sepY + 27.0f, -2.35f, 18.0f, 7.5f);

    // 6. Индустриальные штанги (Industrial Barbells) и колючая проволока
    auto drawBarbell = [&] (float x1, float y1, float x2, float y2)
    {
        g.setColour (juce::Colour (0xffbfc5ce));
        g.drawLine (x1, y1, x2, y2, 4.0f);
        g.setColour (juce::Colours::black);
        g.drawLine (x1, y1, x2, y2, 1.0f);
        HeavyMetalPiercingLnF::drawChromeBall (g, x1, y1, 6.0f);
        HeavyMetalPiercingLnF::drawChromeBall (g, x2, y2, 6.0f);
    };

    drawBarbell (555.0f, 275.0f, 645.0f, 325.0f);
    drawBarbell (645.0f, 275.0f, 555.0f, 325.0f);
    drawBarbell (18.0f, 160.0f, 18.0f, 260.0f);
    drawBarbell ((float) getWidth() - 18.0f, 160.0f, (float) getWidth() - 18.0f, 260.0f);
}

void HaasSequencerAudioProcessorEditor::timerCallback()
{
    highlightedStep = audioProcessor.activeStep.load();
    repaint();
}

void HaasSequencerAudioProcessorEditor::paint (juce::Graphics& g)
{
    if (backgroundCache.isValid())
        g.drawImageAt (backgroundCache, 0, 0);
    else
        g.fillAll (juce::Colour (0xff191a1d));

    // Заголовок
    g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 16.5f, juce::Font::bold));
    g.setColour (juce::Colours::black);
    g.drawText (juce::String::fromUTF8 ("† ПОТЁМКИН ОКРАИН // ХААС-ПРОЦЕССОР v3.0"), 26, 22, 430, 24, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xffe4e7ec));
    g.drawText (juce::String::fromUTF8 ("† ПОТЁМКИН ОКРАИН // ХААС-ПРОЦЕССОР v3.0"), 24, 20, 430, 24, juce::Justification::centredLeft);

    g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 9.5f, juce::Font::plain));
    g.setColour (juce::Colour (0xff9aa0a8));
    g.drawText (juce::String::fromUTF8 ("СЕРИЯ П-44Т // БЛОК 8 // МАКСИМАЛЬНЫЙ МЕТАЛЛ"), 24, 42, 430, 14, juce::Justification::centredLeft);

    // Векторскоп справа
    auto scopeRect = juce::Rectangle<float> (665.0f, 132.0f, 224.0f, 185.0f);
    g.setColour (juce::Colour (0xff0b0c0e));
    g.fillRect (scopeRect);
    g.setColour (juce::Colour (0xff666b73));
    g.drawRect (scopeRect, 2.0f);

    float cx = scopeRect.getCentreX();
    float cy = scopeRect.getCentreY();
    g.setColour (juce::Colour (0xff23262c));
    g.drawLine (scopeRect.getX(), cy, scopeRect.getRight(), cy, 1.0f);
    g.drawLine (cx, scopeRect.getY(), cx, scopeRect.getBottom(), 1.0f);
    g.drawEllipse (cx - 65.0f, cy - 65.0f, 130.0f, 130.0f, 1.0f);

    g.setColour (juce::Colour (0xffa8e063).withAlpha (0.85f));
    for (int i = 0; i < HaasSequencerAudioProcessor::scopeSize; ++i)
    {
        float l = audioProcessor.scopeL[i].load();
        float r = audioProcessor.scopeR[i].load();
        float mid  = (l + r) * 0.707f;
        float side = (l - r) * 0.707f;
        float px = juce::jlimit (scopeRect.getX() + 4.0f, scopeRect.getRight() - 4.0f, cx + side * 75.0f);
        float py = juce::jlimit (scopeRect.getY() + 4.0f, scopeRect.getBottom() - 4.0f, cy - mid * 75.0f);
        g.fillRect (px - 1.2f, py - 1.2f, 2.4f, 2.4f);
    }

    float corr = audioProcessor.phaseCorrelation.load();
    g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 10.5f, juce::Font::bold));
    g.setColour (corr < 0.0f ? juce::Colour (0xffff4d4d) : juce::Colour (0xff9ad1ff));
    g.drawText (juce::String::fromUTF8 ("ФАЗА: ") + juce::String (corr, 2),
                scopeRect.toNearestInt().removeFromBottom (20), juce::Justification::centred);

    // 8 окон-шагов панельки снизу
    auto area = getLocalBounds().reduced (24);
    area.removeFromTop (325);
    area.removeFromBottom (16);
    int colWidth = area.getWidth() / 8;

    for (int i = 0; i < 8; ++i)
    {
        auto colRect = juce::Rectangle<float> (
            static_cast<float> (area.getX() + i * colWidth + 4),
            static_cast<float> (area.getY()),
            static_cast<float> (colWidth - 8),
            static_cast<float> (area.getHeight())
        );

        int ch = static_cast<int> (audioProcessor.apvts.getRawParameterValue ("ch" + juce::String (i))->load());
        bool isActive = (i == highlightedStep);

        g.setColour (juce::Colour (0xff121316));
        g.fillRect (colRect);

        if (isActive && ch != 0)
        {
            juce::Colour glow = (ch == 1) ? juce::Colour (0xff2e6b82) : juce::Colour (0xffa84b24);
            g.setColour (glow.withAlpha (0.55f));
            g.fillRect (colRect.reduced (2.0f));
            g.setColour (glow.brighter (0.5f));
            g.drawRect (colRect, 2.0f);
        }
        else
        {
            g.setColour (juce::Colour (0xff494d54));
            g.drawRect (colRect, 1.5f);
        }

        g.setColour (isActive ? juce::Colours::white : juce::Colour (0xffb0b5bd));
        g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 12.0f, juce::Font::bold));
        g.drawText ("0" + juce::String (i + 1), colRect.toNearestInt().removeFromTop (20), juce::Justification::centred);
    }

    // Нижняя строка телеметрии
    float msL = audioProcessor.currentDelayMsL.load();
    float msR = audioProcessor.currentDelayMsR.load();
    g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 10.0f, juce::Font::bold));
    g.setColour (juce::Colour (0xffa5abb3));
    g.drawText (juce::String::fromUTF8 ("ТЕЛЕМЕТРИЯ // L: ") + juce::String (msL, 2)
                + juce::String::fromUTF8 (" мс | R: ") + juce::String (msR, 2)
                + juce::String::fromUTF8 (" мс // ПРОМЗОНА-АУДИО"),
                24, getHeight() - 24, getWidth() - 48, 16, juce::Justification::centredLeft);
}

void HaasSequencerAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (24);

    // Верхняя полоса: Пресеты и кнопки
    auto topBar = area.removeFromTop (26);
    topBar.removeFromLeft (370);
    prevPresetBtn.setBounds (topBar.removeFromLeft (24)); topBar.removeFromLeft (3);
    presetBox.setBounds (topBar.removeFromLeft (235)); topBar.removeFromLeft (3);
    nextPresetBtn.setBounds (topBar.removeFromLeft (24)); topBar.removeFromLeft (10);

    randBtn.setBounds (topBar.removeFromLeft (62)); topBar.removeFromLeft (3);
    mutateBtn.setBounds (topBar.removeFromLeft (64)); topBar.removeFromLeft (3);
    mirrorBtn.setBounds (topBar.removeFromLeft (48)); topBar.removeFromLeft (3);
    resetBtn.setBounds (topBar);

    // Кнопки мониторинга над векторскопом
    invertRBtn.setBounds (665, 92, 53, 24);
    monoTestBtn.setBounds (722, 92, 53, 24);
    deltaBtn.setBounds (779, 92, 53, 24);
    limiterBtn.setBounds (836, 92, 53, 24);

    // ГЛАВНАЯ БОЛЬШАЯ КРУТИЛКА В ЦЕНТРЕ
    masterMacroLabel.setBounds (175, 76, 230, 20);
    masterMacroSlider.setBounds (200, 98, 180, 195);

    // 5 малых пирсинг-крутилок вокруг центрального колеса
    // 0: ШИРИНА (слева сверху), 1: РЖАВЧИНА (слева посередине), 2: ДРИФТ (слева снизу)
    // 3: ЛОУ-ФАЙ (справа посередине), 4: КРОССФИД (справа снизу)
    int knobCoords[5][2] = {
        { 75,  90 },
        { 55,  175 },
        { 75,  255 },
        { 445, 175 },
        { 430, 255 }
    };

    for (int k = 0; k < 5; ++k)
    {
        int kx = knobCoords[k][0];
        int ky = knobCoords[k][1];
        smallKnobs[k].slider.setBounds (kx, ky, 54, 54);
        smallKnobs[k].label.setBounds (kx - 13, ky + 52, 80, 16);
    }

    // Нижняя секция: 8 шагов секвенсора
    area.removeFromTop (299);
    area.removeFromBottom (16);
    int colWidth = area.getWidth() / 8;

    for (int i = 0; i < 8; ++i)
    {
        auto col = area.removeFromLeft (colWidth).reduced (7, 4);
        col.removeFromTop (18);
        steps[i].channelBox.setBounds (col.removeFromTop (20));
        col.removeFromTop (4);
        steps[i].delaySlider.setBounds (col);
    }
}
