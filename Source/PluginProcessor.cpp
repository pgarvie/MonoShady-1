#include "PluginProcessor.h"
#include "PluginEditor.h"

MonoShadyProcessor::MonoShadyProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MONOSHADY1", createParameterLayout())
{
    apvts.state.setProperty ("presetName", "Init", nullptr);
}

void MonoShadyProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
    hostBend = 0.0f;
}

bool MonoShadyProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

ms::Params MonoShadyProcessor::readParams() const
{
    ms::Params p;
    p.masterVolume = raw ("volume") / 10.0f;
    p.tune         = raw ("tune") / 3.0f;
    p.glide        = raw ("glide") / 10.0f;
    p.pitchWheel   = raw ("pitchWheel");
    p.modWheel     = raw ("modWheel");
    p.lfoRate      = raw ("lfoRate") / 10.0f;
    p.lfoWave      = (int) std::lround (raw ("lfoWave"));
    p.modOsc       = raw ("modOsc") > 0.5f;
    p.modVcf       = raw ("modVcf") > 0.5f;
    p.autoTrig     = raw ("autoTrig") > 0.5f;
    p.octave       = (int) std::lround (raw ("octave"));
    p.waveform     = (int) std::lround (raw ("waveform"));
    p.sync         = (int) std::lround (raw ("sync"));
    p.interval     = raw ("interval") / 10.0f;
    p.attack       = raw ("attack") / 10.0f;
    p.decay        = raw ("decay") / 10.0f;
    p.sustainIn    = (int) std::lround (raw ("sustain")) == 1;
    p.vcaMode      = (int) std::lround (raw ("vcaMode"));
    p.cutoff       = raw ("cutoff") / 10.0f;
    p.emphasis     = raw ("emphasis") / 10.0f;
    p.contourAmt   = raw ("contourAmt") / 10.0f;
    p.kbdTrack     = raw ("kbdTrack") / 10.0f;
    p.mixOsc1 = raw ("mixOsc1") / 10.0f; p.mixOsc2 = raw ("mixOsc2") / 10.0f; p.mixNoise = raw ("mixNoise") / 10.0f;
    p.ageYear = raw ("ageYear"); p.masterTuneCents = raw ("masterTune"); p.velocityAmount = raw ("velocity");
    auto& s = p.service;
    s.range1Hz = raw ("svRange1"); s.scale1 = raw ("svScale1"); s.hiEnd1 = raw ("svHiEnd1");
    s.range2Hz = raw ("svRange2"); s.scale2 = raw ("svScale2"); s.hiEnd2 = raw ("svHiEnd2");
    s.octaveTrim = raw ("svOctave"); s.kbdSpan = raw ("svKbdScale"); s.vcaBalance = raw ("svVca");
    return p;
}

int MonoShadyProcessor::mapNote (int n, bool fold)
{
    if (! fold) return n;
    while (n < ms::kLowNote) n += 12;
    while (n > ms::kHighNote) n -= 12;
    return n;
}

void MonoShadyProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    buffer.clear();
    keyboardState.processNextMidiBuffer (midi, 0, numSamples, true);

    const bool fold = (int) std::lround (raw ("outOfRange")) == 1;
    engine.setParams (readParams());

    std::vector<float>& scratch = scratchBuffer;
    if ((int) scratch.size() < numSamples) scratch.resize ((size_t) numSamples);
    int pos = 0;
    auto renderUpTo = [&] (int end)
    {
        end = juce::jlimit (pos, numSamples, end);
        if (end > pos) { engine.process (scratch.data() + pos, end - pos); pos = end; }
    };
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        renderUpTo (meta.samplePosition);
        if (m.isNoteOn())            engine.noteOn (mapNote (m.getNoteNumber(), fold), m.getVelocity());
        else if (m.isNoteOff())      engine.noteOff (mapNote (m.getNoteNumber(), fold));
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
        else if (m.isPitchWheel())   engine.setPitchBend ((float) (m.getPitchWheelValue() - 8192) / 8192.0f);
        else if (m.isController() && m.getControllerNumber() == 1) engine.setModWheel ((float) m.getControllerValue() / 127.0f);
    }
    renderUpTo (numSamples);

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        buffer.copyFrom (ch, 0, scratch.data(), numSamples);
    lfoLed.store (engine.lfoLed());
}

juce::AudioProcessorEditor* MonoShadyProcessor::createEditor() { return new MonoShadyEditor (*this); }

void MonoShadyProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}
void MonoShadyProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

// ------------------------------------------------------------------ presets
void MonoShadyProcessor::resetAllToDefault (bool includeOptionsAndService)
{
    for (const auto& s : pid::all())
    {
        const bool extra = pid::isService (s.id) || pid::isOption (s.id);
        if (extra && ! includeOptionsAndService) continue;
        if (auto* p = apvts.getParameter (s.id))
            p->setValueNotifyingHost (p->convertTo0to1 (s.def));
    }
}

void MonoShadyProcessor::loadFactoryPreset (int index)
{
    index = juce::jlimit (0, numFactoryPresets() - 1, index);
    resetAllToDefault (false);
    const auto& pr = factory::presets[index];
    for (size_t i = 0; i < pr.count; ++i)
        if (auto* p = apvts.getParameter (pr.values[i].id))
            p->setValueNotifyingHost (p->convertTo0to1 (pr.values[i].v));
    setCurrentPresetName (pr.name);
}

juce::File MonoShadyProcessor::userPresetDir() const
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("PLEXIS Labs").getChildFile ("MonoShady-1").getChildFile ("Presets");
}
juce::StringArray MonoShadyProcessor::userPresetNames() const
{
    juce::StringArray names;
    for (auto& f : userPresetDir().findChildFiles (juce::File::findFiles, false, "*.ms1preset")) names.add (f.getFileNameWithoutExtension());
    names.sort (true);
    return names;
}
bool MonoShadyProcessor::saveUserPreset (const juce::String& nameIn)
{
    const auto name = juce::File::createLegalFileName (nameIn.trim());
    if (name.isEmpty()) return false;
    auto dir = userPresetDir();
    if (! dir.createDirectory()) return false;
    auto state = apvts.copyState();
    state.setProperty ("presetName", name, nullptr);
    if (auto xml = state.createXml())
        if (xml->writeTo (dir.getChildFile (name + ".ms1preset")))
        { setCurrentPresetName (name); return true; }
    return false;
}
bool MonoShadyProcessor::loadUserPreset (const juce::String& name)
{
    auto f = userPresetDir().getChildFile (name + ".ms1preset");
    if (auto xml = juce::XmlDocument::parse (f))
        if (xml->hasTagName (apvts.state.getType()))
        { apvts.replaceState (juce::ValueTree::fromXml (*xml)); setCurrentPresetName (name); return true; }
    return false;
}

// Plugin entry point
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MonoShadyProcessor();
}
