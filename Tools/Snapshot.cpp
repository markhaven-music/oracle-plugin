// Dev check, not shipped: reads the pack, opens the ORACLE window off screen and saves PNGs of it.
//   oracle_snapshot <pack folder> <out dir>
#include "../Source/PluginEditor.h"
#include "ClockTest.h"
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
    proc.library->settings().removeValue("favourites"); // Isolated OracleTest preferences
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
                for(int alt=0;alt<kit.layers;++alt) {
                for (auto& choice:kit.sound) choice=alt;
                for(int pad : OracleSampler::keys) {
                    proc.prepareToPlay(rate,512);
                    kit.mode=2;
                    hit(pad?10:1,pad?pad:60,116,79);
                    proc.processBlock(out,in);
                    check(out.getMagnitude(0,0,79)==0 && out.getMagnitude(0,79,433)>.005f,"note offset");
                    check(in.isEmpty(),"MIDI cleared");
                }
                }
            }
            proc.prepareToPlay(rate,512);
            auto first=pack.getChildFile("1. Full Song Beats/Trap/MDK2_Trap_Beat01_154bpm/Drum Rack (GM)/MDK2_Trap_Beat01_154bpm - FULL SONG (GM).mid");
            check(kit.audition(first,154),"Trap 01 file");
            double sum=0;
            int frames=0;
            while(kit.playing && frames<rate*114) {
                kit.kit=(frames/(rate*2))%10;
                kit.sound[(size_t)(frames/512%13)]=(frames/1024)%kit.layers.load();
                proc.processBlock(out,in);
                auto peak=out.getMagnitude(0,512);
                check(std::isfinite(peak) && peak<=1,"finite audio");
                sum+=out.getRMSLevel(0,0,512);
                frames+=512;
            }
            check(sum>1 && std::abs(frames-72*240.0*rate/154)<513,"72 bar duration");
            std::cout<<"PASS "<<kit.layers*130<<" sounds and 72 bars with kit changes, "<<rate<<" Hz, "<<frames<<" frames\n";
        }
        kit.kit=5;kit.mode=1;kit.level=.64f;kit.sound[0]=4;kit.sound[12]=7;
        MemoryBlock state;
        proc.getStateInformation(state);
        kit.kit=0;kit.mode=0;kit.level=0;kit.sound[0]=0;kit.sound[12]=0;
        proc.setStateInformation(state.getData(),(int)state.getSize());
        check(kit.sound[0]==4&&kit.sound[12]==7&&kit.kit==5&&kit.mode==1&&std::abs(kit.level-.64f)<.001f,"restore");
        kit.kit=0;kit.mode=0;kit.level=.78f;for(auto& x:kit.sound)x=0;kit.meters=0;kit.peak=0;
        exerciseClock(proc,pack.getChildFile("1. Full Song Beats/Trap/MDK2_Trap_Beat01_154bpm/Drum Rack (GM)/MDK2_Trap_Beat01_154bpm - FULL SONG (GM).mid"));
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
    if (argc>3){
        proc.ui.setProperty("style","Trap",nullptr);
        proc.ui.setProperty("beat","",nullptr);
        std::unique_ptr<AudioProcessorEditor> ed(proc.createEditor());
        auto* editor=dynamic_cast<OracleEditor*>(ed.get());
        ed->setVisible(true);
        MessageManager::getInstance()->runDispatchLoopUntil(150);
        auto* orb=ed->findChildWithID("orbit");
        auto* pad=ed->findChildWithID("pad0");
        if(!editor||!orb||!pad)return 6;
        shoot(*ed,outDir.getChildFile("4-trap.png"));
        ed->setSize(1000,700);
        shoot(*ed,outDir.getChildFile("5-small.png"));
        ed->setSize(1190,844);
        auto gesture=[](Component* c,int dx,int dy,bool arrow=false){
            Point<float> start=arrow?Point<float>(c->getWidth()-6.f,c->getHeight()-11.f):c->getLocalBounds().getCentre().toFloat();
            auto event=[&](Point<float> pt,bool down,bool moved) {
                return MouseEvent(Desktop::getInstance().getMainMouseSource(),pt,ModifierKeys(down?ModifierKeys::leftButtonModifier:0),1,0,0,0,0,c,c,Time::getCurrentTime(),start,Time::getCurrentTime(),1,moved);
            };
            c->mouseDown(event(start,true,false));
            if(dx||dy)c->mouseDrag(event(start.translated((float)dx,(float)dy),true,true));
            c->mouseUp(event(start.translated((float)dx,(float)dy),false,dx||dy));
        };
        auto& kit=proc.sampler;
        proc.prepareToPlay(48000,1600);
        auto invoke=[&](const String& id) {
            auto* control=dynamic_cast<Button*>(ed->findChildWithID(id));
            if(!control)std::exit(13);
            control->triggerClick();
            MessageManager::getInstance()->runDispatchLoopUntil(140);
        };
        auto* roll=ed->findChildWithID("roll");
        if(!roll || !roll->isVisible() || pad->isVisible())return 25;
        invoke("kitDeck");
        if(roll->isVisible() || !pad->isVisible())return 26;
        shoot(*ed,outDir.getChildFile("6-kit.png"));
        invoke("midiDeck");
        SessionClock session;
        proc.setPlayHead(&session);
        session.set(44,120);
        AudioBuffer<float> clockBuffer(2,1600); MidiBuffer clockIn;
        proc.processBlock(clockBuffer,clockIn);
        editor->tickForTest();
        if(!kit.followHost)return 27;
        invoke("original");
        if(kit.followHost)return 28;
        invoke("syncDaw");
        if(!kit.followHost)return 29;
        editor->tickForTest();
        shoot(*ed,outDir.getChildFile("7-sync.png"));
        std::cout<<"PASS MIDI roll, Kit pads, Original and Sync DAW buttons"<<std::endl;
        auto total=editor->results().size();
        if(total!=40)return 14;
        editor->toggleSaved(0);
        invoke("saved");
        if(editor->results().size()!=1)return 15;
        invoke("saved");editor->toggleSaved(0);
        if(editor->results().size()!=total)return 16;
        invoke("stems");
        if(editor->fileRows().size()<2 || editor->fileRows()[1].file.group!=BeatFile::DrumsAlone)return 17;
        invoke("sections");
        if(editor->fileRows().size()<2 || editor->fileRows()[1].file.group!=BeatFile::WholeSong)return 18;
        invoke("gm");
        if(editor->fileRows().size()<2 || editor->fileRows()[1].file.group!=BeatFile::OneTrack)return 19;
        std::cout<<"PASS 40 Trap beats, star and filter, stem, section and GM views"<<std::endl;
        invoke("kitDeck");
        gesture(pad,0,0,true);
        if(kit.layers==8&&kit.sound[0]!=1)return 7;
        kit.sound[0]=0;kit.stop();invoke("midiDeck");
        gesture(orb,0,0);
        if(!kit.playing)return 8;
        gesture(orb,0,-46);
        if(!kit.playing||kit.kit!=2)return 9;
        gesture(orb,0,0);
        if(kit.playing)return 10;
        kit.kit=0;
        std::cout<<"PASS central click, drag through two kits, stop and pad change"<<std::endl;
        if(argc>4) {
            File dir(argv[4]);dir.createDirectory();
            File audio=dir.getChildFile("audio.f32");audio.deleteFile();FileOutputStream track(audio);
            gesture(orb,0,0);
            AudioBuffer<float> out(2,1600); MidiBuffer in;
            int frame=0,blockNo=0;
            while(kit.playing&&kit.position.load()<16 && blockNo<1500) {
                session.set(44+blockNo++/15.0,120);
                if(frame==240)invoke("original");
                if(frame==427)gesture(orb,0,-46);
                if(frame==491)invoke("kitDeck");
                if(frame==527)gesture(pad,0,0,true);
                if(frame==566)invoke("midiDeck");
                proc.processBlock(out,in);
                if(blockNo<=240)continue;
                track.write(out.getReadPointer(0),1600*sizeof(float));
                editor->tickForTest();
                auto img=ed->createComponentSnapshot(ed->getLocalBounds());
                auto name=dir.getChildFile("frame"+String(frame++).paddedLeft('0',4)+".jpg");
                name.deleteFile();
                FileOutputStream file(name);JPEGImageFormat format;format.setQuality(.96f);
                format.writeImageToStream(img,file);
            }
            std::cout<<"Rendered "<<frame<<" frames at 30 fps"<<std::endl;
            kit.stop();kit.kit=0;kit.sound[0]=0;
        }
        proc.setPlayHead(nullptr);
        proc.processBlock(clockBuffer,clockIn);
        proc.ui.setProperty("style","",nullptr);
    }
    proc.ui.setProperty("style","",nullptr);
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
