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
    std::cout << "Composition model checks passed\n";
}
