// Ghost Mix por Descrição — plugin VST3 pro FL Studio (JUCE).
// Descreve o som em português, aperta "Aplicar" e os knobs se montam sozinhos.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "GhostDSP.h"
#include "IntentParser.h"

class GhostMixProcessor : public juce::AudioProcessor {
public:
    GhostMixProcessor();
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Ghost Mix"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Padrao"; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& dest) override;
    void setStateInformation(const void* data, int size) override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    juce::AudioProcessorValueTreeState apvts;
    // Aplica uma descrição em português: move os knobs e devolve o que entendeu.
    juce::String aplicarDescricao(const juce::String& descricao);

private:
    ghost::GhostMix dsp;
    static juce::AudioProcessorValueTreeState::ParameterLayout criarLayout();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GhostMixProcessor)
};
