#pragma once

typedef struct tagITEM ITEM;

namespace GameLogic::Items
{
    // Bless and Soul raise an item's level only below these.
    inline constexpr int BlessMaxTargetLevel = 6;
    inline constexpr int SoulMaxTargetLevel = 15;

    // Whether the Jewel of Elevation makes the item excellent: an item which can have excellent
    // options, but has none, and is neither ancient nor has sockets. The server decides the same.
    bool CanBecomeExcellent(const ITEM& item);

    // Whether the Jewel of Ancients makes the item a part of an ancient set, or of another one than now: an item which has
    // a set to change to, and is neither excellent nor has sockets. The server decides the same.
    bool CanBecomeAncient(const ITEM& item);

    // Whether the Jewel of Extension replaces the excellent options of the item: only one which has some.
    bool CanRerollExcellentOptions(const ITEM& item);
}
