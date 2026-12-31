#include "stdafx.h"
#include "GameLogic/Items/JewelTargets.h"

#include "GameLogic/Items/CSItemOption.h"
#include "GameLogic/Items/ItemCategories.h"
#include "GameLogic/Items/ItemOptions.h"
#include "Network/Server/SocketSystem.h"

#include <optional>

namespace
{
constexpr BYTE AnyExcellentFlag = 0x3F;
} // namespace

bool GameLogic::Items::CanUseJewelOfLife(const ITEM& item)
{
    if (item.Type > ITEM_WINGS_OF_DARKNESS && !IsWingItem(&item))
    {
        return false;
    }
    return !IsLuckyItemType(item.Type) && LinksOptionType(item.Type, Data::Items::ItemOptionType::Option) &&
           item.OptionLevel < LifeMaxOptionLevel;
}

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

bool GameLogic::Items::CanRaiseAncientBonus(const ITEM& item)
{
    const std::optional<AncientBonus> bonus = FindAncientBonus(item);
    return bonus && bonus->option->value.isList &&
           bonus->option->value.levelType == Data::Items::ItemOptionLevelType::OptionLevel &&
           item.AncientBonusOption < bonus->option->value.values.size();
}

bool GameLogic::Items::CanUseJewelOfExtension(const ITEM& item)
{
    return HasExcellentOptions(item) || CanRaiseAncientBonus(item);
}
