#pragma once

#include "Equipment.h"

namespace Snapshot
{
	// Game state as JSON matching `Snapshot` in shared/schema/bridge.schema.json.
	// Main thread only.
	nlohmann::json Build();

	// The items that could go into a slot, as `ItemList` in the schema.
	nlohmann::json BuildItemList(Equipment::Slot a_slot);

	// Everything the player carries, for the Inventory tab, as `Inventory` in the schema.
	nlohmann::json BuildInventory();

	// An effect's text with <mag>, <dur>, <50> and <Global=...> filled in.
	std::string FillEffectText(std::string_view a_template, float a_magnitude, float a_duration);
}
