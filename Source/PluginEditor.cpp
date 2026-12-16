#include "PluginEditor.h"
#include <cmath>

using namespace juce;
using namespace OracleColours;

// ───────────────────────────── look ─────────────────────────────
OracleLookAndFeel::OracleLookAndFeel()
{
    setColourScheme ({ bg, panel, panel, line, text, gold, Colours::black, panel, text });
    setColour (TextButton::buttonColourId, panel);
    setColour (TextButton::buttonOnColourId, gold);
    setColour (TextButton::textColourOffId, text);
    setColour (TextButton::textColourOnId, Colours::black);
    setColour (ComboBox::backgroundColourId, panel);
    setColour (ComboBox::outlineColourId, line);
    setColour (ComboBox::textColourId, text);
    setColour (ComboBox::arrowColourId, dim);
    setColour (PopupMenu::backgroundColourId, panel);
    setColour (PopupMenu::highlightedBackgroundColourId, gold);
    setColour (PopupMenu::highlightedTextColourId, Colours::black);
    setColour (PopupMenu::headerTextColourId, dim);
    setColour (TextEditor::backgroundColourId, panel);
    setColour (TextEditor::outlineColourId, line);
    setColour (TextEditor::focusedOutlineColourId, gold);
    setColour (TextEditor::textColourId, text);
    setColour (CaretComponent::caretColourId, gold);
    setColour (Slider::thumbColourId, gold);
    setColour (Slider::trackColourId, gold.withAlpha (0.55f));
    setColour (Slider::backgroundColourId, line);
    setColour (Slider::textBoxTextColourId, text);
    setColour (Slider::textBoxBackgroundColourId, panel);
    setColour (Slider::textBoxOutlineColourId, line);
    setColour (ListBox::backgroundColourId, Colours::transparentBlack);
    setColour (ScrollBar::thumbColourId, line.brighter (0.3f));
    setColour (Label::textColourId, text);
}

void OracleLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    auto on = b.getToggleState();
    auto c = on ? gold : panel;
    if (! b.isEnabled()) c = c.withAlpha (0.4f);
    else if (down) c = c.brighter (0.15f);
    else if (over) c = c.brighter (0.08f);
    g.setColour (c);
    g.fillRoundedRectangle (r, 6.0f);
    if (! on)
    {
        g.setColour (over ? dim : line);
        g.drawRoundedRectangle (r, 6.0f, 1.0f);
    }
}

Font OracleLookAndFeel::getTextButtonFont (TextButton&, int h)
{
    return FontOptions (jmin (14.0f, h * 0.5f), Font::bold);
}

// ───────────────────────────── rows ─────────────────────────────
namespace
{
    String feelingsText (int mask)
    {
        StringArray s;
        for (auto f : Feeling::all) if (mask & f) s.add (Feeling::name (f));
        return s.joinIntoString (" · ");
    }

    void drawPlay (Graphics& g, Rectangle<float> r, bool playing, Colour c)
    {
        g.setColour (c);
        if (playing) { g.fillRect (r.withSizeKeepingCentre (9, 9)); return; }
        Path p;
        auto cx = r.getCentreX(), cy = r.getCentreY();
        p.addTriangle (cx - 4, cy - 6, cx - 4, cy + 6, cx + 6, cy);
        g.fillPath (p);
    }
}

struct BeatRow : Component
{
    BeatRow (OracleEditor& e) : ed (e) {}
    OracleEditor& ed;
    int row = -1;
    bool selected = false;

    void paint (Graphics& g) override
    {
        if (row < 0 || row >= (int) ed.results().size()) return;
        auto& b = ed.results()[(size_t) row];
        auto r = getLocalBounds().toFloat().reduced (4, 2);
        if (selected) { g.setColour (gold.withAlpha (0.14f)); g.fillRoundedRectangle (r, 6); }
        else if (isMouseOver()) { g.setColour (panel.brighter (0.05f)); g.fillRoundedRectangle (r, 6); }

        auto* p = ed.getAudioProcessor();
        bool playing = false;
        if (auto* op = dynamic_cast<OracleProcessor*> (p))
            playing = op->isPreviewing() && op->currentPreview() == b.mp3;
        auto ib = getLocalBounds().removeFromLeft (40).toFloat();
        if (b.mp3.existsAsFile()) drawPlay (g, ib, playing, playing ? gold : (selected ? text : dim));

        auto area = getLocalBounds().withTrimmedLeft (40).reduced (0, 6);
        auto right = area.removeFromRight (90);
        g.setColour (text);
        g.setFont (FontOptions (16.0f, Font::bold));
        g.drawText (String (b.bpm) + " BPM", right.withTrimmedRight (12), Justification::centredRight);

        auto top = area.removeFromTop (area.getHeight() / 2);
        g.setFont (FontOptions (15.0f, Font::bold));
        g.drawText (b.style + "  " + String ("Beat ") + String (b.number).paddedLeft ('0', 2), top, Justification::bottomLeft);
        g.setColour (dim);
        g.setFont (FontOptions (12.5f));
        g.drawText (feelingsText (b.feelings), area, Justification::topLeft);
    }

    void mouseEnter (const MouseEvent&) override { repaint(); }
    void mouseExit (const MouseEvent&) override { repaint(); }

    void mouseDown (const MouseEvent& e) override
    {
        dragging = false;
        if (e.x < 40) ed.togglePreview (row);
        else ed.selectBeat (row);
    }

    void mouseDoubleClick (const MouseEvent& e) override
    {
        if (e.x >= 40) ed.togglePreview (row);
    }

    void mouseDrag (const MouseEvent& e) override
    {
        if (dragging || e.getDistanceFromDragStart() < 6 || row < 0) return;
        dragging = true;
        // a whole beat dragged out = its full song
        for (auto& f : BeatLibrary::filesOf (ed.results()[(size_t) row]))
            if (f.group == BeatFile::WholeSong) { ed.dragOut (f.file, this); return; }
    }
    bool dragging = false;
};

struct FileRow : Component
{
    FileRow (OracleEditor& e) : ed (e) { setMouseCursor (MouseCursor::DraggingHandCursor); }
    OracleEditor& ed;
    int row = -1;

    void paint (Graphics& g) override
    {
        if (row < 0 || row >= (int) ed.fileRows().size()) return;
        auto& d = ed.fileRows()[(size_t) row];
        auto r = getLocalBounds();
        if (d.header)
        {
            g.setColour (gold);
            g.setFont (FontOptions (11.5f, Font::bold));
            g.drawText (d.title, r.reduced (12, 0).withTrimmedTop (8), Justification::centredLeft);
            return;
        }
        auto box = r.toFloat().reduced (6, 2);
        g.setColour (isMouseOver() ? panel.brighter (0.09f) : panel);
        g.fillRoundedRectangle (box, 6);

        // grip dots: this line can be dragged
        g.setColour (isMouseOver() ? gold : dim.withAlpha (0.6f));
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 2; ++j)
                g.fillEllipse (box.getX() + 12 + j * 5, box.getCentreY() - 6 + i * 5, 2.4f, 2.4f);

        auto a = r.reduced (6, 0).withTrimmedLeft (32);
        g.setColour (dim);
        g.setFont (FontOptions (12.5f));
        g.drawText (d.file.detail, a.removeFromRight (130).withTrimmedRight (12), Justification::centredRight);
        g.setColour (text);
        g.setFont (FontOptions (14.5f, Font::bold));
        g.drawText (d.file.label, a, Justification::centredLeft);
    }

    void mouseEnter (const MouseEvent&) override { repaint(); }
    void mouseExit (const MouseEvent&) override { repaint(); }
    void mouseDown (const MouseEvent&) override { dragging = false; }
    void mouseDrag (const MouseEvent& e) override
    {
        if (dragging || e.getDistanceFromDragStart() < 5) return;
        if (row < 0 || row >= (int) ed.fileRows().size() || ed.fileRows()[(size_t) row].header) return;
        dragging = true;
        ed.dragOut (ed.fileRows()[(size_t) row].file.file, this);
    }
    bool dragging = false;
};

struct OracleEditor::BeatsModel : ListBoxModel
{
    BeatsModel (OracleEditor& e) : ed (e) {}
    OracleEditor& ed;
    int getNumRows() override { return (int) ed.results().size(); }
    void paintListBoxItem (int, Graphics&, int, int, bool) override {}
    Component* refreshComponentForRowWithSelection (int row, bool, Component* existing)
    {
        auto* r = dynamic_cast<BeatRow*> (existing);
        if (r == nullptr) { delete existing; r = new BeatRow (ed); }
        r->row = row;
        r->selected = row == ed.selectedBeat();
        r->repaint();
        return r;
    }
    Component* refreshComponentForRow (int row, bool sel, Component* existing) override
    {
        return refreshComponentForRowWithSelection (row, sel, existing);
    }
};

struct OracleEditor::FilesModel : ListBoxModel
{
    FilesModel (OracleEditor& e) : ed (e) {}
    OracleEditor& ed;
    int getNumRows() override { return (int) ed.fileRows().size(); }
    void paintListBoxItem (int, Graphics&, int, int, bool) override {}
    Component* refreshComponentForRow (int row, bool, Component* existing) override
    {
        auto* r = dynamic_cast<FileRow*> (existing);
        if (r == nullptr) { delete existing; r = new FileRow (ed); }
        r->row = row;
        r->repaint();
        return r;
    }
};

// ───────────────────────────── editor ─────────────────────────────
OracleEditor::OracleEditor (OracleProcessor& p)
    : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&lnf);
    beatsModel = std::make_unique<BeatsModel> (*this);
    filesModel = std::make_unique<FilesModel> (*this);

    auto& ui = proc.ui;
    styleChoice = ui.getProperty ("style", "").toString();

    for (auto* l : { &speedLabel, &feelLabel, &styleLabel })
    {
        l->setFont (FontOptions (11.5f, Font::bold));
        l->setColour (Label::textColourId, dim);
        addAndMakeVisible (l);
    }

    bpm.setSliderStyle (Slider::LinearHorizontal);
    bpm.setRange (60, 200, 1);
    bpm.setTextBoxStyle (Slider::TextBoxLeft, false, 64, 30);
    bpm.setTextValueSuffix (" BPM");
    bpm.setValue ((double) ui.getProperty ("bpm", 140), dontSendNotification);
    bpm.onValueChange = [this] { anySpeed.setToggleState (false, dontSendNotification); refilter(); };
    addAndMakeVisible (bpm);

    anySpeed.setClickingTogglesState (true);
    anySpeed.setToggleState ((bool) ui.getProperty ("anySpeed", true), dontSendNotification);
    anySpeed.onClick = [this] { refilter(); };
    addAndMakeVisible (anySpeed);

    songTempo.onClick = [this]
    {
        auto t = proc.getHostBpm();
        if (t > 0) { bpm.setValue (std::round (t), dontSendNotification); anySpeed.setToggleState (false, dontSendNotification); refilter(); }
    };
    addAndMakeVisible (songTempo);

    halfDouble.setClickingTogglesState (true);
    halfDouble.setToggleState ((bool) ui.getProperty ("halfDouble", true), dontSendNotification);
    halfDouble.onClick = [this] { refilter(); };
    addAndMakeVisible (halfDouble);

    int mask = ui.getProperty ("feelings", 0);
    for (auto f : Feeling::all)
    {
        auto* b = feelings.add (new TextButton (Feeling::name (f)));
        b->setClickingTogglesState (true);
        b->setToggleState ((mask & f) != 0, dontSendNotification);
        b->getProperties().set ("feeling", f);
        b->onClick = [this] { refilter(); };
        addAndMakeVisible (b);
    }

    styleBox.onChange = [this]
    {
        auto id = styleBox.getSelectedId();
        styleChoice = id <= 1 ? String() : styleBox.getItemText (styleBox.indexOfItemId (id));
        if (id >= 100 && id < 1000) styleChoice = "family:" + styleChoice.fromFirstOccurrenceOf ("All ", false, false);
        refilter();
    };
    addAndMakeVisible (styleBox);

    search.setTextToShowWhenEmpty ("Search a style or a beat number", dim);
    search.setText (ui.getProperty ("search", "").toString(), false);
    search.onTextChange = [this] { refilter(); };
    search.setFont (FontOptions (15.0f));
    search.setJustification (Justification::centredLeft);
    search.setIndents (12, 0);
    addAndMakeVisible (search);

    ask.onClick = [this]
    {
        if (shown.empty()) return;
        auto pick = rng.nextInt ((int) jmin<size_t> (shown.size(), 12));   // one of the closest fits
        selectBeat (pick);
        beatsList.scrollToEnsureRowIsOnscreen (pick);
        togglePreview (pick);
    };
    ask.setToggleState (true, dontSendNotification);   // drawn gold
    addAndMakeVisible (ask);

    folderButton.onClick = [this] { chooseFolder(); };
    addAndMakeVisible (folderButton);
    findButton.onClick = [this] { chooseFolder(); };
    findButton.setToggleState (true, dontSendNotification);
    addChildComponent (findButton);

    beatsList.setModel (beatsModel.get());
    beatsList.setRowHeight (54);
    beatsList.setOutlineThickness (0);
    addAndMakeVisible (beatsList);

    filesList.setModel (filesModel.get());
    filesList.setRowHeight (38);
    addAndMakeVisible (filesList);

    beatTitle.setFont (FontOptions (24.0f, Font::bold));
    beatInfo.setFont (FontOptions (13.5f));
    beatInfo.setColour (Label::textColourId, dim);
    countLabel.setFont (FontOptions (13.0f, Font::bold));
    countLabel.setColour (Label::textColourId, dim);
    hint.setFont (FontOptions (13.0f));
    hint.setColour (Label::textColourId, dim);
    hint.setText ("Listen plays the MP3. Play MIDI uses the WAV kit. Drag a GM file onto a drum track.", dontSendNotification);
    for (auto* l : { &beatTitle, &beatInfo, &countLabel, &hint }) addAndMakeVisible (l);

    listen.onClick = [this] { togglePreview (selected); };
    addAndMakeVisible (listen);

    int kitId=1;
    for (auto name : OracleSampler::styles) kitBox.addItem(name,kitId++);
    kitBox.setSelectedId(proc.sampler.kit.load()+1,dontSendNotification);
    kitBox.onChange=[this]{ proc.sampler.kit=kitBox.getSelectedId()-1; };
    addAndMakeVisible(kitBox);
    input.addItem("Drums only",1);
    input.addItem("808 only",2);
    input.addItem("Drums 10 + Bass 1",3);
    input.setSelectedId(proc.sampler.mode.load()+1,dontSendNotification);
    input.onChange=[this]{ proc.sampler.mode=input.getSelectedId()-1; };
    addAndMakeVisible(input);
    volume.setRange(0,100,1);
    volume.setSliderStyle(Slider::LinearHorizontal);
    volume.setTextBoxStyle(Slider::TextBoxRight,false,48,25);
    volume.setValue(proc.sampler.level.load()*100,dontSendNotification);
    volume.setTextValueSuffix("%");
    volume.setName("Sampler volume");
    volume.onValueChange=[this]{ proc.sampler.level=(float)volume.getValue()*.01f; };
    addAndMakeVisible(volume);
    bankButton.onClick=[this]{pickBank();};
    playMidi.onClick=[this]{startMidi();};
    stop.onClick=[this]{proc.stopPreview();proc.sampler.stop();};
    for(auto* b:{&bankButton,&playMidi,&stop}) addAndMakeVisible(b);
    for(int i=0;i<13;++i)
    {
        auto* button=triggers.add(new TextButton(OracleSampler::names[i]));
        button->setTriggeredOnMouseDown(true);
        button->onClick=[this,i]{ proc.sampler.pads.fetch_or(1u<<i); };
        addAndMakeVisible(button);
    }

    proc.library->addListener (this, [this] { all = proc.library->getBeats(); fillStyleBox(); refilter (true); });
    all = proc.library->getBeats();
    fillStyleBox();
    refilter (true);

    setResizable (true, true);
    setResizeLimits (960, 676, 1800, 1300);
    setSize (jmax(960,(int) ui.getProperty ("w", 1080)), jmax(676,(int) ui.getProperty ("h", 760)));
    timerCallback();
    startTimerHz (20);
}

OracleEditor::~OracleEditor()
{
    save();
    proc.library->removeListener (this);
    beatsList.setModel (nullptr);
    filesList.setModel (nullptr);
    setLookAndFeel (nullptr);
}

void OracleEditor::save()
{
    auto& ui = proc.ui;
    ui.setProperty ("bpm", bpm.getValue(), nullptr);
    ui.setProperty ("anySpeed", anySpeed.getToggleState(), nullptr);
    ui.setProperty ("halfDouble", halfDouble.getToggleState(), nullptr);
    int mask = 0;
    for (auto* b : feelings) if (b->getToggleState()) mask |= (int) b->getProperties()["feeling"];
    ui.setProperty ("feelings", mask, nullptr);
    ui.setProperty ("style", styleChoice, nullptr);
    ui.setProperty ("search", search.getText(), nullptr);
    ui.setProperty ("beat", selected >= 0 && selected < (int) shown.size() ? shown[(size_t) selected].base : String(), nullptr);
    if (getWidth() > 0) ui.setProperty ("w", getWidth(), nullptr);
    if (getHeight() > 0) ui.setProperty ("h", getHeight(), nullptr);
}

void OracleEditor::fillStyleBox()
{
    styleBox.clear (dontSendNotification);
    styleBox.addItem ("All styles", 1);
    StringArray families, styles;
    for (auto& b : all) { families.addIfNotAlreadyThere (b.family); styles.addIfNotAlreadyThere (b.style); }
    int fid = 100, sid = 1000;
    int pick = 1;
    for (auto& fam : families)
    {
        styleBox.addSectionHeading (fam.toUpperCase());
        if (styleChoice == "family:" + fam) pick = fid;
        styleBox.addItem ("All " + fam, fid++);
        for (auto& s : styles)
        {
            bool inFam = false;
            for (auto& b : all) if (b.style == s) { inFam = b.family == fam; break; }
            if (! inFam) continue;
            if (styleChoice == s) pick = sid;
            styleBox.addItem (s, sid++);
        }
    }
    styleBox.setSelectedId (pick, dontSendNotification);
}

bool OracleEditor::matchesSpeed (int b, double& distance) const
{
    distance = 0;
    if (anySpeed.getToggleState()) return true;
    double t = bpm.getValue();
    double d = std::abs (b - t) / t;
    if (halfDouble.getToggleState())
        d = jmin (d, std::abs (b - 2 * t) / (2 * t), std::abs (b - t / 2) / (t / 2));
    distance = d;
    return d <= 0.035;     // about 5 BPM at 140
}

void OracleEditor::refilter (bool keepSelection)
{
    String keep = keepSelection && selected >= 0 && selected < (int) shown.size() ? shown[(size_t) selected].base
                                                                                    : proc.ui.getProperty ("beat", "").toString();
    if (! keepSelection) keep = {};

    int mask = 0;
    for (auto* b : feelings) if (b->getToggleState()) mask |= (int) b->getProperties()["feeling"];
    auto q = search.getText().trim();

    struct Hit { const Beat* b; double d; int f; };
    std::vector<Hit> hits;
    for (auto& b : all)
    {
        if (mask != 0 && (b.feelings & mask) == 0) continue;
        if (styleChoice.startsWith ("family:") && b.family != styleChoice.substring (7)) continue;
        if (styleChoice.isNotEmpty() && ! styleChoice.startsWith ("family:") && b.style != styleChoice) continue;
        if (q.isNotEmpty())
        {
            auto hay = b.style + " beat " + String (b.number) + " " + String (b.number).paddedLeft ('0', 2) + " " + b.family + " " + feelingsText (b.feelings);
            bool ok = true;
            for (auto& w : StringArray::fromTokens (q, " ", {}))
                if (! hay.containsIgnoreCase (w)) { ok = false; break; }
            if (! ok) continue;
        }
        double d;
        if (! matchesSpeed (b.bpm, d)) continue;
        int f = 0;
        for (auto x : Feeling::all) if ((mask & x) && (b.feelings & x)) ++f;
        hits.push_back ({ &b, d, f });
    }
    std::stable_sort (hits.begin(), hits.end(), [] (const Hit& a, const Hit& b)
    {
        if (a.f != b.f) return a.f > b.f;            // the beats that share more of your feelings first
        if (std::abs (a.d - b.d) > 1e-9) return a.d < b.d;   // then the closest speed
        return false;
    });

    shown.clear();
    for (auto& h : hits) shown.push_back (*h.b);

    selected = -1;
    for (size_t i = 0; i < shown.size(); ++i)
        if (shown[i].base == keep) selected = (int) i;
    if (selected < 0 && ! shown.empty()) selected = 0;

    auto n = (int) shown.size();
    countLabel.setText (all.empty() ? String() : (n == 0 ? String ("No beat fits. Try another speed or feeling.")
                                                          : String (n) + (n == 1 ? " beat fits" : " beats fit")), dontSendNotification);
    beatsList.updateContent();
    beatsList.repaint();
    showFiles();
    save();
}

void OracleEditor::selectBeat (int row)
{
    if (row < 0 || row >= (int) shown.size()) return;
    selected = row;
    beatsList.updateContent();
    beatsList.repaint();
    showFiles();
    save();
}

void OracleEditor::showFiles()
{
    files.clear();
    if (selected >= 0 && selected < (int) shown.size())
    {
        auto& b = shown[(size_t) selected];
        beatTitle.setText (b.style + "  Beat " + String (b.number).paddedLeft ('0', 2), dontSendNotification);
        beatInfo.setText (String (b.bpm) + " BPM  ·  " + feelingsText (b.feelings) + "  ·  " + b.family, dontSendNotification);
        int last = -1;
        for (auto& f : BeatLibrary::filesOf (b))
        {
            if ((int) f.group != last) { files.push_back ({ true, BeatFile::groupName (f.group), {} }); last = (int) f.group; }
            files.push_back ({ false, {}, f });
        }
        listen.setEnabled (b.mp3.existsAsFile());
    }
    else
    {
        beatTitle.setText ({}, dontSendNotification);
        beatInfo.setText ({}, dontSendNotification);
        listen.setEnabled (false);
    }
    filesList.updateContent();
    filesList.repaint();
}

void OracleEditor::togglePreview (int row)
{
    if (row < 0 || row >= (int) shown.size()) return;
    auto& b = shown[(size_t) row];
    if (!b.mp3.existsAsFile()) {selectBeat(row); startMidi(); return;}
    if (proc.isPreviewing() && proc.currentPreview() == b.mp3) proc.stopPreview();
    else proc.playPreview (b.mp3);
    if (row != selected) selectBeat (row);
    beatsList.repaint();
}

void OracleEditor::dragOut (const File& f, Component* from)
{
    if (! f.existsAsFile()) return;
    hint.setText ("Dropped: " + f.getFileName(), dontSendNotification);
    DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, from);
}

void OracleEditor::chooseFolder()
{
    chooser = std::make_unique<FileChooser> ("Where is your MIDI DRUMS BIBLE folder?",
                                             proc.library->getRoot().exists() ? proc.library->getRoot()
                                                                              : File::getSpecialLocation (File::userHomeDirectory).getChildFile ("Downloads"));
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectDirectories,
                          [this] (const FileChooser& fc)
                          {
                              auto f = fc.getResult();
                              if (f.isDirectory())
                              {
                                  proc.library->setRoot (f);
                                  if (f.getChildFile("ORACLE Kits").isDirectory()) proc.loadKits(f);
                              }
                              repaint();
                          });
}

File OracleEditor::gmFile() const
{
    for(const auto& row:files)
        if(!row.header && row.file.group==BeatFile::OneTrack && row.file.order==-100)
            return row.file.file;
    return {};
}

void OracleEditor::startMidi()
{
    if(!proc.sampler.ready) { pickBank(); return; }
    if(selected<0 || selected>=(int)shown.size()) return;
    proc.stopPreview();
    const auto& beat=shown[(size_t)selected];
    if(proc.sampler.audition(gmFile(),beat.bpm))
        hint.setText("Playing "+beat.style+" "+String(beat.number)+" at "+String(beat.bpm)+" BPM. Switch kits below.",dontSendNotification);
    else hint.setText("Couldn't open the full GM song. Check the pack folder.",dontSendNotification);
}

void OracleEditor::pickBank()
{
    chooser=std::make_unique<FileChooser>("Choose ORACLE Kits or its parent folder",proc.library->getRoot());
    chooser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectDirectories,
        [this](const FileChooser& fc)
        {
            auto f=fc.getResult();
            if(f.isDirectory())
                hint.setText(proc.loadKits(f)?"Ten kits loaded. Play MIDI or tap a pad.":"Choose ORACLE Kits with all 10 kit folders and 130 WAVs.",dontSendNotification);
        });
}

void OracleEditor::timerCallback()
{
    auto t = proc.getHostBpm();
    if (!kitBox.isPopupActive()) kitBox.setSelectedId(proc.sampler.kit.load()+1,dontSendNotification);
    if (!input.isPopupActive()) input.setSelectedId(proc.sampler.mode.load()+1,dontSendNotification);
    if (!volume.isMouseButtonDown()) volume.setValue(proc.sampler.level.load()*100,dontSendNotification);
    songTempo.setButtonText (t > 0 ? "Use my song's tempo (" + String (std::round (t)) + ")" : String ("Use my song's tempo"));
    songTempo.setEnabled (t > 0);
    listen.setButtonText (proc.isPreviewing() && selected >= 0 && selected < (int) shown.size()
                              && proc.currentPreview() == shown[(size_t) selected].mp3 ? "Stop" : "Listen");

    bool empty = all.empty();
    findButton.setVisible (empty && ! proc.library->isScanning());
    beatsList.setVisible (! empty);
    filesList.setVisible (! empty);
    listen.setVisible (! empty);
    auto& sampler=proc.sampler;
    const auto loaded=sampler.ready.load();
    bankButton.setButtonText(loaded?"Kits folder":"Load WAV kits");
    bankButton.setToggleState(!loaded,dontSendNotification);
    kitBox.setEnabled(loaded);
    playMidi.setEnabled(!empty && selected>=0 && loaded && gmFile()!=File());
    playMidi.setToggleState(loaded,dontSendNotification);
    playMidi.setButtonText(sampler.playing?"Restart  /  "+String(sampler.bar.load()):"Play MIDI");
    auto mask=sampler.meters.exchange(0);
    for(int i=0;i<triggers.size();++i)
    {
        triggers[i]->setEnabled(loaded);
        triggers[i]->setToggleState((mask&(1u<<i))!=0,dontSendNotification);
    }
    if (wasPlaying != proc.isPreviewing()) { wasPlaying = proc.isPreviewing(); beatsList.repaint(); }
    if (empty) repaint();
}

void OracleEditor::paint (Graphics& g)
{
    g.fillAll (bg);
    auto r = getLocalBounds();

    // title
    auto head = r.removeFromTop (78).reduced (24, 0);
    g.setColour (gold);
    g.setFont (FontOptions (34.0f, Font::bold).withKerningFactor (0.12f));
    g.drawText ("ORACLE", head.removeFromTop (52).withTrimmedTop (14), Justification::bottomLeft);
    g.setColour (dim);
    g.setFont (FontOptions (13.5f));
    g.drawText ("Find your groove. Play the full MIDI with any kit, then drag it into your session.", head, Justification::topLeft);

    auto deck=getLocalBounds().removeFromBottom(157).reduced(16,0).withTrimmedBottom(36);
    g.setColour(panel.brighter(.045f));
    g.fillRoundedRectangle(deck.toFloat(),9);
    g.setColour(gold);
    g.setFont(FontOptions(12.0f,Font::bold).withKerningFactor(.06f));
    g.drawText("SAMPLER",deck.getX()+14,deck.getY()+12,92,32,Justification::centredLeft);
    g.setFont(FontOptions(11.0f));
    g.setColour(dim);
    for(int i=0;i<triggers.size();++i)
    {
        auto pad=triggers[i]->getBounds();
        g.drawText(i==12?String("C / 60"):String(OracleSampler::keys[i]),pad.withY(pad.getBottom()+1).withHeight(17),Justification::centred);
    }

    // the two panels
    auto body = getLocalBounds().withTrimmedTop (250).reduced (16, 0).withTrimmedBottom (164);
    auto left = body.removeFromLeft (body.getWidth() * 46 / 100);
    body.removeFromLeft (12);
    g.setColour (panel.darker (0.25f));
    if (all.empty())
        g.fillRoundedRectangle (left.getUnion (body).toFloat(), 10);
    else
    {
        g.fillRoundedRectangle (left.toFloat(), 10);
        g.fillRoundedRectangle (body.toFloat(), 10);
    }

    if (all.empty())
    {
        g.setColour (text);
        g.setFont (FontOptions (18.0f, Font::bold));
        auto msg = proc.library->isScanning() ? String ("Reading your beats...")
                                              : String ("Where is your MIDI DRUMS BIBLE folder?");
        g.drawText (msg, getLocalBounds().withTrimmedTop (300).withHeight (30), Justification::centred);
        if (! proc.library->isScanning())
        {
            g.setColour (dim);
            g.setFont (FontOptions (13.5f));
            g.drawText ("Unzip the pack, then show ORACLE the folder once. It remembers it.",
                        getLocalBounds().withTrimmedTop (334).withHeight (24), Justification::centred);
        }
    }
}

void OracleEditor::resized()
{
    auto r = getLocalBounds();
    folderButton.setBounds (r.getRight() - 24 - 130, 26, 130, 32);
    ask.setBounds (folderButton.getX() - 12 - 140, 26, 140, 32);

    auto controls = r.withTrimmedTop (86).withHeight (154).reduced (24, 0);
    auto row = [&] (Label& l) { auto x = controls.removeFromTop (44); controls.removeFromTop (6); l.setBounds (x.removeFromLeft (80)); return x.withSizeKeepingCentre (x.getWidth(), 34); };

    auto s = row (speedLabel);
    anySpeed.setBounds (s.removeFromLeft (104)); s.removeFromLeft (10);
    halfDouble.setBounds (s.removeFromRight (206)); s.removeFromRight (10);
    songTempo.setBounds (s.removeFromRight (214)); s.removeFromRight (14);
    bpm.setBounds (s);

    auto f = row (feelLabel);
    auto w = (f.getWidth() - 9 * 5) / 10;
    for (auto* b : feelings) { b->setBounds (f.removeFromLeft (w)); f.removeFromLeft (5); }

    auto st = row (styleLabel);
    styleBox.setBounds (st.removeFromLeft (jmin (320, st.getWidth() / 2))); st.removeFromLeft (10);
    search.setBounds (st);

    auto body = r.withTrimmedTop (250).reduced (16, 0).withTrimmedBottom (164);
    auto left = body.removeFromLeft (body.getWidth() * 46 / 100);
    body.removeFromLeft (12);
    countLabel.setBounds (left.removeFromTop (34).reduced (14, 0).withTrimmedTop (8));
    beatsList.setBounds (left.reduced (4, 4));

    auto top = body.removeFromTop (76).reduced (16, 0);
    listen.setBounds (top.removeFromRight (96).withSizeKeepingCentre (96, 34));
    beatTitle.setBounds (top.removeFromTop (44).withTrimmedTop (12));
    beatInfo.setBounds (top);
    filesList.setBounds (body.reduced (4, 4));

    auto deck=r.withHeight(157).withY(r.getHeight()-157).reduced(28,0);
    auto topRow=deck.withY(deck.getY()+12).withHeight(32).withTrimmedLeft(86);
    kitBox.setBounds(topRow.removeFromLeft(141));
    topRow.removeFromLeft(9);
    input.setBounds(topRow.removeFromLeft(164));
    topRow.removeFromLeft(8);
    stop.setBounds(topRow.removeFromRight(82));
    topRow.removeFromRight(7);
    playMidi.setBounds(topRow.removeFromRight(124));
    topRow.removeFromRight(7);
    bankButton.setBounds(topRow.removeFromRight(118));
    volume.setBounds(topRow.reduced(6,0));
    auto padRow=deck.withTrimmedTop(55).withHeight(40);
    for(int i=0;i<triggers.size();++i)
        triggers[i]->setBounds(padRow.removeFromLeft(padRow.getWidth()/(triggers.size()-i)).reduced(2,0));
    hint.setBounds (r.removeFromBottom (36).reduced (24, 0));
    findButton.setBounds (r.withTrimmedTop (370).withHeight (44).withSizeKeepingCentre (300, 44));
}
