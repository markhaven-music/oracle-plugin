#include "BeatLibrary.h"
#include <juce_events/juce_events.h>
#include <thread>
#include <map>

using namespace juce;

String Feeling::name (int f)
{
    switch (f)
    {
        case Sad: return "Sad";
        case Summer: return "Summer";
        case Club: return "Club";
        case Dark: return "Dark";
        case Chill: return "Chill";
        case Hard: return "Hard";
        case Aggressive: return "Aggressive";
        case Dreamy: return "Dreamy";
        case Love: return "Love";
        case Bouncy: return "Bouncy";
        default: return {};
    }
}

String BeatFile::groupName (Group g)
{
    switch (g)
    {
        case WholeSong: return "THE WHOLE SONG";
        case Sections: return "PART BY PART";
        case MoreSections: return "MORE PARTS";
        case DrumsAlone: return "EACH DRUM ALONE";
        case OneTrack: return "GM DRUM MAP + SEPARATE BASS";
    }
    return {};
}

namespace
{
    struct StyleInfo { const char* family; int feelings; };
    using namespace Feeling;

    const std::map<String, StyleInfo>& styleBook()
    {
        static const std::map<String, StyleInfo> book {
            { "Trap",                   { "Hip-Hop and Trap", Hard | Dark | Bouncy } },
            { "Atlanta Trap",           { "Hip-Hop and Trap", Bouncy | Hard | Club } },
            { "Dark Trap",              { "Hip-Hop and Trap", Dark | Hard | Aggressive } },
            { "Melodic Trap",           { "Hip-Hop and Trap", Dreamy | Sad | Love } },
            { "Psychedelic Trap",       { "Hip-Hop and Trap", Dreamy | Dark | Chill } },
            { "Pain Trap",              { "Hip-Hop and Trap", Sad | Dark | Hard } },
            { "Memphis Trap",           { "Hip-Hop and Trap", Dark | Aggressive | Hard } },
            { "Florida Trap",           { "Hip-Hop and Trap", Bouncy | Aggressive | Hard } },
            { "Slow Bounce",            { "Hip-Hop and Trap", Bouncy | Chill | Love } },
            { "Drill",                  { "Hip-Hop and Trap", Dark | Aggressive | Hard } },
            { "Rage and Plugg",         { "Hip-Hop and Trap", Aggressive | Hard | Dreamy } },
            { "Hyperpop",               { "Hip-Hop and Trap", Aggressive | Club | Dreamy } },
            { "Detroit",                { "Hip-Hop and Trap", Hard | Bouncy | Aggressive } },
            { "West Coast",             { "Hip-Hop and Trap", Bouncy | Club | Summer } },
            { "Phonk",                  { "Hip-Hop and Trap", Dark | Aggressive | Hard } },
            { "Memphis and Phonk",      { "Hip-Hop and Trap", Dark } },
            { "Boom Bap",               { "Hip-Hop and Trap", Hard | Chill | Dark } },
            { "Lo-Fi",                  { "Hip-Hop and Trap", Chill | Sad | Dreamy } },
            { "RnB Trapsoul",           { "Hip-Hop and Trap", Love | Sad | Chill } },
            { "New Orleans Bounce",     { "Hip-Hop and Trap", Bouncy | Club | Summer } },
            { "Miami Bass and Electro", { "Hip-Hop and Trap", Club | Bouncy | Summer } },
            { "Jersey Club",            { "Hip-Hop and Trap", Club | Bouncy | Summer } },
            { "Reggaeton",              { "Latin, Caribbean and Afro", Summer | Club | Love } },
            { "Dembow",                 { "Latin, Caribbean and Afro", Club | Bouncy | Summer } },
            { "Moombahton",             { "Latin, Caribbean and Afro", Summer | Club | Bouncy } },
            { "Dancehall",              { "Latin, Caribbean and Afro", Summer | Bouncy | Club } },
            { "Reggae",                 { "Latin, Caribbean and Afro", Chill | Summer | Love } },
            { "Baile Funk",             { "Latin, Caribbean and Afro", Club | Bouncy | Aggressive } },
            { "Afrobeats",              { "Latin, Caribbean and Afro", Summer | Love | Bouncy } },
            { "Amapiano",               { "Latin, Caribbean and Afro", Club | Summer | Chill } },
            { "Gqom",                   { "Latin, Caribbean and Afro", Dark | Club | Hard } },
            { "House",                  { "Club and Rave", Club | Summer | Bouncy } },
            { "Deep House",             { "Club and Rave", Chill | Club | Dreamy } },
            { "Tech House",             { "Club and Rave", Club | Bouncy | Dark } },
            { "Afro House",             { "Club and Rave", Club | Summer | Dreamy } },
            { "Disco and Nu Disco",     { "Club and Rave", Summer | Club | Love } },
            { "Techno",                 { "Club and Rave", Dark | Club | Hard } },
            { "Trance",                 { "Club and Rave", Dreamy | Club | Summer } },
            { "UK Garage",              { "Club and Rave", Club | Bouncy | Love } },
            { "Footwork and Juke",      { "Club and Rave", Club | Aggressive | Bouncy } },
            { "Drum and Bass",          { "Club and Rave", Aggressive | Club | Dark } },
            { "Jungle and Breaks",      { "Club and Rave", Aggressive | Dark | Club } },
            { "Dubstep",                { "Club and Rave", Hard | Dark | Aggressive } },
            { "EDM Trap",               { "Club and Rave", Hard | Club | Aggressive } },
            { "Future Bass",            { "Club and Rave", Dreamy | Summer | Love } },
            { "EDM Trap and Future Bass", { "Club and Rave", Hard | Summer } },
            { "Synthwave",              { "Band", Dreamy | Dark | Chill } },
            { "Funk",                   { "Band", Bouncy | Summer | Club } },
            { "Neo Soul",               { "Band", Love | Chill | Dreamy } },
            { "Rock and Pop Punk",      { "Band", Aggressive | Hard | Sad } },
            { "Pop",                    { "Band", Summer } },
        };
        return book;
    }

    // "MDK2_Trap_Beat01_154bpm" -> number 1, bpm 154. False if the name is not a beat folder.
    bool parseBase (const String& name, int& number, int& bpm)
    {
        if (! name.endsWithIgnoreCase ("bpm")) return false;
        auto toks = StringArray::fromTokens (name, "_", {});
        if (toks.size() < 3) return false;
        auto b = toks[toks.size() - 1].dropLastCharacters (3);
        auto n = toks[toks.size() - 2];
        if (! n.startsWithIgnoreCase ("Beat") || ! b.containsOnly ("0123456789") || b.isEmpty()) return false;
        number = n.substring (4).getIntValue();
        bpm = b.getIntValue();
        return number > 0 && bpm > 0;
    }

    // "08 Hook - Lift after 4 (8 bars)" -> order 8, label "Hook - Lift after 4", detail "8 bars"
    void splitLabel (String s, int& order, String& label, String& detail)
    {
        s = s.trim();
        if (s.endsWithChar (')') && s.containsChar ('('))
        {
            detail = s.fromLastOccurrenceOf ("(", false, false).dropLastCharacters (1).trim();
            s = s.upToLastOccurrenceOf ("(", false, false).trim();
        }
        auto first = s.upToFirstOccurrenceOf (" ", false, false);
        if (first.containsOnly ("0123456789") && first.isNotEmpty())
        {
            order = first.getIntValue();
            s = s.fromFirstOccurrenceOf (" ", false, false).trim();
        }
        label = s;
    }
}

String BeatLibrary::familyOf (const String& style)
{
    auto& b = styleBook();
    auto it = b.find (style);
    return it != b.end() ? String (it->second.family) : String ("More styles");
}

int BeatLibrary::feelingsOf (const String& style)
{
    auto& b = styleBook();
    auto it = b.find (style);
    return it != b.end() ? it->second.feelings : 0;
}

BeatLibrary::BeatLibrary()
{
    PropertiesFile::Options o;
   #if defined (ORACLE_TEST)
    o.applicationName = "OracleTest";
    o.folderName = File::getSpecialLocation(File::tempDirectory).getChildFile("oracle-qa").getFullPathName();
   #else
    o.applicationName = "ORACLE";
    o.folderName = "Grind Studio/ORACLE";
   #endif
    o.filenameSuffix = ".settings";
    o.osxLibrarySubFolder = "Application Support";
    props = std::make_unique<PropertiesFile> (o);

    File saved (props->getValue ("root"));
    if (saved.isDirectory())
        setRoot (saved);
    else if (auto found = findPackSomewhere(); found.isDirectory())
        setRoot (found);
}

BeatLibrary::~BeatLibrary()
{
    aliveToken.reset();
    if (worker) worker->stopThread (4000);
}

File BeatLibrary::getRoot() const
{
    std::lock_guard<std::mutex> g (lock);
    return root;
}

File BeatLibrary::findPackSomewhere() const
{
    Array<File> places {
        File::getSpecialLocation (File::userHomeDirectory).getChildFile ("Downloads"),
        File::getSpecialLocation (File::userDesktopDirectory),
        File::getSpecialLocation (File::userMusicDirectory),
        File::getSpecialLocation (File::userDocumentsDirectory),
    };
    for (auto& p : places)
        for (auto& d : p.findChildFiles (File::findDirectories, false, "*"))
            if (d.getFileName().containsIgnoreCase ("DRUMS BIBLE") || d.getFileName().containsIgnoreCase ("Drum Kit Vol.2"))
                return d;
    return {};
}

bool BeatLibrary::setRoot (const File& f)
{
    if (! f.isDirectory()) return false;
    {
        std::lock_guard<std::mutex> g (lock);
        root = f;
    }
    props->setValue ("root", f.getFullPathName());
    props->saveIfNeeded();

    if (worker) worker->stopThread (4000);
    scanning = true;

    struct Scan : Thread
    {
        Scan (BeatLibrary& l, File r) : Thread ("ORACLE scan"), lib (l), dir (std::move (r)) {}
        void run() override { lib.scan (dir); }
        BeatLibrary& lib; File dir;
    };
    worker = std::make_unique<Scan> (*this, f);
    worker->startThread();
    return true;
}

void BeatLibrary::collect (const File& dir, const String& style, int depth, std::vector<Beat>& out,
                           HashMap<String, File>& mp3s)
{
    for (auto& f : dir.findChildFiles (File::findFiles, false, "*.mp3"))
        mp3s.set (f.getFileNameWithoutExtension(), f);

    for (auto& d : dir.findChildFiles (File::findDirectories, false, "*"))
    {
        Beat b;
        if (parseBase (d.getFileName(), b.number, b.bpm))
        {
            b.style = style;
            b.family = familyOf (style);
            b.feelings = feelingsOf (style);
            b.base = d.getFileName();
            b.dir = d;
            out.push_back (std::move (b));
        }
        else if (depth < 4 && ! d.getFileName().containsIgnoreCase ("Build Your Own"))
        {
            collect (d, d.getFileName(), depth + 1, out, mp3s);
        }
        if (Thread::currentThreadShouldExit()) return;
    }
}

void BeatLibrary::scan (File dir)
{
    std::vector<Beat> found;
    HashMap<String, File> mp3s;
    collect (dir, dir.getFileName(), 0, found, mp3s);

    for (auto& b : found)
        if (mp3s.contains (b.base)) b.mp3 = mp3s[b.base];

    std::sort (found.begin(), found.end(), [] (const Beat& a, const Beat& b)
    {
        return a.style != b.style ? a.style < b.style : a.number < b.number;
    });

    if (Thread::currentThreadShouldExit()) return;
    {
        std::lock_guard<std::mutex> g (lock);
        beats = std::move (found);
    }
    scanning = false;

    MessageManager::callAsync ([this, alive = std::weak_ptr<int> (aliveToken)]
    {
        if (alive.expired()) return;
        auto copy = listeners;
        for (auto& l : copy) l.second();
    });
}

std::vector<Beat> BeatLibrary::getBeats() const
{
    std::lock_guard<std::mutex> g (lock);
    return beats;
}

void BeatLibrary::addListener (void* owner, std::function<void()> cb)
{
    listeners.emplace_back (owner, std::move (cb));
}

void BeatLibrary::removeListener (void* owner)
{
    listeners.erase (std::remove_if (listeners.begin(), listeners.end(),
                                     [owner] (auto& l) { return l.first == owner; }), listeners.end());
}

std::vector<BeatFile> BeatLibrary::filesOf (const Beat& b)
{
    std::vector<BeatFile> out;
    auto add = [&] (const File& folder, BeatFile::Group group)
    {
        for (auto& f : folder.findChildFiles (File::findFiles, false, "*.mid"))
        {
            BeatFile bf;
            bf.group = group;
            bf.file = f;
            auto rest = f.getFileNameWithoutExtension().fromFirstOccurrenceOf (b.base + " - ", false, true);
            if (rest.isEmpty()) rest = f.getFileNameWithoutExtension();

            if (rest.startsWithIgnoreCase ("FULL SONG"))
            {
                if (group == BeatFile::OneTrack) bf.group = BeatFile::OneTrack;
                else bf.group = BeatFile::WholeSong;
                splitLabel (rest, bf.order, bf.label, bf.detail);
                bf.order = rest.containsIgnoreCase ("EXTENDED") ? 1 : 0;
                bf.label = rest.containsIgnoreCase ("EXTENDED") ? "Full song, extended" : "Full song";
                if (group == BeatFile::OneTrack) bf.order -= 100;
            }
            else
            {
                splitLabel (rest, bf.order, bf.label, bf.detail);
                if (group == BeatFile::DrumsAlone)
                {
                    // "Verse and Hook - Snare" -> label "Snare", detail "Verse and Hook"
                    bf.detail = rest.upToLastOccurrenceOf (" - ", false, false);
                    bf.label = rest.fromLastOccurrenceOf (" - ", false, false);
                }
            }
            if (group == BeatFile::OneTrack && bf.detail == "GM") bf.detail = {};
            out.push_back (bf);
        }
    };

    add (b.dir, BeatFile::Sections);
    add (b.dir.getChildFile ("More Sections"), BeatFile::MoreSections);
    add (b.dir.getChildFile ("Parts"), BeatFile::DrumsAlone);
    add (b.dir.getChildFile ("Drum Rack (GM)"), BeatFile::OneTrack);

    std::sort (out.begin(), out.end(), [] (const BeatFile& x, const BeatFile& y)
    {
        if (x.group != y.group)
        {
            if (x.group == BeatFile::OneTrack) return true;
            if (y.group == BeatFile::OneTrack) return false;
            return x.group < y.group;
        }
        if (x.group == BeatFile::DrumsAlone)
            return x.detail != y.detail ? x.detail > y.detail : x.label < y.label;   // Verse first, then Hook
        return x.order != y.order ? x.order < y.order : x.label < y.label;
    });
    return out;
}
