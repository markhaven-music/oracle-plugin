#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include "BeatLibrary.h"
#include "Sampler.h"

class OracleProcessor : public juce::AudioProcessor
{
public:
    OracleProcessor();
    ~OracleProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "ORACLE"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    OracleSampler sampler;
    bool loadKits(const juce::File& path);
    // the MP3 preview of a beat, played through the plugin's output
    bool playPreview (const juce::File& mp3);
    void stopPreview();
    bool isPreviewing() const { return transport.isPlaying(); }
    juce::File currentPreview() const { return previewFile; }
    float previewGain = 0.8f;

    std::atomic<bool> hasGrid{false}, hostRolling{false};
    double getHostBpm() const { return hostBpm.load(); }

    juce::ValueTree ui { "ORACLE" };      // what the window shows: speed, feelings, style, selected beat
    juce::SharedResourcePointer<BeatLibrary> library;

private:
    juce::AudioFormatManager formats;
    juce::TimeSliceThread readAhead { "ORACLE preview" };
    juce::AudioTransportSource transport;
    std::unique_ptr<juce::AudioFormatReaderSource> reader;
    juce::File previewFile;
    std::atomic<double> hostBpm { 0.0 };
    double sr = 44100.0;
    int block = 512;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OracleProcessor)
};
