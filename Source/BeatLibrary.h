#pragma once
#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>
#include <vector>
#include <mutex>
#include <functional>
#include <atomic>
#include <memory>
#include <algorithm>

// The ten feelings ORACLE asks about. A style can carry more than one.
namespace Feeling
{
    enum : int { Sad = 1, Summer = 2, Club = 4, Dark = 8, Chill = 16, Hard = 32, Aggressive = 64, Dreamy = 128, Love = 256, Bouncy = 512 };
    static constexpr int all[] = { Sad, Dark, Hard, Aggressive, Chill, Dreamy, Love, Summer, Club, Bouncy };
    juce::String name (int f);
}

struct Beat
{
    juce::String style, family, base;   // base = "MDK2_Trap_Beat01_154bpm"
    int number = 0, bpm = 0, feelings = 0;
    juce::File dir, mp3;
};

struct BeatFile
{
    enum Group { WholeSong, Sections, MoreSections, DrumsAlone, OneTrack };
    Group group;
    juce::String label, detail;       // "Hook", "8 bars"
    int order = 0;
    juce::File file;
    static juce::String groupName (Group g);
};

// One scan of the pack, shared by every ORACLE in the session (SharedResourcePointer).
class BeatLibrary
{
public:
    BeatLibrary();
    ~BeatLibrary();

    juce::File getRoot() const;
    bool setRoot (const juce::File& f);         // false if no beats were found there
    juce::File findPackSomewhere() const;        // looks in the usual folders

    std::vector<Beat> getBeats() const;
    bool isScanning() const { return scanning.load(); }

    // callbacks fire on the message thread after a scan ends
    void addListener (void* owner, std::function<void()> cb);
    void removeListener (void* owner);

    static std::vector<BeatFile> filesOf (const Beat& b);
    static juce::String familyOf (const juce::String& style);
    static int feelingsOf (const juce::String& style);

    juce::PropertiesFile& settings() { return *props; }

private:
    void scan (juce::File root);
    static void collect (const juce::File& dir, const juce::String& style, int depth, std::vector<Beat>& out,
                         juce::HashMap<juce::String, juce::File>& mp3s);

    mutable std::mutex lock;
    std::vector<Beat> beats;
    juce::File root;
    std::atomic<bool> scanning { false };
    std::unique_ptr<juce::PropertiesFile> props;
    std::vector<std::pair<void*, std::function<void()>>> listeners;
    std::unique_ptr<juce::Thread> worker;
    std::shared_ptr<int> aliveToken = std::make_shared<int> (0);
};
