#include "stdafx.h"
#include "GameLogic/Items/JewelTargets.h"

#include "GameLogic/Items/CSItemOption.h"
#include "GameLogic/Items/ItemOptions.h"
#include "Network/Server/SocketSystem.h"

namespace
{
constexpr BYTE AnyExcellentFlag = 0x3F;
} // namespace

bool GameLogic::Items::CanBecomeExcellent(const ITEM& item)
{
    return item.ExcellentFlags == 0 && item.AncientDiscriminator == 0 && !g_SocketItemMgr.IsSocketItem(&item) &&
           HasExcellentOptions(item.Type, AnyExcellentFlag);
}

bool GameLogic::Items::CanBecomeAncient(const ITEM& item)
{
    // An item which belongs to a set already can change to another one.
    const int currentSets = item.AncientDiscriminator == 0 ? 0 : 1;
    return item.ExcellentFlags == 0 && !g_SocketItemMgr.IsSocketItem(&item) &&
           g_csItemOption.CountPossibleSets(item.Type) > currentSets;
}

bool GameLogic::Items::CanRerollExcellentOptions(const ITEM& item)
{
    return HasExcellentOptions(item);
}
