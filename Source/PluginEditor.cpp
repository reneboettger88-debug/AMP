#include "PluginEditor.h"

#if JucePlugin_Build_Standalone
 #include <juce_audio_utils/juce_audio_utils.h>
 #include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#endif

namespace
{
using namespace ga;
const juce::Colour text = rm::text, quiet = rm::quiet;

juce::String u8 (const char* utf8) { return juce::String::fromUTF8 (utf8); }

bool isAmpFile (const juce::String& f) { return f.endsWithIgnoreCase (".nam"); }
bool isCabFile (const juce::String& f) { return f.endsWithIgnoreCase (".wav"); }

juce::File photoFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("GitarrenAmp").getChildFile ("Bilder");
}
} // namespace

AmpEditor::AmpEditor (AmpProcessor& p)
    : AudioProcessorEditor (p), processor (p),
      inMeter (p.getEngine().inputMeter, "IN"), outMeter (p.getEngine().outputMeter, "OUT")
{
    setLookAndFeel (&lnf);
    logo = rm::logoImage();
    addAndMakeVisible (stage);

    auto& params = p.getParameters();

    for (auto* b : { &loadAmpButton, &loadCabButton, &audioButton, &photoButton })
        addAndMakeVisible (b);
    photoButton.onClick = [this] { openPhotoFolder(); };
    photoButton.setTooltip (u8 ("Eigene Fotos der Amps/Boxen hier ablegen (siehe LIESMICH.txt)"));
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

    presetLabel.setText ("Preset", juce::dontSendNotification);
    presetLabel.setFont (rm::fraktur (26.0f));
    presetLabel.setColour (juce::Label::textColourId, rm::gold);
    presetLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (presetLabel);

    ampHeading.setText (u8 ("Verst\xc3\xa4rker"), juce::dontSendNotification);
    cabHeading.setText ("Box", juce::dontSendNotification);
    for (auto* l : { &ampHeading, &cabHeading })
    {
        l->setFont (rm::fraktur (26.0f));
        l->setColour (juce::Label::textColourId, rm::red);
        addAndMakeVisible (l);
    }
    presetBox.addSectionHeading ("Echte Amps (NAM-Captures)");
    for (int i = 0; i < processor.getNumFactoryPresets(); ++i)
    {
        if (i == AmpProcessor::getFirstDspPresetIndex())
            presetBox.addSectionHeading ("Synthetisch (DSP)");
        presetBox.addItem (processor.getFactoryPresetName (i), i + 1);
    }
    presetBox.setTextWhenNothingSelected (u8 ("Werks-Preset w\xc3\xa4hlen ..."));
    presetBox.onChange = [this]
    {
        if (const int id = presetBox.getSelectedId(); id > 0)
            processor.applyFactoryPreset (id - 1);
    };
    addAndMakeVisible (presetBox);

    for (auto* l : { &ampInfo, &cabInfo, &statusLabel, &cpuLabel })
    {
        l->setFont (juce::FontOptions (13.0f));
        l->setJustificationType (juce::Justification::topLeft);
        l->setColour (juce::Label::textColourId, quiet);
        addAndMakeVisible (l);
    }
    statusLabel.setColour (juce::Label::textColourId, rm::redHot);
    cpuLabel.setJustificationType (juce::Justification::centredRight);

    addKnob (gain, "input", "Gain");
    addKnob (gate, "gate", "Gate");
    addKnob (bass, "bass", "Bass");
    addKnob (middle, "middle", "Middle");
    addKnob (treble, "treble", "Treble");
    addKnob (presence, "presence", "Presence");
    addKnob (master, "master", "Master");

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

    if (auto env = juce::SystemStats::getEnvironmentVariable ("GA_PREVIEW_PRESET", {}); env.isNotEmpty()) // nur zum Testen
        processor.applyFactoryPreset (env.getIntValue());
    processor.onStatusChanged = [this] { refreshStatus(); };
    refreshStatus();

    setResizable (true, true);
    setResizeLimits (980, 680, 1800, 1100);
    setSize (1120, 760);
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
    k.label.setFont (rm::fraktur (24.0f));
    k.label.setColour (juce::Label::textColourId, rm::gold);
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
    updateStage();
    repaint();
}

juce::File AmpEditor::findPhoto (const juce::String& key, bool isCab) const
{
    const auto tryExt = [] (const juce::File& base) -> juce::File
    {
        for (auto* ext : { ".png", ".jpg", ".jpeg" })
            if (auto f = base.withFileExtension (ext); f.existsAsFile())
                return f;
        return {};
    };

    // eigenes Capture / eigene IR: Foto mit gleichem Namen neben der Datei
    if (key == "user")
    {
        const auto file = isCab ? processor.getCabFile() : processor.getAmpFile();
        if (file != juce::File())
            if (auto f = tryExt (file); f != juce::File())
                return f;
    }
    return tryExt (photoFolder().getChildFile (art::photoBaseName (key, isCab)));
}

void AmpEditor::updateStage()
{
    const auto ampKey = processor.getAmpKey();
    const auto cabKey = processor.getCabKey();
    stage.setSelection (ampKey, processor.getAmpName(), cabKey, processor.getCabName(), processor.isCabEnabled(),
                        findPhoto (ampKey, false), findPhoto (cabKey, true));
}

void AmpEditor::openPhotoFolder()
{
    auto dir = photoFolder();
    dir.createDirectory();

    auto readme = dir.getChildFile ("LIESMICH.txt");
    juce::String t;
    t << u8 ("Eigene Fotos f\xc3\xbcr die Amp-Ansicht\r\n")
      << "======================================\r\n\r\n"
      << u8 ("Lege hier .png- oder .jpg-Bilder ab. Der Dateiname bestimmt, wann das Bild erscheint.\r\n")
      << u8 ("Ohne Foto zeigt die App ihre eigene Zeichnung. Nach dem Ablegen einfach Amp oder Preset neu w\xc3\xa4hlen.\r\n")
      << u8 ("F\xc3\xbcr eigene .nam-Captures: Bild mit gleichem Namen neben die .nam-Datei legen (z. B. MeinAmp.png).\r\n\r\n")
      << "Amps:\r\n";
    for (const auto& line : processor.getPhotoNameList (false))
        t << "  " << line << "\r\n";
    t << "\r\nBoxen:\r\n";
    for (const auto& line : processor.getPhotoNameList (true))
        t << "  " << line << "\r\n";
    readme.replaceWithText (t);

    dir.startAsProcess();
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
    updateStage(); // z. B. "Box an/aus" aendert die Ansicht
}

void AmpEditor::paint (juce::Graphics& g)
{
    g.fillAll (rm::black);

    // Kopfzeile: Logo und Titel
    {
        auto h = headerArea.toFloat();
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1c0d0a), h.getCentreX(), h.getY(), rm::black, h.getCentreX(),
                                                 h.getBottom(), false));
        g.fillRect (h);
        g.setColour (rm::redDark);
        g.fillRect (h.removeFromBottom (2.0f));
        g.setColour (rm::goldDark.withAlpha (0.6f));
        g.fillRect (headerArea.toFloat().removeFromBottom (3.0f).removeFromTop (1.0f));

        auto logoArea = headerArea.toFloat().reduced (10.0f, 4.0f).removeFromLeft ((float) headerArea.getHeight() * 1.3f);
        if (logo.isValid())
            g.drawImage (logo, logoArea, juce::RectanglePlacement::centred);

        auto titleArea = headerArea.toFloat().withTrimmedLeft (logoArea.getRight() + 6.0f).withWidth (300.0f);
        auto t1 = titleArea.removeFromTop (titleArea.getHeight() * 0.62f);
        g.setFont (rm::fraktur (44.0f));
        g.setColour (juce::Colours::black);
        g.drawText ("Gitarren-Amp", t1.translated (2.0f, 2.0f), juce::Justification::bottomLeft);
        g.setColour (rm::red);
        g.drawText ("Gitarren-Amp", t1, juce::Justification::bottomLeft);
        g.setFont (rm::fraktur (20.0f));
        g.setColour (rm::gold);
        g.drawText ("Rene Distorsion Modular", titleArea.withTrimmedLeft (3.0f), juce::Justification::topLeft);
    }

    rm::drawOrnateFrame (g, sidePanel.toFloat(), 12.0f);
    rm::drawOrnateFrame (g, knobPanel.toFloat(), 16.0f);

    // Fusszeile
    g.setColour (juce::Colour (0xff120807));
    g.fillRect (footerArea);
    g.setColour (rm::redDark);
    g.fillRect (footerArea.withHeight (2));
}

void AmpEditor::resized()
{
    auto r = getLocalBounds();

    headerArea = r.removeFromTop (112);
    {
        auto h = headerArea.reduced (14, 12);
        h.removeFromLeft ((int) (headerArea.getHeight() * 1.3f) + 320);
        auto row1 = h.removeFromTop (h.getHeight() / 2).reduced (0, 4);
        auto row2 = h.reduced (0, 4);
        audioButton.setBounds (row1.removeFromRight (160));
        row1.removeFromRight (8);
        photoButton.setBounds (row1.removeFromRight (120));
        row1.removeFromRight (8);
        loadCabButton.setBounds (row1.removeFromRight (110));
        row1.removeFromRight (8);
        loadAmpButton.setBounds (row1.removeFromRight (110));
        presetBox.setBounds (row2.removeFromRight (juce::jmin (420, row2.getWidth() - 90)));
        presetLabel.setBounds (row2.removeFromRight (90));
    }

    footerArea = r.removeFromBottom (52);
    {
        auto f = footerArea.reduced (14, 10);
        cpuLabel.setBounds (f.removeFromRight (300));
        cpuLabel.setJustificationType (juce::Justification::centredRight);
        const int meterW = f.getWidth() / 2;
        inMeter.setBounds (f.removeFromLeft (meterW).reduced (4, 0));
        outMeter.setBounds (f.reduced (4, 0));
    }

    r.reduce (14, 8);
    auto options = r.removeFromBottom (34);
    gateOn.setBounds (options.removeFromLeft (80));
    cabOn.setBounds (options.removeFromLeft (70));
    normalize.setBounds (options.removeFromLeft (170));
    calibrate.setBounds (options.removeFromLeft (170));
    inputChannel.setBounds (options.removeFromRight (120).reduced (0, 4));
    inputChannelLabel.setBounds (options.removeFromRight (64));
    options.removeFromRight (12);
    interfaceLabel.setBounds (options.removeFromLeft (136));
    interfaceDbu.setBounds (options.reduced (0, 4));

    r.removeFromBottom (6);
    knobPanel = r.removeFromBottom (190);
    {
        auto knobs = knobPanel.reduced (30, 18);
        Knob* all[] = { &gain, &gate, &bass, &middle, &treble, &presence, &master };
        const int w = knobs.getWidth() / 7;
        for (auto* k : all)
        {
            auto cell = knobs.removeFromLeft (w).reduced (6, 0);
            k->label.setBounds (cell.removeFromTop (30));
            k->slider.setBounds (cell.withSizeKeepingCentre (juce::jmin (cell.getWidth(), 120), cell.getHeight()));
        }
    }

    r.removeFromBottom (8);
    sidePanel = r.removeFromRight (juce::jlimit (300, 380, r.getWidth() / 3));
    r.removeFromRight (10);
    stage.setBounds (r);
    {
        auto sp = sidePanel.reduced (20, 16);
        statusLabel.setBounds (sp.removeFromBottom (36));
        ampHeading.setBounds (sp.removeFromTop (30));
        ampSelect.setBounds (sp.removeFromTop (28));
        sp.removeFromTop (4);
        const int infoH = juce::jmax (30, (sp.getHeight() - 30 - 28 - 8) / 2);
        ampInfo.setBounds (sp.removeFromTop (infoH));
        cabHeading.setBounds (sp.removeFromTop (30));
        cabSelect.setBounds (sp.removeFromTop (28));
        sp.removeFromTop (4);
        cabInfo.setBounds (sp);
    }
}
