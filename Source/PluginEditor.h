#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "PluginProcessor.h"
#include "ui/LevelMeter.h"

/** Phase-1-Oberflaeche: Amp/Box laden, Regler, Pegelanzeigen. */
class AmpEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit AmpEditor (AmpProcessor&);
    ~AmpEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

private:
    struct Knob
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void addKnob (Knob& k, const juce::String& paramId, const juce::String& text);
    void chooseAmp();
    void chooseCab();
    void refreshStatus();
    void timerCallback() override;

    AmpProcessor& processor;
    juce::LookAndFeel_V4 lnf;

    juce::TextButton loadAmpButton { "Amp laden ..." }, loadCabButton { "Box laden ..." }, audioButton { "Audio-Einstellungen" };
    juce::Label ampInfo, cabInfo, statusLabel, cpuLabel, presetLabel;

    // Auswahl: Werks-Preset, Amp (eingebaut oder eigenes Capture), Box (eingebaut oder eigene IR)
    juce::ComboBox presetBox, ampSelect, cabSelect;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> ampSelectAtt, cabSelectAtt;

    Knob gain, gate, bass, middle, treble, presence, master;

    juce::ToggleButton gateOn { "Gate" }, cabOn { "Box" }, normalize { "Lautheit angleichen" }, calibrate { "Eingang kalibrieren" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> gateOnAtt, cabOnAtt, normalizeAtt, calibrateAtt;

    juce::Slider interfaceDbu { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    juce::Label interfaceLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> interfaceAtt;

    juce::ComboBox inputChannel;
    juce::Label inputChannelLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> inputChannelAtt;

    ga::LevelMeterComponent inMeter, outMeter;

    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<int> ampPanel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AmpEditor)
};
