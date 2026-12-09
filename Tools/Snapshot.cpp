// Dev check, not shipped: reads the pack, opens the ORACLE window off screen and saves PNGs of it.
//   oracle_snapshot <pack folder> <out dir>
#include "../Source/PluginEditor.h"
using namespace juce;

static void shoot (Component& c, const File& f)
{
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, 2.0f);
    f.deleteFile();
    FileOutputStream out (f);
    PNGImageFormat().writeImageToStream (img, out);
    std::cout << "saved " << f.getFullPathName() << "\n";
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui;
    if (argc < 3) { std::cout << "usage: oracle_snapshot <pack> <outdir>\n"; return 1; }
    File pack (argv[1]), outDir (argv[2]);
    outDir.createDirectory();

    OracleProcessor proc;
    proc.library->setRoot (pack);
    auto t0 = Time::getMillisecondCounter();
    while (proc.library->isScanning()) MessageManager::getInstance()->runDispatchLoopUntil (50);
    MessageManager::getInstance()->runDispatchLoopUntil (100);
    auto beats = proc.library->getBeats();
    int withMp3 = 0; std::map<String,int> styles;
    for (auto& b : beats) { withMp3 += b.mp3.existsAsFile(); styles[b.style]++; }
    std::cout << "beats " << beats.size() << ", with preview " << withMp3 << ", styles " << styles.size()
              << ", scan ms " << (Time::getMillisecondCounter() - t0) << "\n";
    for (auto& [s, n] : styles) if (BeatLibrary::feelingsOf (s) == 0) std::cout << "  no feelings for style: " << s << "\n";
    if (! beats.empty())
        for (auto& f : BeatLibrary::filesOf (beats[0]))
            std::cout << "  [" << BeatFile::groupName (f.group) << "] " << f.label << " | " << f.detail << "\n";

    proc.ui.setProperty ("anySpeed", true, nullptr);
    proc.ui.setProperty ("feelings", 0, nullptr);
    {
        std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
        ed->setVisible (true);
        MessageManager::getInstance()->runDispatchLoopUntil (200);
        shoot (*ed, outDir.getChildFile ("1-all.png"));
    }
    proc.ui.setProperty ("anySpeed", false, nullptr);
    proc.ui.setProperty ("bpm", 75.0, nullptr);
    proc.ui.setProperty ("feelings", Feeling::Sad, nullptr);
    proc.ui.setProperty ("beat", "", nullptr);
    {
        std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
        ed->setVisible (true);
        MessageManager::getInstance()->runDispatchLoopUntil (200);
        shoot (*ed, outDir.getChildFile ("2-sad-75.png"));
    }
    {
        proc.library->setRoot (File::getSpecialLocation (File::tempDirectory));
        while (proc.library->isScanning()) MessageManager::getInstance()->runDispatchLoopUntil (50);
        MessageManager::getInstance()->runDispatchLoopUntil (100);
        std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
        ed->setVisible (true);
        MessageManager::getInstance()->runDispatchLoopUntil (300);
        shoot (*ed, outDir.getChildFile ("3-no-folder.png"));
        proc.library->setRoot (pack);
        while (proc.library->isScanning()) MessageManager::getInstance()->runDispatchLoopUntil (50);
    }
    return 0;
}
