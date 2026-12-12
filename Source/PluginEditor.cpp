#include "PluginEditor.h"

#if JucePlugin_Build_Standalone
 #include <juce_audio_utils/juce_audio_utils.h>
 #include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#endif

namespace
{
const juce::Colour bg (0xff1b1d21), panel (0xff26292e), accent (0xffe8a33d), text (0xffeeeeee), quiet (0xff9aa0a6);

bool isAmpFile (const juce::String& f) { return f.endsWithIgnoreCase (".nam"); }
bool isCabFile (const juce::String& f) { return f.endsWithIgnoreCase (".wav"); }
} // namespace

AmpEditor::AmpEditor (AmpProcessor& p)
    : AudioProcessorEditor (p), processor (p),
      inMeter (p.getEngine().inputMeter, "IN"), outMeter (p.getEngine().outputMeter, "OUT")
{
    lnf.setColourScheme (juce::LookAndFeel_V4::getMidnightColourScheme());
    lnf.setColour (juce::Slider::rotarySliderFillColourId, accent);
    lnf.setColour (juce::Slider::thumbColourId, accent);
    lnf.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    lnf.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff33373d));
    lnf.setColour (juce::ToggleButton::tickColourId, accent);
    setLookAndFeel (&lnf);

    auto& params = p.getParameters();

    for (auto* b : { &loadAmpButton, &loadCabButton, &audioButton })
        addAndMakeVisible (b);
    loadAmpButton.onClick = [this] { chooseAmp(); };
    loadCabButton.onClick = [this] { chooseCab(); };

#if JucePlugin_Build_Standalone
    audioButton.onClick = []
    {
        if (auto* holder = juce::StandalonePluginHolder::getInstance())
            holder->showAudioSettingsDialog();
    };
    audioButton.setVisible (juce::JUCEApplicationBase::isStandaloneApp());
#else
    audioButton.setVisible (false);
#endif

    // Amp- und Box-Auswahl: Eintraege kommen aus den Parametern (eingebaute Modelle + "Eigenes ...")
    if (auto* ap = dynamic_cast<juce::AudioParameterChoice*> (params.getParameter ("ampType")))
        ampSelect.addItemList (ap->choices, 1);
    if (auto* cp = dynamic_cast<juce::AudioParameterChoice*> (params.getParameter ("cabType")))
        cabSelect.addItemList (cp->choices, 1);
    for (auto* c : { &ampSelect, &cabSelect })
    {
        c->setColour (juce::ComboBox::textColourId, text);
        addAndMakeVisible (c);
    }
    ampSelectAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (params, "ampType", ampSelect);
    cabSelectAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (params, "cabType", cabSelect);

    presetLabel.setText ("Preset:", juce::dontSendNotification);
    presetLabel.setColour (juce::Label::textColourId, quiet);
    addAndMakeVisible (presetLabel);
    presetBox.addSectionHeading ("Echte Amps (NAM-Captures)");
    for (int i = 0; i < processor.getNumFactoryPresets(); ++i)
    {
        if (i == AmpProcessor::getFirstDspPresetIndex())
            presetBox.addSectionHeading ("Synthetisch (DSP)");
        presetBox.addItem (processor.getFactoryPresetName (i), i + 1);
    }
    presetBox.setTextWhenNothingSelected ("Werks-Preset waehlen ...");
    presetBox.onChange = [this]
    {
        if (const int id = presetBox.getSelectedId(); id > 0)
            processor.applyFactoryPreset (id - 1);
    };
    addAndMakeVisible (presetBox);

    for (auto* l : { &ampInfo, &cabInfo, &statusLabel, &cpuLabel })
    {
        l->setFont (juce::FontOptions (13.0f));
        l->setColour (juce::Label::textColourId, quiet);
        addAndMakeVisible (l);
    }
    statusLabel.setColour (juce::Label::textColourId, juce::Colour (0xffff6b5e));
    cpuLabel.setJustificationType (juce::Justification::centredRight);

    addKnob (gain, "input", "GAIN");
    addKnob (gate, "gate", "GATE");
    addKnob (bass, "bass", "BASS");
    addKnob (middle, "middle", "MIDDLE");
    addKnob (treble, "treble", "TREBLE");
    addKnob (presence, "presence", "PRESENCE");
    addKnob (master, "master", "MASTER");

    for (auto* t : { &gateOn, &cabOn, &normalize, &calibrate })
        addAndMakeVisible (t);
    gateOnAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (params, "gateOn", gateOn);
    cabOnAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (params, "cabOn", cabOn);
    normalizeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (params, "normalize", normalize);
    calibrateAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (params, "calibrate", calibrate);

    interfaceLabel.setText ("Interface bei 0 dBFS:", juce::dontSendNotification);
    interfaceLabel.setColour (juce::Label::textColourId, quiet);
    interfaceDbu.setTextValueSuffix (" dBu");
    interfaceDbu.setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 20);
    addAndMakeVisible (interfaceLabel);
    addAndMakeVisible (interfaceDbu);
    interfaceAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (params, "interfaceDbu", interfaceDbu);

    inputChannelLabel.setText ("Eingang:", juce::dontSendNotification);
    inputChannelLabel.setColour (juce::Label::textColourId, quiet);
    inputChannel.addItemList ({ "Links", "Rechts", "Summe L+R" }, 1);
    addAndMakeVisible (inputChannelLabel);
    addAndMakeVisible (inputChannel);
    inputChannelAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (params, "inputChannel", inputChannel);

    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);

    processor.onStatusChanged = [this] { refreshStatus(); };
    refreshStatus();

    setResizable (true, true);
    setResizeLimits (820, 480, 1600, 900);
    setSize (980, 560);
    startTimerHz (4);
}

AmpEditor::~AmpEditor()
{
    processor.onStatusChanged = nullptr;
    setLookAndFeel (nullptr);
}

void AmpEditor::addKnob (Knob& k, const juce::String& paramId, const juce::String& labelText)
{
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
    k.slider.setTextValueSuffix (" dB");
    k.label.setText (labelText, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    k.label.setColour (juce::Label::textColourId, text);
    addAndMakeVisible (k.slider);
    addAndMakeVisible (k.label);
    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.getParameters(), paramId, k.slider);
}

void AmpEditor::chooseAmp()
{
    chooser = std::make_unique<juce::FileChooser> ("Amp-Capture waehlen", juce::File(), "*.nam");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& fc)
                          {
                              if (fc.getResult().existsAsFile())
                              {
                                  ampInfo.setText ("Lade ...", juce::dontSendNotification);
                                  processor.loadAmpModel (fc.getResult());
                              }
                          });
}

void AmpEditor::chooseCab()
{
    chooser = std::make_unique<juce::FileChooser> ("Box-IR waehlen", juce::File(), "*.wav");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& fc)
                          {
                              if (fc.getResult().existsAsFile())
                                  processor.loadCabImpulse (fc.getResult());
                          });
}

void AmpEditor::refreshStatus()
{
    ampInfo.setText (processor.getAmpInfo(), juce::dontSendNotification);
    cabInfo.setText (processor.getCabInfo(), juce::dontSendNotification);
    statusLabel.setText (processor.getLastError(), juce::dontSendNotification);
    repaint();
}

bool AmpEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files)
        if (isAmpFile (f) || isCabFile (f))
            return true;
    return false;
}

void AmpEditor::filesDropped (const juce::StringArray& files, int, int)
{
    for (auto& f : files)
    {
        if (isAmpFile (f))
            processor.loadAmpModel (juce::File (f));
        else if (isCabFile (f))
            processor.loadCabImpulse (juce::File (f));
    }
}

void AmpEditor::timerCallback()
{
    juce::String s;
    s << "CPU " << juce::String (juce::roundToInt (processor.getCpuLoad() * 100.0f)) << " %   "
      << juce::String (processor.getEngine().getSampleRate() / 1000.0, 1) << " kHz, Puffer "
      << processor.getEngine().getMaxBlockSize() << " ("
      << juce::String (1000.0 * processor.getEngine().getMaxBlockSize() / processor.getEngine().getSampleRate(), 1) << " ms)";
    cpuLabel.setText (s, juce::dontSendNotification);
}

void AmpEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);

    auto header = getLocalBounds().removeFromTop (56);
    g.setColour (juce::Colour (0xff121316));
    g.fillRect (header);
    g.setColour (accent);
    g.setFont (juce::FontOptions (24.0f, juce::Font::bold));
    g.drawText ("GitarrenAmp", header.reduced (16, 0), juce::Justification::centredLeft);

    // Amp-Kopf: Gehaeuse mit Frontplatte
    auto amp = ampPanel.toFloat();
    g.setColour (juce::Colour (0xff0e0f11));
    g.fillRoundedRectangle (amp, 14.0f);
    auto plate = amp.reduced (14.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3d43), plate.getX(), plate.getY(),
                                             juce::Colour (0xff24262a), plate.getX(), plate.getBottom(), false));
    g.fillRoundedRectangle (plate, 8.0f);
    g.setColour (accent.withAlpha (0.6f));
    g.drawRoundedRectangle (plate, 8.0f, 1.5f);

    if (! processor.getEngine().hasAmp())
    {
        g.setColour (quiet);
        g.setFont (juce::FontOptions (14.0f));
        g.drawText ("Waehle einen eingebauten Amp oder ziehe eine .nam-Datei (Amp) bzw. .wav-Datei (Box) hierher.",
                    plate.removeFromBottom (24.0f).toNearestInt(), juce::Justification::centred);
    }

    g.setColour (panel);
    g.fillRect (getLocalBounds().removeFromBottom (56));
}

void AmpEditor::resized()
{
    auto r = getLocalBounds();

    auto header = r.removeFromTop (56).reduced (12, 12);
    header.removeFromLeft (170);
    audioButton.setBounds (header.removeFromRight (170));
    header.removeFromRight (8);
    loadCabButton.setBounds (header.removeFromRight (130));
    header.removeFromRight (8);
    loadAmpButton.setBounds (header.removeFromRight (130));
    header.removeFromRight (16);
    presetLabel.setBounds (header.removeFromLeft (52));
    presetBox.setBounds (header.removeFromLeft (juce::jmin (240, header.getWidth())));

    auto footer = r.removeFromBottom (56).reduced (12, 8);
    cpuLabel.setBounds (footer.removeFromRight (290));
    const int meterW = footer.getWidth() / 2;
    inMeter.setBounds (footer.removeFromLeft (meterW).reduced (4, 0));
    outMeter.setBounds (footer.reduced (4, 0));

    r.reduce (16, 10);
    statusLabel.setBounds (r.removeFromTop (18));
    auto names = r.removeFromTop (54);
    auto left = names.removeFromLeft (names.getWidth() / 2).withTrimmedRight (12);
    ampSelect.setBounds (left.removeFromTop (28).withWidth (juce::jmin (260, left.getWidth())));
    ampInfo.setBounds (left);
    cabSelect.setBounds (names.removeFromTop (28).withWidth (juce::jmin (260, names.getWidth())));
    cabInfo.setBounds (names);

    auto options = r.removeFromBottom (36);
    gateOn.setBounds (options.removeFromLeft (80));
    cabOn.setBounds (options.removeFromLeft (70));
    normalize.setBounds (options.removeFromLeft (160));
    calibrate.setBounds (options.removeFromLeft (160));
    inputChannel.setBounds (options.removeFromRight (120).reduced (0, 4));
    inputChannelLabel.setBounds (options.removeFromRight (64));
    options.removeFromRight (12);
    interfaceLabel.setBounds (options.removeFromLeft (136));
    interfaceDbu.setBounds (options.reduced (0, 4));

    r.removeFromBottom (8);
    ampPanel = r;

    auto knobs = r.reduced (30, 26);
    knobs.removeFromBottom (20);
    Knob* all[] = { &gain, &gate, &bass, &middle, &treble, &presence, &master };
    const int w = knobs.getWidth() / 7;
    for (auto* k : all)
    {
        auto cell = knobs.removeFromLeft (w).reduced (6, 0);
        k->label.setBounds (cell.removeFromTop (22));
        k->slider.setBounds (cell.withSizeKeepingCentre (juce::jmin (cell.getWidth(), 120), juce::jmin (cell.getHeight(), 140)));
    }
}
