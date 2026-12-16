#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

namespace OracleColours
{
    const juce::Colour bg     { 0xff0a0a0b };
    const juce::Colour panel  { 0xff141416 };
    const juce::Colour line   { 0xff232327 };
    const juce::Colour text   { 0xfff4f4f5 };
    const juce::Colour dim    { 0xff8a8a93 };
    const juce::Colour gold   { 0xffffb020 };
}

class OracleLookAndFeel : public juce::LookAndFeel_V4
{
public:
    OracleLookAndFeel();
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override;
};

class OracleEditor : public juce::AudioProcessorEditor,
                     public juce::DragAndDropContainer,
                     private juce::Timer
{
public:
    explicit OracleEditor (OracleProcessor&);
    ~OracleEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // used by the list rows
    void selectBeat (int row);
    void togglePreview (int row);
    void dragOut (const juce::File& f, juce::Component* from);
    const std::vector<Beat>& results() const { return shown; }
    int selectedBeat() const { return selected; }
    struct FileRowData { bool header = false; juce::String title; BeatFile file; };
    const std::vector<FileRowData>& fileRows() const { return files; }

private:
    void timerCallback() override;
    void refilter (bool keepSelection = true);
    void showFiles();
    void chooseFolder();
    void pickBank();
    void startMidi();
    juce::File gmFile() const;
    juce::ComboBox kitBox, input;
    juce::Slider volume;
    juce::TextButton bankButton{"Load WAV kits"}, playMidi{"Play MIDI"}, stop{"Stop all"};
    juce::OwnedArray<juce::TextButton> triggers;
    bool wasPlaying=false;
    void fillStyleBox();
    void save();
    bool matchesSpeed (int bpm, double& distance) const;

    OracleProcessor& proc;
    OracleLookAndFeel lnf;

    juce::TextButton folderButton { "Pack folder" };
    juce::Label speedLabel { {}, "SPEED" }, feelLabel { {}, "FEELING" }, styleLabel { {}, "STYLE" };
    juce::Slider bpm;
    juce::TextButton anySpeed { "Any speed" }, songTempo { "Use my song's tempo" }, halfDouble { "Half and double time too" };
    juce::OwnedArray<juce::TextButton> feelings;
    juce::ComboBox styleBox;
    juce::TextEditor search;
    juce::TextButton ask { "Ask ORACLE" };

    struct BeatsModel;  std::unique_ptr<BeatsModel> beatsModel;
    struct FilesModel;  std::unique_ptr<FilesModel> filesModel;
    juce::ListBox beatsList, filesList;

    juce::Label beatTitle, beatInfo, countLabel, hint;
    juce::TextButton listen { "Listen" };
    juce::TextButton findButton { "Show ORACLE where the pack is" };

    std::vector<Beat> all, shown;
    std::vector<FileRowData> files;
    int selected = -1;
    juce::String styleChoice;    // "", "family:<name>" or "<style>"
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Random rng;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OracleEditor)
};
