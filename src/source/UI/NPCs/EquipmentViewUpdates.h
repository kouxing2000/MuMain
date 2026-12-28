#pragma once

#include <span>

// The equipment of another player, which the server sends as the answer to /look. Spans are borrowed for the call.
namespace UI::EquipmentView
{
// Opens the window, or empties the opened one, so that it shows the equipment of the player.
void Open(const wchar_t* name, int level);
// Puts an item at the place of its equipment slot (EQUIPMENT_...).
void InsertItem(int slot, std::span<const BYTE> itemPacket);
}
