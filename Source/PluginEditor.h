#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

namespace OracleColours
{
    const juce::Colour bg     { 0xff0c0a08 };
    const juce::Colour panel  { 0xff201c17 };
    const juce::Colour line   { 0xff393228 };
    const juce::Colour text   { 0xffefe6d3 };
    const juce::Colour dim    { 0xffb4aa9b };
    const juce::Colour gold   { 0xffd9b56c };
}

class OracleLookAndFeel : public juce::LookAndFeel_V4
{
public:
    OracleLookAndFeel();
    juce::Typeface::Ptr buttonFace;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText(juce::Graphics&,juce::TextButton&,bool,bool) override;
    void drawComboBox(juce::Graphics&,int,int,bool,int,int,int,int,juce::ComboBox&) override;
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

   #if defined(ORACLE_TEST)
    void tickForTest() {timerCallback();}
   #endif
    // used by the list rows
    void selectBeat (int row);
    bool isSaved(const juce::String& id) const {return favourites.contains(id);}
    void toggleSaved(int row);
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
    struct Roll;
    std::unique_ptr<Roll> roll;
    juce::TextButton midiTab{"MIDI"}, kitTab{"Kit"}, syncButton{"Sync DAW"}, originalButton{"Original"};
    juce::TextButton backPage{"<"}, forwardPage{">"};
    juce::Label clockStatus, pageStatus;
    bool showKit=false;
    void changeDeck(bool);
    void updateDeck();
    float flow=0.f;
    int motionFrame=0;
    int deckHeight() const { return juce::jlimit(181,237,getHeight()-623); }
    struct Orbit;
    struct Pad;
    std::unique_ptr<Orbit> orbit;
    juce::OwnedArray<Pad> triggers;
    juce::Image art, brand;
    juce::Typeface::Ptr wordFace, titleFace;
    juce::StringArray favourites;
    juce::TextButton saved {"Saved"}, clear {"Clear"};
    juce::TextButton gmTab {"GM rack"}, partsTab {"Sections"}, stemsTab {"Stems"};
    int group=0;
    juce::File fullRack;
    std::vector<BeatFile> available;
    void chooseGroup(int);
    juce::File artPath;
    juce::Rectangle<int> stage, left, right;
    int previousKit=-1;
    juce::TooltipWindow tips {this,650};
    juce::TextButton bankButton{"Load WAV kits"}, reset{"Reset pads"};
    juce::TextButton previous{"<"}, next{">"};
    bool wasPlaying=false;
    void fillStyleBox();
    void save();
    bool matchesSpeed (int bpm, double& distance) const;

    OracleProcessor& proc;
    OracleLookAndFeel lnf;

    juce::TextButton folderButton { "Pack folder" };
    juce::Label speedLabel { {}, "FILTER" }, feelLabel { {}, "MOOD" }, styleLabel { {}, "STYLE" };
    juce::Slider bpm;
    juce::TextButton anySpeed { "All BPM" }, songTempo { "Use my song's tempo" }, halfDouble { "Half / double" };
    juce::OwnedArray<juce::TextButton> feelings;
    juce::ComboBox styleBox;
    juce::TextEditor search;
    juce::TextButton ask { "Shuffle" };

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
