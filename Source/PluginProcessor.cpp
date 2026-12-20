#include "PluginProcessor.h"
#include "PluginEditor.h"

GhostMixProcessor::GhostMixProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Entrada", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Saida", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "GhostMix", criarLayout()) {}

juce::AudioProcessorValueTreeState::ParameterLayout GhostMixProcessor::criarLayout() {
    using namespace juce;
    auto knob = [](const char* id, const char* nome, float padrao) {
        return std::make_unique<AudioParameterFloat>(
            ParameterID{id, 1}, nome,
            NormalisableRange<float>(0.0f, 1.0f, 0.01f), padrao,
            AudioParameterFloatAttributes().withLabel("%")
                .withStringFromValueFunction(
                    [](float v, int) { return String((int)std::round(v * 100)); }));
    };
    return {knob("colada", "Colada", 0.5f),   knob("grave", "Gravez\xc3\xa3o", 0.3f),
            knob("brilho", "Brilho", 0.3f),   knob("reverb", "Reverb", 0.25f),
            knob("sibilancia", "Sibil\xc3\xa2ncia", 0.5f),
            knob("punch", "Punch", 0.3f),
            std::make_unique<AudioParameterFloat>(
                ParameterID{"saida", 1}, "Sa\xc3\xad" "da",
                NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f,
                AudioParameterFloatAttributes().withLabel("dB"))};
}

bool GhostMixProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    return layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void GhostMixProcessor::prepareToPlay(double sampleRate, int) {
    dsp.prepare(sampleRate);
}

void GhostMixProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                     juce::MidiBuffer&) {
    juce::ScopedNoDenormals semDenormais;
    ghost::Params p;
    p.colada     = apvts.getRawParameterValue("colada")->load();
    p.grave      = apvts.getRawParameterValue("grave")->load();
    p.brilho     = apvts.getRawParameterValue("brilho")->load();
    p.reverb     = apvts.getRawParameterValue("reverb")->load();
    p.sibilancia = apvts.getRawParameterValue("sibilancia")->load();
    p.punch      = apvts.getRawParameterValue("punch")->load();
    p.saidaDb    = apvts.getRawParameterValue("saida")->load();
    p.seco       = p.reverb < 0.01f;
    dsp.setParams(p);
    if (buffer.getNumChannels() >= 2)
        dsp.process(buffer.getWritePointer(0), buffer.getWritePointer(1),
                    buffer.getNumSamples());
}

juce::String GhostMixProcessor::aplicarDescricao(const juce::String& descricao) {
    auto r = ghost::interpretarDescricao(descricao.toStdString());
    auto setKnob = [&](const char* id, float valor) {
        if (auto* param = apvts.getParameter(id))
            param->setValueNotifyingHost(param->convertTo0to1(valor));
    };
    setKnob("colada", r.params.colada);
    setKnob("grave", r.params.grave);
    setKnob("brilho", r.params.brilho);
    setKnob("reverb", r.params.seco ? 0.0f : r.params.reverb);
    setKnob("sibilancia", r.params.sibilancia);
    setKnob("punch", r.params.punch);

    juce::String texto;
    for (auto& a : r.aplicadas) texto += juce::String::fromUTF8(a.c_str()) + "  ·  ";
    for (auto& a : r.avisos) texto += juce::String::fromUTF8(a.c_str()) + "  ";
    return texto.isEmpty() ? "Nada entendido." : texto;
}

juce::AudioProcessorEditor* GhostMixProcessor::createEditor() {
    return new GhostMixEditor(*this);
}

void GhostMixProcessor::getStateInformation(juce::MemoryBlock& dest) {
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary(*xml, dest);
}

void GhostMixProcessor::setStateInformation(const void* data, int size) {
    if (auto xml = getXmlFromBinary(data, size))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new GhostMixProcessor();
}
