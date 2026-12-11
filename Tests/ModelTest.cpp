#include "Composition.h"
#include <cstdlib>
#include <iostream>

static void check(bool result)
{
    if (!result)
    {
        std::cerr << "Composition model check failed\n";
        std::exit(1);
    }
}

int main()
{
    auto p = chord::initial();
    check(chord::symbol(p.slots[0], 9) == "Am9");
    check(chord::symbol(p.slots[1], 9) == "Fmaj7");
    check(chord::symbol(p.slots[2], 9) == "Em7");
    check(chord::symbol(p.slots[3], 9) == "Am7");
    const auto locked = p.slots[0].notes;
    check(!chord::generate(p, {}, 0));
    check(!chord::invert(p.slots[0]));
    check(chord::invert(p.slots[1]));
    check(chord::symbol(p.slots[1], 9) == "Fmaj7/E");
    chord::Settings settings;
    settings.length = 3;
    settings.complexity = 100;
    auto copy = p;
    check(chord::generate(p, settings));
    check(chord::generate(copy, settings));
    check(p.count == 16 && chord::totalBeats(p) == 64);
    check(p.slots[0].notes == locked);
    for (int i = 0; i < p.count; ++i)
    {
        const auto& slot = p.slots[static_cast<std::size_t>(i)];
        check(slot.notes == copy.slots[static_cast<std::size_t>(i)].notes);
        check(slot.noteCount >= 3 && slot.noteCount <= 5);
        for (int n = 0; n < slot.noteCount; ++n)
            check(slot.notes[static_cast<std::size_t>(n)] >= 0 && slot.notes[static_cast<std::size_t>(n)] <= 127);
    }
    p.slots[15].locked = true;
    settings.length = 0;
    check(!chord::generate(p, settings) && p.count == 16);

    check(std::string(chord::pitchName(-1, 0)) == "B");
    check(std::string(chord::pitchName(-1, 3)) == "B");
    check(std::string(chord::pitchName(1, 1)) == "C#");
    check(std::string(chord::pitchName(1, 3)) == "Db");
    auto invalidCount = chord::initial();
    invalidCount.count = chord::maxSlots + 1;
    check(!chord::generate(invalidCount, {}));
    check(chord::totalBeats(invalidCount) == 64);
    auto invalidSelection = chord::initial();
    check(!chord::generate(invalidSelection, {}, -2));
    auto invalidVoicing = chord::initial().slots[1];
    invalidVoicing.noteCount = chord::maxNotes + 1;
    check(!chord::invert(invalidVoicing));

    for (int mode = 0; mode < static_cast<int>(chord::modes.size()); ++mode)
    {
        chord::Settings varied;
        varied.key = mode;
        varied.scale = mode;
        varied.length = mode % static_cast<int>(chord::lengths.size());
        varied.complexity = 100;
        auto generated = chord::initial();
        check(chord::generate(generated, varied));
        check(generated.count == chord::lengths[static_cast<std::size_t>(varied.length)]);
        for (int i = 0; i < generated.count; ++i)
        {
            const auto& slot = generated.slots[static_cast<std::size_t>(i)];
            check(slot.degree >= 0 && slot.degree < 7);
            check(slot.root >= 0 && slot.root < 12);
            check(slot.noteCount >= 3 && slot.noteCount <= chord::maxNotes);
            for (int n = 0; n < slot.noteCount; ++n)
                check(slot.notes[static_cast<std::size_t>(n)] >= 0 && slot.notes[static_cast<std::size_t>(n)] <= 127);
        }
    }
    std::cout << "Composition model checks passed\n";
}
