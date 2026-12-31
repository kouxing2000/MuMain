#pragma once

typedef struct tagITEM ITEM;

namespace GameLogic::Items
{
    // Bless and Soul raise an item's level only below these.
    inline constexpr int BlessMaxTargetLevel = 6;
    inline constexpr int SoulMaxTargetLevel = 15;

    // Life raises the additional option only below this level, which is +28 (shields: +35).
    inline constexpr int LifeMaxOptionLevel = 7;

    // Whether the Jewel of Life adds the additional option to the item or raises it: a weapon, a piece of armor or a wing
    // whose option is below its highest level. The server decides the same.
    bool CanUseJewelOfLife(const ITEM& item);

    // Whether the Jewel of Elevation makes the item excellent: an item which can have excellent
    // options, but has none, and is neither ancient nor has sockets. The server decides the same.
    bool CanBecomeExcellent(const ITEM& item);

    // Whether the Jewel of Ancients makes the item a part of an ancient set, or of another one than now: an item which has
    // a set to change to, and is neither excellent nor has sockets. The server decides the same.
    bool CanBecomeAncient(const ITEM& item);

    // Whether the bonus which the item has on its own, as a part of an ancient set, has a higher level than now.
    bool CanRaiseAncientBonus(const ITEM& item);

    // Whether the Jewel of Extension has an effect on the item: it replaces the excellent options of one which has some,
    // or raises the own bonus of a part of an ancient set to its highest level. The server decides the same.
    bool CanUseJewelOfExtension(const ITEM& item);
}
