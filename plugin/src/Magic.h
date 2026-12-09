#pragma once

// The Magic tab: every spell the player knows or could learn from a tome,
// by school, tier and line; powers; shouts. Main thread only.
namespace Magic
{
	// As `Spellbook` in shared/schema/bridge.schema.json.
	[[nodiscard]] nlohmann::json Build();

	// A spell into "left" or "right" hand; a power or shout into "voice".
	bool Equip(RE::FormID a_formID, std::string_view a_where);

	// The game's own magic favourite mark.
	bool ToggleFavorite(RE::FormID a_formID);
}
