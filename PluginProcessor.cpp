#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

HaasSequencerAudioProcessor::HaasSequencerAudioProcessor()
    : AudioProcessor (BusesProperties()
                      .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    delayBufferL.resize (bufferSize, 0.0f);
    delayBufferR.resize (bufferSize, 0.0f);

    for (int i = 0; i < scopeSize; ++i)
    {
        scopeL[i].store (0.0f);
        scopeR[i].store (0.0f);
    }

    pMacro     = apvts.getRawParameterValue ("macro");
    pWidth     = apvts.getRawParameterValue ("width");
    pSat       = apvts.getRawParameterValue ("sat");
    pDirt      = apvts.getRawParameterValue ("dirt");
    pFlutter   = apvts.getRawParameterValue ("flutter");
    pCrossfeed = apvts.getRawParameterValue ("crossfeed");
    pInvertR   = apvts.getRawParameterValue ("invertR");
    pMonoTest  = apvts.getRawParameterValue ("monoTest");
    pDelta     = apvts.getRawParameterValue ("delta");
    pLimiter   = apvts.getRawParameterValue ("limiter");

    for (int i = 0; i < 8; ++i)
    {
        pStepCh[i]  = apvts.getRawParameterValue ("ch" + juce::String (i));
        pStepDel[i] = apvts.getRawParameterValue ("del" + juce::String (i));
    }

    initPresets();
    setCurrentProgram (0);
}

juce::AudioProcessorValueTreeState::ParameterLayout HaasSequencerAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Главная макро-ручка (отвечает за всё)
    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        "macro", juce::String::fromUTF8 ("ГЛАВНЫЙ СДВИГ"),
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 75.0f));

    // 5 пирсинг-ручек вокруг центрального кольца
    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        "width", juce::String::fromUTF8 ("ШИРИНА"),
        juce::NormalisableRange<float> (0.0f, 200.0f, 1.0f), 100.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        "sat", juce::String::fromUTF8 ("РЖАВЧИНА"),
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 25.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        "dirt", juce::String::fromUTF8 ("ЛОУ-ФАЙ"),
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 10.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        "flutter", juce::String::fromUTF8 ("ДРИФТ"),
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 15.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        "crossfeed", juce::String::fromUTF8 ("КРОССФИД"),
        juce::NormalisableRange<float> (0.0f, 50.0f, 1.0f), 8.0f));

    // Кнопки мониторинга
    params.push_back (std::make_unique<juce::AudioParameterBool>("invertR", juce::String::fromUTF8 ("ФАЗА R"), false));
    params.push_back (std::make_unique<juce::AudioParameterBool>("monoTest", juce::String::fromUTF8 ("МОНО"), false));
    params.push_back (std::make_unique<juce::AudioParameterBool>("delta", juce::String::fromUTF8 ("ДЕЛЬТА"), false));
    params.push_back (std::make_unique<juce::AudioParameterBool>("limiter", juce::String::fromUTF8 ("КЛИППЕР"), true));

    // 8 шагов секвенсора
    for (int i = 0; i < 8; ++i)
    {
        params.push_back (std::make_unique<juce::AudioParameterChoice>(
            "ch" + juce::String (i), juce::String::fromUTF8 ("Канал ") + juce::String (i + 1),
            juce::StringArray { juce::String::fromUTF8 ("ВЫКЛ"), "L", "R" },
            (i % 2 == 0) ? 2 : 1));

        params.push_back (std::make_unique<juce::AudioParameterFloat>(
            "del" + juce::String (i), juce::String::fromUTF8 ("Задержка ") + juce::String (i + 1),
            juce::NormalisableRange<float> (0.0f, 35.0f, 0.05f, 0.6f), 1.0f));
    }

    return { params.begin(), params.end() };
}

void HaasSequencerAudioProcessor::initPresets()
{
    presets = {
        { juce::String::fromUTF8 ("01. Кастом: R1 -> L2 -> L0.5 -> R0.5"), 2, 18.0f, 75.0f,
          { 2, 1, 1, 2, 2, 1, 1, 2 }, { 1.0f, 2.0f, 0.5f, 0.5f, 1.0f, 2.0f, 0.5f, 0.5f } },
        { juce::String::fromUTF8 ("02. Микро-маятник (0.8 мс)"), 2, 15.0f, 70.0f,
          { 2, 1, 2, 1, 2, 1, 2, 1 }, { 0.8f, 0.8f, 0.8f, 0.8f, 0.8f, 0.8f, 0.8f, 0.8f } },
        { juce::String::fromUTF8 ("03. Тонкий пульс (0.5 / 1.5 мс)"), 0, 12.0f, 80.0f,
          { 2, 1, 2, 1, 2, 1, 2, 1 }, { 0.5f, 1.5f, 0.5f, 1.5f, 0.5f, 1.5f, 0.5f, 1.5f } },
        { juce::String::fromUTF8 ("04. Широкий кокон (12 мс)"), 5, 50.0f, 85.0f,
          { 2, 1, 2, 1, 2, 1, 2, 1 }, { 12.0f, 12.0f, 12.0f, 12.0f, 12.0f, 12.0f, 12.0f, 12.0f } },
        { juce::String::fromUTF8 ("05. Ультра-объём (18 / 24 мс)"), 5, 65.0f, 90.0f,
          { 2, 1, 2, 1, 2, 1, 2, 1 }, { 18.0f, 24.0f, 18.0f, 24.0f, 18.0f, 24.0f, 18.0f, 24.0f } },
        { juce::String::fromUTF8 ("06. Witch Lead: Рваный сдвиг"), 0, 6.0f, 85.0f,
          { 2, 0, 1, 2, 0, 1, 1, 2 }, { 3.5f, 0.0f, 7.0f, 1.5f, 0.0f, 11.0f, 2.0f, 5.0f } },
        { juce::String::fromUTF8 ("07. Сломанная кассета"), 0, 15.0f, 80.0f,
          { 1, 2, 1, 0, 2, 1, 2, 2 }, { 4.2f, 1.1f, 8.5f, 0.0f, 3.3f, 6.7f, 0.9f, 12.0f } },
        { juce::String::fromUTF8 ("08. Холодный металл (гребёнка)"), 0, 3.0f, 75.0f,
          { 2, 1, 2, 1, 2, 1, 2, 1 }, { 1.2f, 2.4f, 0.6f, 1.8f, 3.1f, 0.9f, 2.7f, 1.4f } },
        { juce::String::fromUTF8 ("09. Лестница расширения R -> L"), 2, 25.0f, 80.0f,
          { 2, 1, 2, 1, 2, 1, 2, 1 }, { 0.5f, 1.5f, 3.0f, 6.0f, 10.0f, 15.0f, 20.0f, 25.0f } },
        { juce::String::fromUTF8 ("10. Статика: Правый +1.0 мс"), 5, 20.0f, 75.0f,
          { 2, 2, 2, 2, 2, 2, 2, 2 }, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
        { juce::String::fromUTF8 ("11. Статика: Левый +1.0 мс"), 5, 20.0f, 75.0f,
          { 1, 1, 1, 1, 1, 1, 1, 1 }, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
        { juce::String::fromUTF8 ("12. Статика: Супер-ширина +18 мс"), 5, 20.0f, 85.0f,
          { 2, 2, 2, 2, 2, 2, 2, 2 }, { 18.0f, 18.0f, 18.0f, 18.0f, 18.0f, 18.0f, 18.0f, 18.0f } }
    };
}

int HaasSequencerAudioProcessor::getNumPrograms() { return static_cast<int> (presets.size()); }

const juce::String HaasSequencerAudioProcessor::getProgramName (int index)
{
    if (index >= 0 && index < getNumPrograms())
        return presets[index].name;
    return {};
}

void HaasSequencerAudioProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= getNumPrograms())
        return;

    currentPresetIndex = index;
    const auto& p = presets[index];

    auto setParam = [this] (const juce::String& id, float val)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (val));
    };

    setParam ("macro", p.macroAmount);
    for (int i = 0; i < 8; ++i)
    {
        setParam ("ch" + juce::String (i), static_cast<float> (p.channels[i]));
        setParam ("del" + juce::String (i), p.delays[i]);
    }
}

void HaasSequencerAudioProcessor::randomizePattern()
{
    for (int i = 0; i < 8; ++i)
    {
        int ch = rng.nextInt (10) < 2 ? 0 : (rng.nextBool() ? 1 : 2);
        float del = std::round (rng.nextFloat() * rng.nextFloat() * 22.0f * 20.0f) / 20.0f;
        if (auto* p = apvts.getParameter ("ch" + juce::String (i)))
            p->setValueNotifyingHost (p->convertTo0to1 ((float) ch));
        if (auto* p = apvts.getParameter ("del" + juce::String (i)))
            p->setValueNotifyingHost (p->convertTo0to1 (del));
    }
}

void HaasSequencerAudioProcessor::mutatePattern()
{
    for (int i = 0; i < 8; ++i)
    {
        float cur = pStepDel[i]->load();
        float delta = (rng.nextFloat() - 0.5f) * 2.5f;
        float next = juce::jlimit (0.0f, 35.0f, std::round ((cur + delta) * 20.0f) / 20.0f);
        if (auto* p = apvts.getParameter ("del" + juce::String (i)))
            p->setValueNotifyingHost (p->convertTo0to1 (next));
    }
}

void HaasSequencerAudioProcessor::mirrorPattern()
{
    for (int i = 0; i < 8; ++i)
    {
        int cur = static_cast<int> (pStepCh[i]->load());
        int mirrored = (cur == 1) ? 2 : (cur == 2 ? 1 : 0);
        if (auto* p = apvts.getParameter ("ch" + juce::String (i)))
            p->setValueNotifyingHost (p->convertTo0to1 ((float) mirrored));
    }
}

void HaasSequencerAudioProcessor::shiftPattern (int dir)
{
    std::array<int, 8> chs;
    std::array<float, 8> dels;
    for (int i = 0; i < 8; ++i)
    {
        chs[i] = static_cast<int> (pStepCh[i]->load());
        dels[i] = pStepDel[i]->load();
    }
    for (int i = 0; i < 8; ++i)
    {
        int src = (i - dir + 8) % 8;
        if (auto* p = apvts.getParameter ("ch" + juce::String (i)))
            p->setValueNotifyingHost (p->convertTo0to1 ((float) chs[src]));
        if (auto* p = apvts.getParameter ("del" + juce::String (i)))
            p->setValueNotifyingHost (p->convertTo0to1 (dels[src]));
    }
}

void HaasSequencerAudioProcessor::resetPattern()
{
    setCurrentProgram (0);
}

bool HaasSequencerAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo();
}

void HaasSequencerAudioProcessor::prepareToPlay (double sampleRate, int)
{
    isPrepared.store (false);
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;

    std::fill (delayBufferL.begin(), delayBufferL.end(), 0.0f);
    std::fill (delayBufferR.begin(), delayBufferR.end(), 0.0f);
    writeIndex = 0;
    internalPhase = 0.0;

    dcInL = dcOutL = dcInR = dcOutR = holdL = holdR = 0.0f;
    crushCounter = 0;

    smoothDelayL.reset (currentSampleRate, 0.018);
    smoothDelayR.reset (currentSampleRate, 0.018);

    isPrepared.store (true);
}

void HaasSequencerAudioProcessor::releaseResources()
{
    isPrepared.store (false);
}

inline float HaasSequencerAudioProcessor::hermiteInterpolate (const std::vector<float>& buf, int mask, float readPos) const
{
    int i1 = static_cast<int> (std::floor (readPos));
    float frac = readPos - static_cast<float> (i1);

    float y0 = buf[(i1 - 1) & mask];
    float y1 = buf[i1 & mask];
    float y2 = buf[(i1 + 1) & mask];
    float y3 = buf[(i1 + 2) & mask];

    float c0 = y1;
    float c1 = 0.5f * (y2 - y0);
    float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);

    return ((c3 * frac + c2) * frac + c1) * frac + c0;
}

void HaasSequencerAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (! isPrepared.load() || buffer.getNumChannels() < 2)
        return;

    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0)
        return;

    double bpm = 120.0;
    double ppqPosition = -1.0;
    bool isPlaying = false;

    if (auto* playHead = getPlayHead())
    {
        if (auto pos = playHead->getPosition())
        {
            if (pos->getBpm().hasValue() && *pos->getBpm() > 10.0)
                bpm = *pos->getBpm();
            if (pos->getPpqPosition().hasValue())
                ppqPosition = *pos->getPpqPosition();
            isPlaying = pos->getIsPlaying();
        }
    }

    // Шаг 1/8 такта
    double stepBeats = 0.5;
    double beatsPerSample = (bpm / 60.0) / currentSampleRate;

    // Главная макро-ручка (0..100%) масштабирует весь эффект
    float macro = pMacro->load() * 0.01f;
    float macroDelayScale = 0.15f + macro * 1.45f; // от 0.15x до 1.6x
    float mix = juce::jlimit (0.0f, 1.0f, macro * 1.25f);

    float width     = (pWidth->load() * 0.01f) * (0.6f + macro * 0.6f);
    float satAmount = (pSat->load() * 0.01f) * macro;
    float dirtAmt   = (pDirt->load() * 0.01f) * macro;
    float flutter   = (pFlutter->load() * 0.01f) * macro;
    float crossfeed = (pCrossfeed->load() * 0.01f) * macro;

    bool invertR    = pInvertR->load() > 0.5f;
    bool monoTest   = pMonoTest->load() > 0.5f;
    bool deltaMode  = pDelta->load() > 0.5f;
    bool useLimiter = pLimiter->load() > 0.5f;

    int crushFactor = 1 + static_cast<int> (dirtAmt * 16.0f);

    int stepChannels[8];
    float stepDelays[8];
    for (int s = 0; s < 8; ++s)
    {
        stepChannels[s] = static_cast<int> (pStepCh[s]->load());
        stepDelays[s]   = pStepDel[s]->load() * macroDelayScale;
    }

    float* leftChannel  = buffer.getWritePointer (0);
    float* rightChannel = buffer.getWritePointer (1);

    float corrNum = 0.0f, corrDenL = 0.0f, corrDenR = 0.0f;
    int scPos = scopeWritePos.load();

    for (int i = 0; i < numSamples; ++i)
    {
        double currentBeat = (isPlaying && ppqPosition >= 0.0)
            ? (ppqPosition + i * beatsPerSample)
            : internalPhase;

        if (! (isPlaying && ppqPosition >= 0.0))
            internalPhase += beatsPerSample;

        int step = (static_cast<int> (std::floor (currentBeat / stepBeats)) % 8 + 8) % 8;
        if (i == 0)
            activeStep.store (step);

        flutterPhase += (2.0 * juce::MathConstants<double>::pi * 3.8) / currentSampleRate;
        if (flutterPhase > 6.2831853) flutterPhase -= 6.2831853;
        float wowMs = flutter * 0.25f * static_cast<float> (std::sin (flutterPhase));

        float targetMsL = (stepChannels[step] == 1) ? juce::jmax (0.0f, stepDelays[step] + wowMs) : 0.0f;
        float targetMsR = (stepChannels[step] == 2) ? juce::jmax (0.0f, stepDelays[step] + wowMs) : 0.0f;

        smoothDelayL.setTargetValue (static_cast<float> ((targetMsL / 1000.0) * currentSampleRate));
        smoothDelayR.setTargetValue (static_cast<float> ((targetMsR / 1000.0) * currentSampleRate));

        float dL = smoothDelayL.getNextValue();
        float dR = smoothDelayR.getNextValue();

        if (i == 0)
        {
            currentDelayMsL.store (static_cast<float> ((dL / currentSampleRate) * 1000.0));
            currentDelayMsR.store (static_cast<float> ((dR / currentSampleRate) * 1000.0));
        }

        float inL = leftChannel[i];
        float inR = rightChannel[i];

        delayBufferL[writeIndex] = inL;
        delayBufferR[writeIndex] = inR;

        float readPosL = static_cast<float> (writeIndex + bufferSize) - dL;
        float readPosR = static_cast<float> (writeIndex + bufferSize) - dR;

        float wetL = hermiteInterpolate (delayBufferL, bufferMask, readPosL);
        float wetR = hermiteInterpolate (delayBufferR, bufferMask, readPosR);

        if (invertR)
            wetR = -wetR;

        if (crushFactor > 1)
        {
            if (++crushCounter >= crushFactor)
            {
                crushCounter = 0;
                holdL = wetL;
                holdR = wetR;
            }
            wetL = holdL;
            wetR = holdR;
        }

        if (satAmount > 0.001f)
        {
            float drive = 1.0f + satAmount * 4.5f;
            wetL = std::tanh (wetL * drive) / std::tanh (drive);
            wetR = std::tanh (wetR * drive) / std::tanh (drive);
        }

        if (crossfeed > 0.001f)
        {
            float cfL = wetL * (1.0f - crossfeed) + wetR * crossfeed;
            float cfR = wetR * (1.0f - crossfeed) + wetL * crossfeed;
            wetL = cfL;
            wetR = cfR;
        }

        float outL = inL * (1.0f - mix) + wetL * mix;
        float outR = inR * (1.0f - mix) + wetR * mix;

        if (deltaMode)
        {
            outL -= inL;
            outR -= inR;
        }

        float mid  = 0.5f * (outL + outR);
        float side = 0.5f * (outL - outR) * width;
        outL = mid + side;
        outR = mid - side;

        if (monoTest)
        {
            float monoSum = 0.5f * (outL + outR);
            outL = monoSum;
            outR = monoSum;
        }

        float nextDcL = outL - dcInL + 0.995f * dcOutL;
        dcInL = outL; dcOutL = nextDcL; outL = nextDcL;

        float nextDcR = outR - dcInR + 0.995f * dcOutR;
        dcInR = outR; dcOutR = nextDcR; outR = nextDcR;

        if (useLimiter)
        {
            outL = std::tanh (outL);
            outR = std::tanh (outR);
        }

        leftChannel[i]  = outL;
        rightChannel[i] = outR;

        corrNum  += outL * outR;
        corrDenL += outL * outL;
        corrDenR += outR * outR;

        if ((i & 7) == 0)
        {
            scopeL[scPos].store (outL);
            scopeR[scPos].store (outR);
            scPos = (scPos + 1) & (scopeSize - 1);
        }

        writeIndex = (writeIndex + 1) & bufferMask;
    }

    scopeWritePos.store (scPos);

    float denom = std::sqrt (corrDenL * corrDenR);
    if (denom > 1e-6f)
        phaseCorrelation.store (juce::jlimit (-1.0f, 1.0f, corrNum / denom));
}

void HaasSequencerAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void HaasSequencerAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessorEditor* HaasSequencerAudioProcessor::createEditor()
{
    return new HaasSequencerAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new HaasSequencerAudioProcessor();
}
