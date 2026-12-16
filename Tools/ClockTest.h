#pragma once
#include "../Source/PluginProcessor.h"

// Test host, never part of the production plugin.
struct SessionClock : juce::AudioPlayHead
{
    juce::Optional<PositionInfo> getPosition() const override { return info; }
    PositionInfo info;
    void set(double ppq,double bpm,bool running=true)
    {
        info={};
        info.setIsPlaying(running);
        info.setPpqPosition(ppq);
        info.setBpm(bpm);
        info.setPpqPositionOfLastBarStart(std::floor(ppq/4.0)*4.0);
    }
};

inline void exerciseClock(OracleProcessor& proc,const juce::File& song)
{
    SessionClock host;
    auto& kit=proc.sampler;
    using Phase=OracleSampler::Phase;
    proc.setPlayHead(&host);
    auto check=[](bool pass,const char* msg){if(!pass){ std::cerr<<"FAIL clock "<<msg<<std::endl;std::exit(24); }};
    auto close=[](double a,double b){return std::abs(a-b)<1.e-7;};
    using namespace juce;
    for(int rate : {44100,48000,96000}) {
        for(int size : {128,511,1024}) {
            proc.prepareToPlay(rate,size);
            kit.followHost=true;
            const double beat=120.0/(60*rate);
            AudioBuffer<float> out(2,size);
            MidiBuffer in;
            auto render=[&](double ppq,double bpm=120,bool moving=true) {
                host.set(ppq,bpm,moving); proc.processBlock(out,in);
            };
            auto start=[&] {
                kit.stop();
                proc.prepareToPlay(rate,size);
                check(kit.audition(song,154),"audition");
            };
            start();
            const int offset=size/2;
            render(12.0-(size+offset)*beat);
            check(out.getMagnitude(0,size)==0 && kit.phase.load()==Phase::waiting,"silence before launch");
            render(12.0-offset*beat);
            check(out.getMagnitude(0,offset)==0 && out.getMagnitude(offset,size-offset)>.001f,"in-block downbeat");
            auto ppq=12.0+(size-offset)*beat;
            for(int j=0;j<320;++j) {
                double bpm=j<130?120.:j<240?93.5:127.25;
                render(ppq,bpm);
                ppq+=size*bpm/(60.0*rate);
                check(close(kit.position.load(),(ppq-12)/4),"tempo transition");
            }
            render(28.0);
            check(close(kit.position.load(),4+size*beat/4),"forward seek");
            render(12.0);
            check(close(kit.position.load(),size*beat/4),"loop return");
            render(4.0);
            check(close(kit.position.load(),size*beat/4),"loop before first launch");
            render(4.0+size*beat,120,false);
            check(kit.phase.load()==Phase::paused,"pause");
            for(int j=0;j<4;++j)render(4,120,false);
            check(out.getMagnitude(0,size)==0,"stop leaves no notes hanging");
            render(4.0);
            check(kit.phase.load()==Phase::following && out.getMagnitude(0,size)>.001f,"restart");
            host.info.setBpm({});
            proc.processBlock(out,in);
            check(kit.phase.load()==Phase::paused,"loss of host tempo");
            render(4.0);
            check(kit.phase.load()==Phase::following,"clock returns");
            kit.followHost=false;
            const auto prior=kit.position.load();
            render(4.0+size*beat);
            check(close(kit.position.load(),prior+size*154.0/(240*rate)),"original keeps position");
            start();render(1.0,93.5);
            check(kit.phase.load()==Phase::original && out.getMagnitude(0,size)>.001f,"original ignores grid");
            kit.followHost=true;
            start();render(1.0,120,false);
            check(close(kit.position.load(),size*beat/4),"stopped host preview");
            start();host.set(0,120);host.info.setPpqPosition({});
            proc.processBlock(out,in);
            check(kit.phase.load()==Phase::tempoOnly && close(kit.position.load(),size*beat/4),"no PPQ");
            start();host.set(1,120);host.info.setBpm({});
            proc.processBlock(out,in);
            check(proc.getHostBpm()==0 && kit.phase.load()==Phase::original,"no tempo fallback");
            start();host.set(5.5-offset*beat,120);host.info.setPpqPositionOfLastBarStart(2.5);
            host.info.setTimeSignature(AudioPlayHead::TimeSignature{3,4});
            proc.processBlock(out,in);
            check(out.getMagnitude(0,offset)==0 && out.getMagnitude(offset,size-offset)>.001f,"host meter");
            start();in.addEvent(MidiMessage::noteOn(10,36,(uint8)117),14);
            render(1.0,120);
            check(out.getMagnitude(0,14)==0 && out.getMagnitude(14,size-14)>.001f,"live track while waiting");
            kit.stop();
        }
        std::cout<<"PASS DAW clock "<<rate<<" Hz, buffers 128 / 511 / 1024, cue, loop, seek, tempo, stop, original, live MIDI"<<std::endl;
    }
    proc.setPlayHead(nullptr);
    kit.followHost=false;
    MemoryBlock state;proc.getStateInformation(state);kit.followHost=true;
    proc.setStateInformation(state.getData(),(int)state.getSize());
    check(!kit.followHost,"session mode");
    kit.followHost=true;
    proc.prepareToPlay(48000,512);
    AudioBuffer<float> out(2,512);MidiBuffer in;proc.processBlock(out,in);
}
