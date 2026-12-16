#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <array>
#include <mutex>
#include <vector>

// Immutable bank prepared off the audio thread. No file reads, resizing or waiting in render().
class OracleSampler
{
public:
    static constexpr int keys[] {36,38,39,42,46,37,41,45,50,56,64,82,0};
    static constexpr const char* names[] {"Kick","Snare","Clap","Hat","Open","Rim","Lo tom","Mid tom","Hi tom","Bell","Conga","Shake","808"};
    static constexpr const char* styles[] {"Trap","Dark Trap","Drill","Boom Bap","RnB","Afro","Reggaeton","House","UK Garage","Electronic"};
    static constexpr const char* voicesByName[] {"Classic","Punch","Dust","Glass","Velvet","Wire","Grain","Air"};
    std::array<std::atomic<int>,13> sound{};
    std::atomic<int> layers{1};
    std::atomic<float> peak{0};
    std::atomic<double> position{0};
    std::atomic<int> kit{0}, mode{0}; // 0 all-channel drums, 1 pitched bass, 2 GM 10 + bass 1
    std::atomic<float> level{0.78f};
    std::atomic<bool> ready{false}, playing{false};
    std::atomic<unsigned> pads{0}, meters{0};
    std::atomic<int> bar{0};

    // Called on the UI thread. A weak cache shares the bank across DAW instances.
    juce::File artwork() const { return data ? data->dir.getChildFile("Eclipse.png") : juce::File{}; }
    std::array<float,36> overview(int pad) const
    {
        if (!data) return {};
        const auto group=juce::jlimit(0,9,kit.load())*8+juce::jlimit(0,data->count-1,sound[(size_t)pad].load());
        return data->waves[(size_t)group][(size_t)pad];
    }

    void prepare(double sr)
    {
        const juce::SpinLock::ScopedLockType guard(lock);
        rate=sr;
        voices={};
        sampleTime=0;
        cursor=0;
        pads.store(0);
    }
    bool load(juce::File dir)
    {
        if(dir.getChildFile("ORACLE Kits").isDirectory()) dir=dir.getChildFile("ORACLE Kits");
        if(!dir.isDirectory()) return false;
        static std::mutex cacheLock;
        static std::weak_ptr<Bank> cached;
        std::lock_guard<std::mutex> serial(cacheLock);
        auto bank=cached.lock();
        if (bank && bank->dir==dir && bank->stamp==dir.getChildFile("Bank.json").getLastModificationTime())
        {
            install(bank);
            return true;
        }
        bank=std::make_shared<Bank>();
        bank->dir=dir;
        bank->stamp=dir.getChildFile("Bank.json").getLastModificationTime();
        bank->count=dir.getChildFile("01 Trap/Punch").isDirectory()?8:1;
        if(bank->count==1 && dir.getChildFile("Bank.json").loadFileAsString().contains("\"voices\"")) return false;
        juce::WavAudioFormat wav;
        for(int i=0;i<10;++i)
        for(int v=0;v<bank->count;++v)
        {
            auto sub=dir.getChildFile(juce::String(i+1).paddedLeft('0',2)+" "+styles[i]);
            if (v>0) sub=sub.getChildFile(voicesByName[v]);
            for(int j=0;j<13;++j)
            {
                auto files=sub.findChildFiles(juce::File::findFiles,false,juce::String(keys[j]).paddedLeft('0',2)+" *.wav");
                if(files.size()!=1) return false;
                auto stream=files[0].createInputStream();
                if(!stream) return false;
                auto reader=std::unique_ptr<juce::AudioFormatReader>(wav.createReaderFor(stream.release(),true));
                if(!reader || std::abs(reader->sampleRate-48000.0)>.001 || reader->lengthInSamples<32
                   || reader->lengthInSamples>(j==12?300000:96000)) return false;
                auto& dest=bank->kits[(size_t)(8*i+v)][(size_t)j];
                dest.setSize(1,(int)reader->lengthInSamples);
                if(!reader->read(&dest,0,dest.getNumSamples(),0,true,false)) return false;
                auto& strip=bank->waves[(size_t)(8*i+v)][(size_t)j];
                for(int m=0;m<36;++m)
                {
                    int start=dest.getNumSamples()*m/36;
                    strip[(size_t)m]=std::sqrt(dest.getMagnitude(0,start,dest.getNumSamples()*(m+1)/36-start));
                }
            }
        }
        cached=bank;
        install(bank);
        return true;
    }

    bool audition(const juce::File& file, double tempo)
    {
        if(!ready || tempo<30 || tempo>360 || file.getSize()>4000000) return false;
        juce::FileInputStream stream(file);
        juce::MidiFile song;
        if(!stream.openedOk() || !song.readFrom(stream) || song.getTimeFormat()<=0) return false;
        const double seconds=60.0/(tempo*song.getTimeFormat());
        std::vector<Event> notes;
        for(int tr=0;tr<song.getNumTracks();++tr)
            for(auto* ev:*song.getTrack(tr))
            {
                const auto& m=ev->message;
                if(m.isNoteOnOrOff())
                    notes.push_back({m.getTimeStamp()*seconds,m.getNoteNumber(),m.isNoteOn()?int(m.getVelocity()):0,m.getChannel()!=10});
            }
        if(notes.empty()) return false;
        std::stable_sort(notes.begin(),notes.end(),[](auto& a,auto& b){return a.at<b.at;});
        const juce::SpinLock::ScopedLockType guard(lock);
        sequence.swap(notes);
        cursor=0;sampleTime=0;position=0;bar=1;previewBpm=tempo;
        duration=song.getLastTimestamp()*seconds;
        releaseAll();
        playing=true;
        return true;
    }
    void stop()
    {
        const juce::SpinLock::ScopedLockType guard(lock);
        playing=false;
        position=0;
        pads.store(0);
        bar=0;
        releaseAll();
    }
    void render(juce::AudioBuffer<float>& out,const juce::MidiBuffer& midi)
    {
        const juce::SpinLock::ScopedTryLockType guard(lock);
        if(!guard.isLocked() || !data || rate<=0) return;
        const auto choice=juce::jlimit(0,9,kit.load());
        const auto buttons=pads.exchange(0);
        const auto channelMode=mode.load();
        const float master=level.load();
        unsigned hits=0;
        for(int j=0;j<13;++j)
            if(buttons & (1u<<j)) note(choice,j==12?60:keys[j],110,j==12,hits);
        auto it=midi.begin();
        const auto end=midi.end();
        const auto samples=out.getNumSamples();
        const auto step=playing.load();
        for(int n=0;n<samples;++n)
        {
            while(it!=end && (*it).samplePosition<=n)
            {
                auto m=*it; ++it;
                if(m.numBytes<3) continue;
                auto type=m.data[0]&0xf0;
                const int channel=1+(m.data[0]&15);
                if(type==0xb0 && (m.data[1]==120 || m.data[1]==123)) releaseAll();
                if(type!=0x90 && type!=0x80) continue;
                if(channelMode==2 && channel!=1 && channel!=10) continue;
                note(choice,m.data[1],type==0x90?m.data[2]:0,channelMode==1||(channelMode==2&&channel==1),hits);
            }
            if(step)
            {
                while(cursor<sequence.size() && std::llround(sequence[cursor].at*rate)<=sampleTime)
                {
                    const auto& e=sequence[cursor++];
                    note(choice,e.pitch,e.velocity,e.bass,hits);
                }
                ++sampleTime;
            }
            float mix=0;
            for(auto& v:voices)
            {
                if(!v.source) continue;
                const int x=(int)v.index;
                if(x+1>=v.length) { v.source=nullptr; continue; }
                float val=v.source[x]+(float)(v.index-x)*(v.source[x+1]-v.source[x]);
                mix+=val*v.gain;
                v.index+=v.delta;
                if(v.fade>0 && (v.gain-=v.fade)<=0) v.source=nullptr;
            }
            if(std::abs(mix)>1.e-10f)
            {
                auto value=std::tanh(mix*master);
                for(int ch=0;ch<out.getNumChannels();++ch)
                    out.setSample(ch,n,juce::jlimit(-1.0f,1.0f,out.getSample(ch,n)+value));
            }
        }
        if(hits) meters.fetch_or(hits);
        if(step)
        {
            position=(double)sampleTime/rate*previewBpm/240.0;
            bar=1+(int)position.load();
            if((double)sampleTime>=duration*rate) {playing=false;bar=0;}
        }
    }
private:
    struct Bank {
        juce::File dir;
        juce::Time stamp;
        int count=1;
        std::array<std::array<juce::AudioBuffer<float>,13>,80> kits;
        std::array<std::array<std::array<float,36>,13>,80> waves{};
    };
    void install(std::shared_ptr<Bank> bank)
    {
        const juce::SpinLock::ScopedLockType guard(lock);
        data.swap(bank);
        voices={};
        layers=data->count;
        ready=true;
    }
    struct Event {double at; int pitch,velocity; bool bass;};
    struct Voice
    {
        const float* source=nullptr;
        int length=0, pad=0, pitch=0;
        double index=0, delta=0;
        float gain=0,fade=0;
    };
    void release(Voice& v) const { if(v.source && v.fade<=0) v.fade=v.gain/(float)(rate*.004); }
    void releaseAll() { for(auto& v:voices) release(v); }
    void note(int bank,int pitch,int velocity,bool bass,unsigned& hits)
    {
        int pad=12;
        if(!bass)
        {
            if(!velocity) return;
            pad=0;
            while(pad<12 && keys[pad]!=pitch) ++pad;
            if(pad==12) return;
        }
        for(auto& v:voices)
            if(v.source && ((bass && v.pad==12 && (velocity || v.pitch==pitch))
               || ((pad==3||pad==4) && (v.pad==3||v.pad==4)))) release(v);
        if(!velocity) return;
        hits|=1u<<pad;
        auto layer=juce::jlimit(0,data->count-1,sound[(size_t)pad].load());
        auto& sample=data->kits[(size_t)(8*bank+layer)][(size_t)pad];
        auto index=next;
        for(size_t j=0;j<voices.size();++j)
        {
            index=(next+j)%voices.size();
            if(!voices[index].source) break;
        }
        next=(index+1)%voices.size();
        static constexpr float weights[] {1,.76f,.53f,.36f,.42f,.52f,.67f,.65f,.62f,.42f,.52f,.34f,.76f};
        const auto velocityGain=std::pow((float)velocity/127.0f,1.46f)*weights[pad];
        const double speed=48000.0/rate*(bass?std::exp2((pitch-60)/12.0):1.);
        voices[index]={sample.getReadPointer(0),sample.getNumSamples(),pad,pitch,0,speed,velocityGain,0};
    }
    std::shared_ptr<Bank> data;
    juce::SpinLock lock;
    std::array<Voice,48> voices{};
    std::vector<Event> sequence;
    size_t cursor=0, next=0;
    double rate=44100, duration=0, previewBpm=120;
    juce::int64 sampleTime=0;
};
