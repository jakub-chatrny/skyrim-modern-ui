#pragma once

// Four equipment sets. One is active: it is, by definition, whatever the player
// is wearing right now. The other three are stored sets of form ids. Switching
// stores the current gear into the outgoing outfit and puts on the incoming one.
// An outfit that was never used starts as a copy of what is worn at that moment,
// so switching to it changes nothing until gear is changed.
//
// Stored in the SKSE co-save, so outfits belong to a save game. Their names
// belong to the character instead: they are kept in
// SkyrimModernUI_OutfitNames.json beside the SKSE logs, under the game's own
// character ID (the hex number in save file names), so every save of that
// character has them, older ones too. The co-save keeps a copy, used when the
// file has none for the character.
namespace Outfits
{
	inline constexpr std::size_t COUNT = 4;

	// Call once from SKSEPluginLoad. Registers the co-save callbacks.
	void Install();

	// Main thread only. Returns false for a bad index or the already-active outfit.
	bool Switch(std::size_t a_index);

	// The player's name for an outfit; empty gives back the default ("Outfit 2").
	// Cut to NAME_LENGTH characters. Main thread only.
	inline constexpr std::size_t NAME_LENGTH = 16;
	bool Rename(std::size_t a_index, std::string_view a_name);

	// `Outfits` in shared/schema/bridge.schema.json.
	nlohmann::json State();
}
