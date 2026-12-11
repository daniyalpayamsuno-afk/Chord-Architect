#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <random>
#include <string>

namespace chord
{
constexpr int maxSlots = 16;
constexpr int maxNotes = 5;
constexpr std::array<int, 4> lengths { 2, 4, 8, 16 };
constexpr std::array<const char*, 12> moods { "Joyful", "Hopeful", "Romantic", "Melancholic", "Nostalgic", "Dreamy",
    "Dark", "Dramatic", "Mysterious", "Peaceful", "Energetic", "Suspenseful" };
constexpr std::array<const char*, 6> directions { "Resolve", "Ascend", "Descend", "Wander", "Cycle", "Unresolved" };
constexpr std::array<const char*, 12> keys { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
constexpr std::array<const char*, 10> modes { "Major", "Natural Minor", "Harmonic Minor", "Melodic Minor",
    "Dorian", "Phrygian", "Lydian", "Mixolydian", "Locrian", "Phrygian Dominant" };
constexpr std::array<const char*, 5> voicings { "Close", "Open", "Smooth", "Wide", "Root Position" };
constexpr std::array<std::array<int, 7>, 10> scales {{
    {{0,2,4,5,7,9,11}}, {{0,2,3,5,7,8,10}}, {{0,2,3,5,7,8,11}}, {{0,2,3,5,7,9,11}},
    {{0,2,3,5,7,9,10}}, {{0,1,3,5,7,8,10}}, {{0,2,4,6,7,9,11}}, {{0,2,4,5,7,9,10}},
    {{0,1,3,5,6,8,10}}, {{0,1,4,5,7,8,10}}
}};

struct Settings
{
    int mood = 3, tension = 35, direction = 0, key = 9, scale = 1, length = 1, complexity = 40, voicing = 2;
};

struct Slot
{
    int root = 9, degree = 0, beats = 4, noteCount = 0, inversion = 0;
    std::array<int, maxNotes> notes {};
    bool locked = false;
};

struct Progression
{
    Settings context;
    int count = 4;
    std::array<Slot, maxSlots> slots {};
    std::uint32_t seed = 0x52a7ab1u;
};

inline Settings clamp(Settings s)
{
    s.mood = std::clamp(s.mood, 0, 11); s.tension = std::clamp(s.tension, 0, 100);
    s.direction = std::clamp(s.direction, 0, 5); s.key = std::clamp(s.key, 0, 11); s.scale = std::clamp(s.scale, 0, 9);
    s.length = std::clamp(s.length, 0, 3); s.complexity = std::clamp(s.complexity, 0, 100); s.voicing = std::clamp(s.voicing, 0, 4);
    return s;
}

inline Progression initial()
{
    Progression p;
    p.slots[0] = { 9, 0, 4, 5, 0, {45,52,55,59,60}, true };
    p.slots[1] = { 5, 5, 4, 4, 0, {41,52,57,60,0}, false };
    p.slots[2] = { 4, 4, 4, 5, 0, {40,52,55,59,62}, false };
    p.slots[3] = { 9, 0, 4, 4, 0, {45,52,55,60,0}, false };
    return p;
}

inline int totalBeats(const Progression& p)
{
    int beats = 0;
    const int count = std::clamp(p.count, 0, maxSlots);
    for (int i = 0; i < count; ++i)
        beats += std::clamp(p.slots[static_cast<std::size_t>(i)].beats, 0, 16);
    return beats;
}

inline const char* pitchName(int note, int key)
{
    constexpr std::array<const char*, 12> sharp { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    constexpr std::array<const char*, 12> flat { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" };
    const bool usesFlats = key == 3 || key == 5 || key == 8 || key == 10;
    const int pitchClass = ((note % 12) + 12) % 12;
    return (usesFlats ? flat : sharp)[static_cast<std::size_t>(pitchClass)];
}

inline bool hasInterval(const Slot& slot, int interval)
{
    const int count = std::clamp(slot.noteCount, 0, maxNotes);
    const int root = ((slot.root % 12) + 12) % 12;
    const int target = ((interval % 12) + 12) % 12;
    for (int i = 0; i < count; ++i)
    {
        const int pitchClass = ((slot.notes[static_cast<std::size_t>(i)] % 12) + 12) % 12;
        if ((pitchClass - root + 12) % 12 == target)
            return true;
    }
    return false;
}

inline std::string symbol(const Slot& slot, int key)
{
    const auto has = [&](int i) { return hasInterval(slot, i); };
    std::string name = pitchName(slot.root, key);
    const bool minor = has(3) && !has(4);
    const bool diminished = minor && has(6) && !has(7);
    const bool augmented = has(4) && has(8) && !has(7);
    if (diminished)
        name += has(10) ? "m7b5" : has(9) ? "dim7" : "dim";
    else
    {
        if (minor) name += "m";
        if (augmented) name += "+";
        if (has(11)) name += has(2) ? "maj9" : "maj7";
        else if (has(10)) name += has(2) ? "9" : "7";
        else if (has(2)) name += "add9";
        if (!minor && !has(4) && has(5)) name += "sus4";
        if (has(1)) name += "(b9)";
        if (has(6) && !has(7)) name += "(b5)";
    }
    if (slot.noteCount > 0 && slot.notes[0] % 12 != slot.root)
        name += std::string("/") + pitchName(slot.notes[0], key);
    return name;
}

inline std::string notesText(const Slot& slot, int key)
{
    std::string result;
    const int count = std::clamp(slot.noteCount, 0, maxNotes);
    for (int i = 0; i < count; ++i)
    {
        const auto midi = slot.notes[static_cast<std::size_t>(i)];
        if (i != 0) result += ' ';
        result += pitchName(midi, key);
        result += std::to_string(midi / 12 - 1);
    }
    return result;
}

inline float estimate(const Slot& s)
{
    const int dissonance = (hasInterval(s, 1) ? 2 : 0) + (hasInterval(s, 6) ? 2 : 0)
        + (hasInterval(s, 10) ? 1 : 0) + (hasInterval(s, 11) ? 1 : 0);
    const int function = s.degree == 6 ? 4 : s.degree == 4 ? 3 : s.degree == 0 ? 0 : 1;
    return std::min(1.0f, (1.0f + static_cast<float>(dissonance + function)) / 9.0f);
}

inline Slot makeSlot(const Settings& rawSettings, int degree, std::mt19937& random, const Slot* previous)
{
    const auto settings = clamp(rawSettings);
    degree = ((degree % 7) + 7) % 7;
    Slot slot;
    slot.degree = degree;
    const auto& scale = scales[static_cast<std::size_t>(settings.scale)];
    const int pitch = settings.key + scale[static_cast<std::size_t>(degree)];
    slot.root = pitch % 12;
    const int base = 48 + slot.root;
    slot.noteCount = 3 + (static_cast<int>(random() % 100u) < settings.complexity ? 1 : 0);
    if (slot.noteCount == 4 && static_cast<int>(random() % 100u) < (settings.complexity + settings.tension) / 3)
        ++slot.noteCount;
    for (int i = 0; i < slot.noteCount; ++i)
    {
        const int offset = degree + 2 * i;
        slot.notes[static_cast<std::size_t>(i)] = base + scale[static_cast<std::size_t>(offset % 7)]
            + 12 * (offset / 7) - scale[static_cast<std::size_t>(degree)];
    }
    if (settings.voicing == 1 || settings.voicing == 3)
        slot.notes[0] -= 12;
    else if (settings.voicing == 2 && previous != nullptr)
    {
        const int delta = previous->notes[0] - slot.notes[0];
        if (delta <= -7)
            for (int i = 0; i < slot.noteCount; ++i)
                slot.notes[static_cast<std::size_t>(i)] -= 12;
        else if (delta >= 7)
            for (int i = 0; i < slot.noteCount; ++i)
                slot.notes[static_cast<std::size_t>(i)] += 12;
    }
    if (settings.voicing == 3)
        slot.notes[static_cast<std::size_t>(slot.noteCount - 1)] += 12;
    return slot;
}

inline bool generate(Progression& p, Settings settings, int selected = -1)
{
    settings = clamp(settings);
    if (p.count < 1 || p.count > maxSlots || selected < -1 || selected >= p.count
        || (selected >= 0 && p.slots[static_cast<std::size_t>(selected)].locked))
        return false;
    const int count = selected < 0 ? lengths[static_cast<std::size_t>(settings.length)] : p.count;
    for (int i = count; i < p.count; ++i)
        if (p.slots[static_cast<std::size_t>(i)].locked)
            return false;
    if (selected >= 0)
    {
        settings.key = p.context.key;
        settings.scale = p.context.scale;
    }
    std::mt19937 random(++p.seed);
    const int previousCount = p.count;
    for (int i = 0; i < count; ++i)
    {
        auto& slot = p.slots[static_cast<std::size_t>(i)];
        if ((i < previousCount && slot.locked) || (selected >= 0 && selected != i))
            continue;
        const auto* previous = i > 0 ? &p.slots[static_cast<std::size_t>(i - 1)] : nullptr;
        int degree = static_cast<int>((random() + static_cast<unsigned>(settings.mood)) % 7u);
        const unsigned bias = random() % 100u;
        if (bias >= static_cast<unsigned>(settings.tension))
        {
            constexpr int stable[] { 0, 3, 5, 0, 2, 5 };
            degree = stable[(settings.mood + i + static_cast<int>(random() % 6u)) % 6];
        }
        if (settings.direction == 0 && i == count - 1) degree = 0;
        if (settings.direction == 1 && previous) degree = (previous->degree + 1 + degree % 2) % 7;
        if (settings.direction == 2 && previous) degree = (previous->degree + 6 - degree % 2) % 7;
        if (settings.direction == 4 && i == count - 1) degree = p.slots[0].degree;
        if (settings.direction == 5 && i == count - 1) degree = degree % 2 == 0 ? 4 : 6;
        const auto duration = i < previousCount ? slot.beats : 4;
        slot = makeSlot(settings, degree, random, previous);
        slot.beats = duration;
    }
    p.count = count;
    if (selected < 0)
        p.context = settings;
    return true;
}

inline bool invert(Slot& slot)
{
    if (slot.locked || slot.noteCount < 2 || slot.noteCount > maxNotes)
        return false;
    for (int i = 0; i < slot.noteCount; ++i)
        if (slot.notes[static_cast<std::size_t>(i)] < 0 || slot.notes[static_cast<std::size_t>(i)] > 127
            || (i > 0 && slot.notes[static_cast<std::size_t>(i)] <= slot.notes[static_cast<std::size_t>(i - 1)]))
            return false;
    int first = slot.notes[0];
    const int last = slot.notes[static_cast<std::size_t>(slot.noteCount - 1)];
    while (first <= last) first += 12;
    if (first > 96)
        return false;
    for (int i = 1; i < slot.noteCount; ++i)
        slot.notes[static_cast<std::size_t>(i - 1)] = slot.notes[static_cast<std::size_t>(i)];
    slot.notes[static_cast<std::size_t>(slot.noteCount - 1)] = first;
    slot.inversion = (slot.inversion + 1) % slot.noteCount;
    return true;
}
}
