#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

OracleProcessor::OracleProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true))
{
    formats.registerBasicFormats();
    readAhead.startThread();
    auto stored = library->settings().getValue("kits");
    if (stored.isNotEmpty()) sampler.load(File(stored));
    if (!sampler.ready && library->getRoot().isDirectory()) loadKits(library->getRoot());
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
    sampler.prepare(sampleRate);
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

    buffer.clear();

    OracleSampler::Clock clock;
    if (auto* ph = getPlayHead(); ph && wrapperType!=wrapperType_Standalone)
        if (auto pos = ph->getPosition())
        {
            if (const auto bpm=pos->getBpm(); bpm && std::isfinite(*bpm) && *bpm>0 && *bpm<=2000)
                clock.bpm=*bpm;
            clock.rolling=pos->getIsPlaying();
            if (const auto sig=pos->getTimeSignature(); sig && sig->numerator>0 && sig->denominator>0)
                clock.beatsPerBar=4.0*sig->numerator/sig->denominator;
            if (const auto ppq=pos->getPpqPosition(); ppq && std::isfinite(*ppq))
            {
                clock.hasGrid=true;
                clock.ppq=*ppq;
                clock.downbeat=std::floor(*ppq/clock.beatsPerBar)*clock.beatsPerBar;
                if (const auto last=pos->getPpqPositionOfLastBarStart(); last && std::isfinite(*last)
                    && *last<=*ppq+1.e-8 && *ppq-*last<clock.beatsPerBar)
                    clock.downbeat=*last;
            }
        }
    hostBpm=clock.bpm;
    hasGrid=clock.hasGrid;
    hostRolling=clock.rolling;

    if (transport.isPlaying())
    {
        AudioSourceChannelInfo info (&buffer, 0, buffer.getNumSamples());
        transport.getNextAudioBlock (info);
        buffer.applyGain (previewGain);
    }
    sampler.render(buffer,midi,clock);
    const float energy=buffer.getNumSamples()>0 ? buffer.getMagnitude(0,buffer.getNumSamples()) : 0.f;
    if (energy>sampler.peak.load()) sampler.peak=energy;
    midi.clear();
}

bool OracleProcessor::loadKits(const File& path)
{
    if (!sampler.load(path)) return false;
    library->settings().setValue("kits", path.getFullPathName());
    return true;
}

bool OracleProcessor::playPreview (const File& mp3)
{
    sampler.stop();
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
    auto state=ui.createCopy();
    state.setProperty("syncDaw",sampler.followHost.load(),nullptr);
    for (int pad=0;pad<13;++pad)
        state.setProperty(Identifier("voice"+String(pad)),sampler.sound[(size_t)pad].load(),nullptr);
    state.setProperty("kit",sampler.kit.load(),nullptr);
    state.setProperty("mode",sampler.mode.load(),nullptr);
    state.setProperty("volume",sampler.level.load(),nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void OracleProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (auto t = ValueTree::fromXml (*xml); t.isValid())
        {
            for (int pad=0;pad<13;++pad)
                sampler.sound[(size_t)pad]=jlimit(0,7,(int)t.getProperty(Identifier("voice"+String(pad)),0));
            sampler.followHost=(bool)t.getProperty("syncDaw",true);
            sampler.kit=jlimit(0,9,(int)t.getProperty("kit",0));
            sampler.mode=jlimit(0,2,(int)t.getProperty("mode",0));
            sampler.level=jlimit(0.f,1.f,(float)t.getProperty("volume",.78f));
            ui.copyPropertiesFrom (t, nullptr);
        }
}

AudioProcessorEditor* OracleProcessor::createEditor()
{
    return new OracleEditor (*this);
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OracleProcessor();
}
