#include "stdafx.h"

#include "UI/NPCs/EquipmentViewUpdates.h"

#include "UI/Core/WindowAccess.h"
#include "UI/Core/WindowSystem.h"
#include "UI/NPCs/NPCShop.h"

namespace UI::EquipmentView
{
void Open(const wchar_t* name, int level)
{
    // Closing first ends what the window showed before: a shop, or the equipment of somebody else.
    UI::Windows::Hide(mu::ui::window::INTERFACE_NPCSHOP);
    UI::Windows::Show(mu::ui::window::INTERFACE_NPCSHOP);
    g_pNPCShop->ShowEquipmentOf(name, level);
}

void InsertItem(int slot, std::span<const BYTE> itemPacket)
{
    g_pNPCShop->InsertEquippedItem(slot, itemPacket);
}
}
