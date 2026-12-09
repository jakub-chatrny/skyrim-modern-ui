#pragma once

// Levelling up from the screen instead of the game's skills menu.
//
// The game only levels up inside its skills menu (StatsMenu), and only once
// the player picks Health, Magicka or Stamina in its LevelUp menu. This does
// the same steps, in the same order, with the game's own functions where they
// matter (disassembly of SkyrimSE.exe 1.7.104; Address Library IDs are AE):
//   1. PlayerSkills "raise level" (41566): checks the XP, adds one level,
//      counts it in the game's statistics and sends LevelIncrease::Event;
//   2. one perk point (what StatsMenu's own call, 52538, does outside beast form);
//   3. +iAVDhmsLevelUp to the chosen attribute's base value; Stamina also
//      +fLevelUpCarryWeightMod carry weight (ConfirmLevelUpAttributeCallback, 51917);
//   4. PlayerSkills::AdvanceLevel(false) (41567): takes the threshold off the
//      XP and works out the next one.
// Step 1 has no known SE (1.5.97) ID, so this is AE only; on SE the page
// sends players to the game's skills menu.
namespace LevelUp
{
	// { pending, supported, nextLevel, gain, carryGain, health, magicka, stamina }:
	// pending when the XP covers the next level.
	nlohmann::json Build();

	// a_attribute: "health", "magicka" or "stamina". False when no level-up is
	// waiting or it could not be done.
	bool Apply(std::string_view a_attribute);
}
