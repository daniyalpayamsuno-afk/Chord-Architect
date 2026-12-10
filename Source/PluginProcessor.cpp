#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <limits>

namespace
{
std::uint64_t pack(const chord::Slot& slot)
{
    auto word = static_cast<std::uint64_t>(slot.noteCount)
        | (static_cast<std::uint64_t>(slot.beats) << 3);
    for (int i = 0; i < slot.noteCount; ++i)
        word |= static_cast<std::uint64_t>(slot.notes[static_cast<std::size_t>(i)]) << (9 + i * 7);
    return word;
}

int beatsOf(std::uint64_t word) { return static_cast<int>((word >> 3) & 63u); }
int countOf(std::uint64_t word) { return static_cast<int>(word & 7u); }
int noteOf(std::uint64_t word, int index) { return static_cast<int>((word >> (9 + index * 7)) & 127u); }

struct PresetFamily { const char* name; int mood, key, scale, direction, tension, complexity; };
constexpr std::array<PresetFamily, 10> families {{
    {"MIDNIGHT RESOLVE",3,9,1,0,48,65}, {"SUNLIT POP",0,0,0,0,18,24},
    {"VELVET SOUL",2,3,4,2,45,79}, {"AFTER HOURS TRAP",6,5,1,4,52,30},
    {"TIDAL HOUSE",10,2,4,4,27,42}, {"FROSTED AMBIENT",5,6,6,3,33,60},
    {"CINEMA RISE",7,4,2,1,72,65}, {"OPEN ENDING",11,7,5,5,68,56},
    {"HOMEWARD BALLAD",9,10,0,2,20,36}, {"MODAL PASSAGE",8,1,9,3,67,58}
}};
}

ChordArchitectProcessor::ChordArchitectProcessor()
#if !JucePlugin_IsMidiEffect
    : AudioProcessor(BusesProperties().withOutput("Audition", juce::AudioChannelSet::stereo(), true))
#endif
{
    publish();
}

bool ChordArchitectProcessor::isBusesLayoutSupported(const BusesLayout& layout) const
{
#if JucePlugin_IsMidiEffect
    return layout.inputBuses.isEmpty() && layout.outputBuses.isEmpty();
#else
    const auto output = layout.getMainOutputChannelSet();
    return output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo();
#endif
}

void ChordArchitectProcessor::prepareToPlay(double rate, int)
{
    sampleRateHz = rate > 0.0 ? rate : 44100.0;
    localBeat = 0.0;
    activeSlot = -1;
    soundingCount = 0;
    followedHost = false;
}

void ChordArchitectProcessor::releaseResources()
{
    stop();
    activeSlot = -1;
    soundingCount = 0;
}

void ChordArchitectProcessor::publish()
{
    publishedSequence.fetch_add(1);
    for (int i = 0; i < session.progression.count; ++i)
        publishedSlots[static_cast<std::size_t>(i)].store(pack(session.progression.slots[static_cast<std::size_t>(i)]));
    publishedCount.store(session.progression.count);
    publishedSequence.fetch_add(1);
}

bool ChordArchitectProcessor::readSnapshot()
{
    const auto first = publishedSequence.load();
    if (first == audioRevision || (first & 1u) != 0)
        return false;
    PackedSlots data {};
    const int count = publishedCount.load();
    for (int i = 0; i < count; ++i)
        data[static_cast<std::size_t>(i)] = publishedSlots[static_cast<std::size_t>(i)].load();
    if (first != publishedSequence.load())
        return false;
    audioSlots = data;
    audioCount = count;
    audioRevision = first;
    return true;
}

void ChordArchitectProcessor::changeNoteState(int next, juce::MidiBuffer& midi, int offset)
{
    for (int i = 0; i < soundingCount; ++i)
        midi.addEvent(juce::MidiMessage::noteOff(1, sounding[static_cast<std::size_t>(i)]), offset);
    soundingCount = 0;
    activeSlot = next;
    playingSlot.store(next);
    envelope = 0.0;
    if (next < 0)
        return;
    const auto word = audioSlots[static_cast<std::size_t>(next)];
    soundingCount = countOf(word);
    for (int i = 0; i < soundingCount; ++i)
    {
        const auto index = static_cast<std::size_t>(i);
        const int pitch = noteOf(word, i);
        sounding[index] = pitch;
        phases[index] = 0.0;
        phaseSteps[index] = juce::MathConstants<double>::twoPi * juce::MidiMessage::getMidiNoteInHertz(pitch) / sampleRateHz;
        midi.addEvent(juce::MidiMessage::noteOn(1, pitch, static_cast<juce::uint8>(85)), offset);
    }
}

void ChordArchitectProcessor::renderAudition(juce::AudioBuffer<float>& audio, int offset, int count)
{
#if JucePlugin_IsMidiEffect
    juce::ignoreUnused(audio, offset, count);
#else
    if (soundingCount == 0)
        return;
    for (int sample = offset; sample < offset + count; ++sample)
    {
        double value = 0.0;
        envelope = std::min(1.0, envelope + 1.0 / (0.008 * sampleRateHz));
        for (int voice = 0; voice < soundingCount; ++voice)
        {
            const auto v = static_cast<std::size_t>(voice);
            value += std::sin(phases[v]);
            phases[v] += phaseSteps[v];
            if (phases[v] > juce::MathConstants<double>::twoPi)
                phases[v] -= juce::MathConstants<double>::twoPi;
        }
        for (int channel = 0; channel < audio.getNumChannels(); ++channel)
            audio.setSample(channel, sample, static_cast<float>(value * envelope * 0.13 / soundingCount));
    }
#endif
}

void ChordArchitectProcessor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    audio.clear();
    const int size = audio.getNumSamples();
    if (size == 0)
        return;
    const bool revisionChanged = readSnapshot();
    const auto request = playRequest.load();
    const auto sequence = transportSequence.load();
    const bool commandChanged = sequence != audioTransport;
    if (revisionChanged || commandChanged || request == 0)
        if (activeSlot >= 0)
            changeNoteState(-1, midi, 0);
    if (commandChanged)
    {
        audioTransport = sequence;
        localBeat = 0.0;
        followedHost = false;
    }
    if (request == 0 || audioCount == 0)
        return;

    double tempo = 120.0, hostBeat = 0.0;
    bool hostPlaying = false;
    if (auto* playHead = getPlayHead())
        if (const auto position = playHead->getPosition())
        {
            if (const auto bpm = position->getBpm())
                if (std::isfinite(*bpm) && *bpm > 0.0) tempo = juce::jlimit(10.0, 1000.0, *bpm);
            if (const auto ppq = position->getPpqPosition())
                if (std::isfinite(*ppq) && position->getIsPlaying()) { hostBeat = *ppq; hostPlaying = true; }
        }
    if (request == 1 && followedHost && !hostPlaying)
    {
        playRequest.store(0);
        changeNoteState(-1, midi, 0);
        followedHost = false;
        return;
    }
    double starts[chord::maxSlots + 1] {};
    for (int i = 0; i < audioCount; ++i)
        starts[i + 1] = starts[i] + beatsOf(audioSlots[static_cast<std::size_t>(i)]);
    const double beatsPerSample = tempo / (60.0 * sampleRateHz);
    const double span = starts[audioCount];
    if (request == 1 && hostPlaying)
    {
        double next = std::fmod(hostBeat, span);
        if (next < 0.0) next += span;
        if (followedHost && std::abs(next - localBeat) > beatsPerSample * 3 && activeSlot >= 0)
            changeNoteState(-1, midi, 0);
        localBeat = next;
        followedHost = true;
    }
    const int auditionSlot = request > 1 ? juce::jlimit(0, audioCount - 1, request - 2) : -1;
    int offset = 0;
    while (offset < size)
    {
        if (auditionSlot >= 0 && localBeat >= starts[auditionSlot + 1] - starts[auditionSlot])
        {
            playRequest.store(0);
            changeNoteState(-1, midi, offset);
            break;
        }
        if (auditionSlot < 0 && localBeat >= span)
        {
            if (activeSlot >= 0)
                changeNoteState(-1, midi, offset);
            localBeat = std::fmod(localBeat, span);
        }
        int slot = auditionSlot;
        if (slot < 0)
            slot = static_cast<int>(std::upper_bound(starts, starts + audioCount, localBeat) - starts) - 1;
        if (slot != activeSlot)
            changeNoteState(slot, midi, offset);
        const double end = auditionSlot >= 0 ? starts[slot + 1] - starts[slot] : starts[slot + 1];
        const auto remaining = static_cast<double>(size - offset);
        const int frames = static_cast<int>(std::clamp(std::ceil((end - localBeat) / beatsPerSample), 1.0, remaining));
        renderAudition(audio, offset, frames);
        offset += frames;
        localBeat += frames * beatsPerSample;
    }
}

ChordArchitectProcessor::Session ChordArchitectProcessor::getSession() const
{
    const std::lock_guard<std::mutex> lock(sessionMutex);
    return session;
}

void ChordArchitectProcessor::remember()
{
    if (undoStack.size() == 32)
        undoStack.erase(undoStack.begin());
    undoStack.push_back(session);
    redoStack.clear();
}

void ChordArchitectProcessor::setPending(chord::Settings pending)
{
    const std::lock_guard<std::mutex> lock(sessionMutex);
    session.pending = chord::clamp(pending);
}

void ChordArchitectProcessor::select(int slot)
{
    const std::lock_guard<std::mutex> lock(sessionMutex);
    session.selected = std::clamp(slot, 0, session.progression.count - 1);
}

bool ChordArchitectProcessor::generate(bool selectedOnly)
{
    const std::lock_guard<std::mutex> lock(sessionMutex);
    auto next = session.progression;
    if (!chord::generate(next, session.pending, selectedOnly ? session.selected : -1))
        return false;
    remember();
    session.progression = next;
    session.selected = std::min(session.selected, next.count - 1);
    publish();
    return true;
}

void ChordArchitectProcessor::toggleLock(int index)
{
    const std::lock_guard<std::mutex> lock(sessionMutex);
    if (index < 0 || index >= session.progression.count)
        return;
    remember();
    auto& slot = session.progression.slots[static_cast<std::size_t>(index)];
    slot.locked = !slot.locked;
}

void ChordArchitectProcessor::editSlot(int index, bool inversion, int beats)
{
    const std::lock_guard<std::mutex> lock(sessionMutex);
    if (index < 0 || index >= session.progression.count)
        return;
    auto slot = session.progression.slots[static_cast<std::size_t>(index)];
    if (slot.locked || (inversion && !chord::invert(slot)))
        return;
    if (beats > 0)
        slot.beats = std::clamp(beats, 1, 16);
    remember();
    session.progression.slots[static_cast<std::size_t>(index)] = slot;
    publish();
}

void ChordArchitectProcessor::undo()
{
    const std::lock_guard<std::mutex> lock(sessionMutex);
    if (undoStack.empty()) return;
    redoStack.push_back(session);
    session = undoStack.back();
    undoStack.pop_back();
    publish();
}

void ChordArchitectProcessor::redo()
{
    const std::lock_guard<std::mutex> lock(sessionMutex);
    if (redoStack.empty()) return;
    undoStack.push_back(session);
    session = redoStack.back();
    redoStack.pop_back();
    publish();
}

juce::String ChordArchitectProcessor::presetName(int index)
{
    index = juce::jlimit(0, presetCount() - 1, index);
    constexpr std::array<const char*, 5> endings { "", " / CLOSE", " / OPEN", " / WIDE", " / ROOT" };
    return juce::String(families[static_cast<std::size_t>(index / 5)].name) + endings[static_cast<std::size_t>(index % 5)];
}

void ChordArchitectProcessor::setPreset(int index)
{
    const std::lock_guard<std::mutex> lock(sessionMutex);
    session.preset = juce::jlimit(0, presetCount() - 1, index);
    const auto& family = families[static_cast<std::size_t>(session.preset / 5)];
    constexpr int voicingOrder[] { 2, 0, 1, 3, 4 };
    constexpr int lengthOrder[] { 1, 1, 2, 2, 0 };
    const auto variant = static_cast<std::size_t>(session.preset % 5);
    session.pending = chord::clamp({family.mood, family.tension + static_cast<int>(variant) * 3,
        family.direction, family.key, family.scale, lengthOrder[variant], family.complexity, voicingOrder[variant]});
}

void ChordArchitectProcessor::play(int slot)
{
    playRequest.store(slot < 0 ? 1 : std::clamp(slot, 0, chord::maxSlots - 1) + 2);
    transportSequence.fetch_add(1);
}

void ChordArchitectProcessor::stop()
{
    playRequest.store(0);
    transportSequence.fetch_add(1);
}

bool ChordArchitectProcessor::exportMidi(const juce::File& path) const
{
    return exportMidi(path, getSession().progression);
}

bool ChordArchitectProcessor::exportMidi(const juce::File& path, const chord::Progression& progression)
{
    juce::MidiMessageSequence events;
    auto meter = juce::MidiMessage::timeSignatureMetaEvent(4, 4);
    auto tempo = juce::MidiMessage::tempoMetaEvent(500000);
    events.addEvent(meter);
    events.addEvent(tempo);
    double start = 0.0;
    constexpr int ticks = 960;
    for (int i = 0; i < progression.count; ++i)
    {
        const auto& slot = progression.slots[static_cast<std::size_t>(i)];
        const double end = start + ticks * slot.beats;
        for (int noteIndex = 0; noteIndex < slot.noteCount; ++noteIndex)
        {
            const int pitch = slot.notes[static_cast<std::size_t>(noteIndex)];
            auto on = juce::MidiMessage::noteOn(1, pitch, static_cast<juce::uint8>(85));
            auto off = juce::MidiMessage::noteOff(1, pitch);
            on.setTimeStamp(start); off.setTimeStamp(end);
            events.addEvent(on);
            events.addEvent(off);
        }
        start = end;
    }
    auto endOfTrack = juce::MidiMessage::endOfTrack();
    endOfTrack.setTimeStamp(start);
    events.addEvent(endOfTrack);
    events.sort();
    juce::MidiFile file;
    file.setTicksPerQuarterNote(ticks);
    file.addTrack(events);
    juce::TemporaryFile staged(path);
    if (auto stream = staged.getFile().createOutputStream())
    {
        const bool ok = file.writeTo(*stream, 0);
        stream->flush();
        const bool streamOk = stream->getStatus().wasOk();
        stream.reset();
        return ok && streamOk && staged.overwriteTargetFileWithTemporary();
    }
    return false;
}

juce::ValueTree ChordArchitectProcessor::encodeSettings(const juce::Identifier& type, const chord::Settings& s)
{
    juce::ValueTree tree(type);
    tree.setProperty("mood", s.mood, nullptr); tree.setProperty("tension", s.tension, nullptr);
    tree.setProperty("direction", s.direction, nullptr); tree.setProperty("key_root", s.key, nullptr);
    tree.setProperty("scale_mode", s.scale, nullptr); tree.setProperty("progression_len", s.length, nullptr);
    tree.setProperty("complexity", s.complexity, nullptr); tree.setProperty("voicing", s.voicing, nullptr);
    return tree;
}

chord::Settings ChordArchitectProcessor::decodeSettings(const juce::ValueTree& tree)
{
    auto s = chord::Settings {};
    const auto get = [&](const char* name, int fallback) { return static_cast<int>(tree.getProperty(name, fallback)); };
    s = {get("mood", s.mood), get("tension", s.tension), get("direction", s.direction), get("key_root", s.key),
        get("scale_mode", s.scale), get("progression_len", s.length), get("complexity", s.complexity), get("voicing", s.voicing)};
    return chord::clamp(s);
}

void ChordArchitectProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    const auto current = getSession();
    juce::ValueTree tree("ChordArchitect");
    tree.setProperty("version", 1, nullptr);
    tree.setProperty("seed", static_cast<juce::int64>(current.progression.seed), nullptr);
    tree.setProperty("selected", current.selected, nullptr);
    tree.setProperty("preset", current.preset, nullptr);
    tree.appendChild(encodeSettings("Pending", current.pending), nullptr);
    tree.appendChild(encodeSettings("Context", current.progression.context), nullptr);
    juce::ValueTree slots("Slots");
    for (int i = 0; i < current.progression.count; ++i)
    {
        const auto& slot = current.progression.slots[static_cast<std::size_t>(i)];
        juce::ValueTree node("Slot");
        node.setProperty("id", i + 1, nullptr); node.setProperty("root", slot.root, nullptr);
        node.setProperty("degree", slot.degree, nullptr); node.setProperty("beats", slot.beats, nullptr);
        node.setProperty("inversion", slot.inversion, nullptr); node.setProperty("locked", slot.locked, nullptr);
        for (int n = 0; n < slot.noteCount; ++n)
        {
            juce::ValueTree note("Note");
            note.setProperty("pitch", slot.notes[static_cast<std::size_t>(n)], nullptr);
            node.appendChild(note, nullptr);
        }
        slots.appendChild(node, nullptr);
    }
    tree.appendChild(slots, nullptr);
    if (const auto xml = tree.createXml())
        copyXmlToBinary(*xml, destination);
}

void ChordArchitectProcessor::setStateInformation(const void* data, int bytes)
{
    restoreState(data, bytes);
}

bool ChordArchitectProcessor::restoreState(const void* data, int bytes)
{
    const auto xml = getXmlFromBinary(data, bytes);
    if (!xml || !xml->hasTagName("ChordArchitect"))
        return false;
    const auto tree = juce::ValueTree::fromXml(*xml);
    const auto slots = tree.getChildWithName("Slots");
    const int count = slots.getNumChildren();
    if (static_cast<int>(tree.getProperty("version")) != 1
        || std::find(chord::lengths.begin(), chord::lengths.end(), count) == chord::lengths.end())
        return false;
    Session restored;
    restored.pending = decodeSettings(tree.getChildWithName("Pending"));
    restored.progression.context = decodeSettings(tree.getChildWithName("Context"));
    restored.progression.count = count;
    restored.progression.seed = static_cast<std::uint32_t>(static_cast<juce::int64>(tree.getProperty("seed", 0)));
    restored.selected = juce::jlimit(0, count - 1, static_cast<int>(tree.getProperty("selected", 0)));
    restored.preset = juce::jlimit(0, presetCount() - 1, static_cast<int>(tree.getProperty("preset", 0)));
    for (int i = 0; i < count; ++i)
    {
        const auto node = slots.getChild(i);
        auto& slot = restored.progression.slots[static_cast<std::size_t>(i)];
        slot.root = static_cast<int>(node.getProperty("root", -1));
        slot.degree = static_cast<int>(node.getProperty("degree", -1));
        slot.beats = static_cast<int>(node.getProperty("beats", 0));
        slot.inversion = static_cast<int>(node.getProperty("inversion", 0));
        slot.locked = static_cast<bool>(node.getProperty("locked", false));
        slot.noteCount = node.getNumChildren();
        if (!node.hasType("Slot") || slot.root < 0 || slot.root > 11 || slot.degree < 0 || slot.degree > 6
            || slot.beats < 1 || slot.beats > 16 || slot.noteCount < 1 || slot.noteCount > chord::maxNotes
            || slot.inversion < 0 || slot.inversion >= slot.noteCount)
            return false;
        for (int n = 0; n < slot.noteCount; ++n)
        {
            const auto note = node.getChild(n);
            const int pitch = static_cast<int>(note.getProperty("pitch", -1));
            if (!note.hasType("Note") || pitch < 0 || pitch > 127
                || (n > 0 && pitch <= slot.notes[static_cast<std::size_t>(n - 1)]))
                return false;
            slot.notes[static_cast<std::size_t>(n)] = pitch;
        }
    }
    const std::lock_guard<std::mutex> lock(sessionMutex);
    stop();
    session = restored;
    undoStack.clear();
    redoStack.clear();
    publish();
    return true;
}

juce::AudioProcessorEditor* ChordArchitectProcessor::createEditor()
{
    return new ChordArchitectEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ChordArchitectProcessor();
}
