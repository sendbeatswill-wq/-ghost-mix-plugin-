#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

// Interface simples e direta: campo de descrição em cima, knobs embaixo.
// Visual branco/preto/dourado da Ghost.
class GhostMixEditor : public juce::AudioProcessorEditor {
public:
    explicit GhostMixEditor(GhostMixProcessor& p)
        : AudioProcessorEditor(&p), processor(p) {
        titulo.setText("GHOST MIX por Descri\xc3\xa7\xc3\xa3o", juce::dontSendNotification);
        titulo.setFont(juce::Font(juce::FontOptions(22.0f, juce::Font::bold)));
        titulo.setColour(juce::Label::textColourId, juce::Colours::black);
        addAndMakeVisible(titulo);

        descricao.setMultiLine(false);
        descricao.setTextToShowWhenEmpty(
            "Descreve o som: voz colada, gravez\xc3\xa3o, pouco reverb, tira a sibil\xc3\xa2ncia...",
            juce::Colours::grey);
        descricao.onReturnKey = [this] { aplicar(); };
        addAndMakeVisible(descricao);

        botao.setButtonText("Aplicar");
        botao.onClick = [this] { aplicar(); };
        addAndMakeVisible(botao);

        entendido.setColour(juce::Label::textColourId, juce::Colours::darkgrey);
        entendido.setFont(juce::Font(juce::FontOptions(13.0f)));
        addAndMakeVisible(entendido);

        const char* ids[] = {"colada", "grave", "brilho", "reverb",
                             "sibilancia", "punch", "saida"};
        const char* nomes[] = {"Colada", "Gravez\xc3\xa3o", "Brilho", "Reverb",
                               "Sibil\xc3\xa2ncia", "Punch", "Sa\xc3\xad" "da"};
        for (int i = 0; i < 7; ++i) {
            auto* slider = sliders.add(new juce::Slider(
                juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow));
            slider->setColour(juce::Slider::rotarySliderFillColourId,
                              juce::Colour(0xffc9a227)); // dourado Ghost
            addAndMakeVisible(slider);
            attachments.add(new juce::AudioProcessorValueTreeState::SliderAttachment(
                processor.apvts, ids[i], *slider));
            auto* rotulo = rotulos.add(new juce::Label({}, nomes[i]));
            rotulo->setJustificationType(juce::Justification::centred);
            rotulo->setColour(juce::Label::textColourId, juce::Colours::black);
            addAndMakeVisible(rotulo);
        }
        setSize(640, 340);
    }

    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colours::white);
        g.setColour(juce::Colour(0xffc9a227));
        g.fillRect(0, 52, getWidth(), 3);
    }

    void resized() override {
        auto area = getLocalBounds().reduced(16);
        titulo.setBounds(area.removeFromTop(34));
        area.removeFromTop(14);
        auto linha = area.removeFromTop(36);
        botao.setBounds(linha.removeFromRight(110));
        linha.removeFromRight(8);
        descricao.setBounds(linha);
        entendido.setBounds(area.removeFromTop(30));
        area.removeFromTop(6);
        int largura = area.getWidth() / 7;
        for (int i = 0; i < 7; ++i) {
            auto coluna = area.removeFromLeft(largura);
            rotulos[i]->setBounds(coluna.removeFromBottom(22));
            sliders[i]->setBounds(coluna);
        }
    }

private:
    void aplicar() {
        entendido.setText(processor.aplicarDescricao(descricao.getText()),
                          juce::dontSendNotification);
    }
    GhostMixProcessor& processor;
    juce::Label titulo, entendido;
    juce::TextEditor descricao;
    juce::TextButton botao;
    juce::OwnedArray<juce::Slider> sliders;
    juce::OwnedArray<juce::Label> rotulos;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> attachments;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GhostMixEditor)
};
