#pragma once
#include "PluginProcessor.h"
#include <array>

class HeavyMetalPiercingLnF : public juce::LookAndFeel_V4
{
public:
    HeavyMetalPiercingLnF()
    {
        setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff151618));
        setColour (juce::ComboBox::textColourId, juce::Colour (0xffe0e3e8));
        setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff585c63));
        setColour (juce::ComboBox::arrowColourId, juce::Colour (0xffc9643b));

        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff101113));
        setColour (juce::PopupMenu::textColourId, juce::Colour (0xffe0e3e8));
        setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xffc9643b));
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::black);

        setColour (juce::TextButton::buttonColourId, juce::Colour (0xff23262b));
        setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffc9643b));
        setColour (juce::TextButton::textColourOffId, juce::Colour (0xffe0e3e8));
        setColour (juce::TextButton::textColourOnId, juce::Colours::black);

        setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffe5e8ed));
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff0c0d0f));
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff454950));
    }

    // Отрисовка хромированного шарика пирсинга с бликом
    static void drawChromeBall (juce::Graphics& g, float cx, float cy, float r)
    {
        juce::ColourGradient grad (juce::Colours::white, cx - r * 0.35f, cy - r * 0.35f,
                                   juce::Colour (0xff1e2024), cx + r * 0.7f, cy + r * 0.7f, true);
        grad.addColour (0.45, juce::Colour (0xff9aa0a8));
        g.setGradientFill (grad);
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);
    }

    // Отрисовка металлического шипа пирсинга
    static void drawChromeSpike (juce::Graphics& g, float baseX, float baseY, float angle, float length, float halfWidth)
    {
        juce::Path spike;
        spike.addTriangle (-halfWidth, 0.0f, halfWidth, 0.0f, 0.0f, -length);
        spike.applyTransform (juce::AffineTransform::rotation (angle).translated (baseX, baseY));

        juce::ColourGradient grad (juce::Colours::white, baseX - 3.0f, baseY - 3.0f,
                                   juce::Colour (0xff2b2e33), baseX + 5.0f, baseY + 5.0f, false);
        g.setGradientFill (grad);
        g.fillPath (spike);
        g.setColour (juce::Colours::black.withAlpha (0.75f));
        g.strokePath (spike, juce::PathStrokeType (1.0f));
    }

    void drawComboBox (juce::Graphics& g, int width, int height, bool,
                       int, int, int, int, juce::ComboBox& box) override
    {
        auto b = juce::Rectangle<int> (0, 0, width, height).toFloat();
        g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
        g.fillRect (b);
        g.setColour (box.findColour (juce::ComboBox::outlineColourId));
        g.drawRect (b, 1.2f);

        juce::Path arrow;
        float cx = width - 10.0f, cy = height * 0.5f;
        arrow.addTriangle (cx - 3.5f, cy - 2.0f, cx + 3.5f, cy - 2.0f, cx, cy + 3.0f);
        g.setColour (box.findColour (juce::ComboBox::arrowColourId));
        g.fillPath (arrow);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour& bg, bool isHigh, bool isDown) override
    {
        auto b = button.getLocalBounds().toFloat();
        auto col = button.getToggleState() ? juce::Colour (0xffc9643b) : bg;
        if (isDown) col = col.brighter (0.25f);
        else if (isHigh) col = col.brighter (0.12f);

        g.setColour (col);
        g.fillRect (b);
        g.setColour (juce::Colour (0xff636870));
        g.drawRect (b, 1.2f);
    }

    // Крутилки в виде пирсинга (Центральная гигантская + 5 малых циркуляров с шипами)
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override
    {
        float cx = x + width * 0.5f;
        float cy = y + height * 0.5f;
        float radius = (float) juce::jmin (width, height) * 0.5f - 6.0f;
        float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        bool isMaster = (width > 120);

        if (isMaster)
        {
            // ГИГАНТСКАЯ ГЛАВНАЯ КРУТИЛКА С ШИПАМИ И КОЛЬЦОМ ПИРСИНГА
            // Внешняя шкала с рисками
            g.setColour (juce::Colour (0xff121316));
            g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
            g.setColour (juce::Colour (0xff7b8088));
            g.drawEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 2.5f);

            for (int t = 0; t <= 28; ++t)
            {
                float a = rotaryStartAngle + (t / 28.0f) * (rotaryEndAngle - rotaryStartAngle);
                float rIn = radius - 11.0f;
                float rOut = radius - 4.0f;
                g.setColour (t / 28.0f <= sliderPos ? juce::Colour (0xffd96b38) : juce::Colour (0xff555961));
                g.drawLine (cx + std::sin (a) * rIn, cy - std::cos (a) * rIn,
                            cx + std::sin (a) * rOut, cy - std::cos (a) * rOut, 1.6f);
            }

            // Массивное стальное колесо внутри
            float innerR = radius * 0.64f;
            juce::ColourGradient wheelGrad (juce::Colour (0xffaeb4bc), cx - innerR * 0.5f, cy - innerR * 0.5f,
                                            juce::Colour (0xff26292e), cx + innerR * 0.7f, cy + innerR * 0.7f, true);
            g.setGradientFill (wheelGrad);
            g.fillEllipse (cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);
            g.setColour (juce::Colours::black);
            g.drawEllipse (cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f, 2.0f);

            // 8 шипов по периметру колеса, вращающихся вместе с ручкой
            for (int s = 0; s < 8; ++s)
            {
                float sa = angle + s * (juce::MathConstants<float>::twoPi / 8.0f);
                float bx = cx + std::sin (sa) * (innerR - 1.0f);
                float by = cy - std::cos (sa) * (innerR - 1.0f);
                drawChromeSpike (g, bx, by, sa, 13.0f, 5.0f);
            }

            // Внутреннее кольцо пирсинга (Captive Bead Ring) в центре колеса
            float ringR = innerR * 0.52f;
            g.setColour (juce::Colour (0xff141518));
            g.fillEllipse (cx - ringR, cy - ringR, ringR * 2.0f, ringR * 2.0f);
            g.setColour (juce::Colour (0xffd8dde3));
            g.drawEllipse (cx - ringR, cy - ringR, ringR * 2.0f, ringR * 2.0f, 5.5f);
            g.setColour (juce::Colours::black.withAlpha (0.6f));
            g.drawEllipse (cx - ringR - 2.5f, cy - ringR - 2.5f, (ringR + 2.5f) * 2.0f, (ringR + 2.5f) * 2.0f, 1.0f);

            // Оранжевый индикатор-стрелка текущего положения
            float indX = cx + std::sin (angle) * (radius - 13.0f);
            float indY = cy - std::cos (angle) * (radius - 13.0f);
            drawChromeSpike (g, indX, indY, angle + juce::MathConstants<float>::pi, 14.0f, 6.0f);
            g.setColour (juce::Colour (0xffff7b3a));
            g.fillEllipse (indX - 3.5f, indY - 3.5f, 7.0f, 7.0f);
        }
        else
        {
            // МАЛЫЕ ПИРСИНГ-КРУТИЛКИ (Циркуляры / Подковы с шариками и шипами)
            g.setColour (juce::Colour (0xff101114));
            g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
            g.setColour (juce::Colour (0xff4c5057));
            g.drawEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.5f);

            // Дуга прогресса
            juce::Path prog;
            prog.addCentredArc (cx, cy, radius - 2.0f, radius - 2.0f, 0.0f, rotaryStartAngle, angle, true);
            g.setColour (juce::Colour (0xffc9643b));
            g.strokePath (prog, juce::PathStrokeType (2.0f));

            // Стальной циркуляр (подкова пирсинга)
            float pR = radius * 0.62f;
            juce::Path horseshoe;
            horseshoe.addCentredArc (cx, cy, pR, pR, angle, -2.35f, 2.35f, true);
            g.setColour (juce::Colour (0xffcfd4dc));
            g.strokePath (horseshoe, juce::PathStrokeType (4.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            // Шарики на концах циркуляра
            float a1 = angle - 2.35f;
            float a2 = angle + 2.35f;
            drawChromeBall (g, cx + std::sin (a1) * pR, cy - std::cos (a1) * pR, 4.2f);
            drawChromeBall (g, cx + std::sin (a2) * pR, cy - std::cos (a2) * pR, 4.2f);

            // Шип-указатель на вершине дуги
            float tipX = cx + std::sin (angle) * (pR + 1.5f);
            float tipY = cy - std::cos (angle) * (pR + 1.5f);
            drawChromeSpike (g, tipX, tipY, angle, 7.5f, 3.2f);
        }
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float, float,
                           const juce::Slider::SliderStyle, juce::Slider&) override
    {
        float trackWidth = 6.0f;
        float cx = x + width * 0.5f;

        g.setColour (juce::Colour (0xff0b0c0e));
        g.fillRect (cx - trackWidth * 0.5f, (float) y, trackWidth, (float) height);
        g.setColour (juce::Colour (0xff3c4047));
        g.drawRect (cx - trackWidth * 0.5f, (float) y, trackWidth, (float) height, 1.0f);

        float fillBottom = (float) (y + height);
        if (fillBottom > sliderPos)
        {
            g.setColour (juce::Colour (0xffb5542c));
            g.fillRect (cx - trackWidth * 0.5f + 1.0f, sliderPos, trackWidth - 2.0f, fillBottom - sliderPos);
        }

        // Металлический бегунок с заклёпками
        float thumbW = (float) width - 6.0f;
        float thumbH = 11.0f;
        g.setColour (juce::Colour (0xffc2c7cf));
        g.fillRect (cx - thumbW * 0.5f, sliderPos - thumbH * 0.5f, thumbW, thumbH);
        g.setColour (juce::Colours::black);
        g.drawRect (cx - thumbW * 0.5f, sliderPos - thumbH * 0.5f, thumbW, thumbH, 1.2f);
        drawChromeBall (g, cx - thumbW * 0.3f, sliderPos, 2.0f);
        drawChromeBall (g, cx + thumbW * 0.3f, sliderPos, 2.0f);
    }
};

class HaasSequencerAudioProcessorEditor : public juce::AudioProcessorEditor,
                                          private juce::Timer
{
public:
    explicit HaasSequencerAudioProcessorEditor (HaasSequencerAudioProcessor&);
    ~HaasSequencerAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void generateHeavyMetalBackground();

    HaasSequencerAudioProcessor& audioProcessor;
    HeavyMetalPiercingLnF metalLnf;
    juce::Image backgroundCache;

    // Пресеты и кнопки
    juce::ComboBox presetBox;
    juce::TextButton prevPresetBtn { "<" };
    juce::TextButton nextPresetBtn { ">" };
    juce::TextButton randBtn { juce::String::fromUTF8 ("РАНДОМ") };
    juce::TextButton mutateBtn { juce::String::fromUTF8 ("МУТАЦИЯ") };
    juce::TextButton mirrorBtn { juce::String::fromUTF8 ("L<->R") };
    juce::TextButton shiftLeftBtn { "<<" };
    juce::TextButton shiftRightBtn { ">>" };
    juce::TextButton resetBtn { juce::String::fromUTF8 ("СБРОС") };

    // Главная макро-ручка (одна на всё)
    juce::Slider masterMacroSlider;
    juce::Label masterMacroLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterMacroAtt;

    // 5 малых пирсинг-крутилок
    struct KnobUnit
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };
    std::array<KnobUnit, 5> smallKnobs;

    // Переключатели мониторинга
    juce::TextButton invertRBtn { juce::String::fromUTF8 ("ФАЗА R") };
    juce::TextButton monoTestBtn { juce::String::fromUTF8 ("МОНО") };
    juce::TextButton deltaBtn { juce::String::fromUTF8 ("ДЕЛЬТА") };
    juce::TextButton limiterBtn { juce::String::fromUTF8 ("КЛИППЕР") };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> invertRAtt, monoTestAtt, deltaAtt, limiterAtt;

    // 8 шагов секвенсора
    struct StepUI
    {
        juce::ComboBox channelBox;
        juce::Slider delaySlider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> chAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> delAttachment;
    };
    std::array<StepUI, 8> steps;
    int highlightedStep = 0;

    juce::TooltipWindow tooltipWindow { this, 250 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HaasSequencerAudioProcessorEditor)
};
