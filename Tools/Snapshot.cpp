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
    if (argc > 3 && !proc.loadKits(File(argv[3]))) return 3;
    if (argc > 3) {
        auto check=[](bool ok,const char* tag){if(!ok){std::cerr<<"FAIL "<<tag<<"\n";std::exit(2);}};
        auto& kit=proc.sampler;
        for (auto rate : {44100,48000,96000}) {
            proc.prepareToPlay(rate,512);
            AudioBuffer<float> out(2,512);
            MidiBuffer in;
            auto hit=[&](int ch,int pitch,int vel,int pos){
                in.addEvent(MidiMessage::noteOn(ch,pitch,(uint8)vel),pos);
            };
            for(int i=0;i<10;++i) {
                kit.kit=i;
                for(int pad : OracleSampler::keys) {
                    proc.prepareToPlay(rate,512);
                    kit.mode=2;
                    hit(pad?10:1,pad?pad:60,116,79);
                    proc.processBlock(out,in);
                    check(out.getMagnitude(0,0,79)==0 && out.getMagnitude(0,79,433)>.005f,"note offset");
                    check(in.isEmpty(),"MIDI cleared");
                }
            }
            proc.prepareToPlay(rate,512);
            auto first=pack.getChildFile("1. Full Song Beats/Trap/MDK2_Trap_Beat01_154bpm/Drum Rack (GM)/MDK2_Trap_Beat01_154bpm - FULL SONG (GM).mid");
            check(kit.audition(first,154),"Trap 01 file");
            double sum=0;
            int frames=0;
            while(kit.playing && frames<rate*114) {
                kit.kit=(frames/(rate*2))%10;
                proc.processBlock(out,in);
                auto peak=out.getMagnitude(0,512);
                check(std::isfinite(peak) && peak<=1,"finite audio");
                sum+=out.getRMSLevel(0,0,512);
                frames+=512;
            }
            check(sum>1 && std::abs(frames-72*240.0*rate/154)<513,"72 bar duration");
            std::cout<<"PASS 130 sounds and 72 bars with kit changes, "<<rate<<" Hz, "<<frames<<" frames\n";
        }
        kit.kit=5;kit.mode=1;kit.level=.64f;
        MemoryBlock state;
        proc.getStateInformation(state);
        kit.kit=0;kit.mode=0;kit.level=0;
        proc.setStateInformation(state.getData(),(int)state.getSize());
        check(kit.kit==5&&kit.mode==1&&std::abs(kit.level-.64f)<.001f,"restore");
        kit.kit=0;kit.mode=0;kit.level=.78f;
        std::cout<<"PASS state restore\n";
    }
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
        auto empty=outDir.getChildFile("empty"); empty.createDirectory(); proc.library->setRoot (empty);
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
