#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

OracleProcessor::OracleProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true))
{
    formats.registerBasicFormats();
    readAhead.startThread();
}

OracleProcessor::~OracleProcessor()
{
    transport.setSource (nullptr);
    readAhead.stopThread (2000);
}

bool OracleProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    auto out = l.getMainOutputChannelSet();
    return out == AudioChannelSet::stereo() || out == AudioChannelSet::mono();
}

void OracleProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    block = samplesPerBlock;
    transport.prepareToPlay (samplesPerBlock, sampleRate);
}

void OracleProcessor::releaseResources()
{
    transport.releaseResources();
}

void OracleProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals nd;
    midi.clear();
    buffer.clear();

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm())
                hostBpm = *bpm;

    if (transport.isPlaying())
    {
        AudioSourceChannelInfo info (&buffer, 0, buffer.getNumSamples());
        transport.getNextAudioBlock (info);
        buffer.applyGain (previewGain);
    }
}

bool OracleProcessor::playPreview (const File& mp3)
{
    stopPreview();
    if (! mp3.existsAsFile()) return false;
    auto* r = formats.createReaderFor (mp3);
    if (r == nullptr) return false;
    auto src = std::make_unique<AudioFormatReaderSource> (r, true);
    transport.setSource (src.get(), 32768, &readAhead, r->sampleRate, 2);
    reader = std::move (src);
    previewFile = mp3;
    transport.setPosition (0.0);
    transport.start();
    return true;
}

void OracleProcessor::stopPreview()
{
    transport.stop();
    transport.setSource (nullptr);
    reader.reset();
    previewFile = File();
}

void OracleProcessor::getStateInformation (MemoryBlock& dest)
{
    if (auto xml = ui.createXml())
        copyXmlToBinary (*xml, dest);
}

void OracleProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (auto t = ValueTree::fromXml (*xml); t.isValid())
            ui.copyPropertiesFrom (t, nullptr);
}

AudioProcessorEditor* OracleProcessor::createEditor()
{
    return new OracleEditor (*this);
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OracleProcessor();
}
