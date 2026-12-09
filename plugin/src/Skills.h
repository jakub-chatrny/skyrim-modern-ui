#pragma once

// The Skills tab: the eighteen skills with their perk trees, as the game's
// own perk menu lays them out, and spending perk points. Main thread only.
namespace Skills
{
	// As `SkillTrees` in shared/schema/bridge.schema.json.
	[[nodiscard]] nlohmann::json Build();

	// Takes the next rank of the perk (a_perk is its first rank), when a perk
	// point is left and the game's own requirements are met. False otherwise.
	bool Unlock(RE::FormID a_perk);
}
