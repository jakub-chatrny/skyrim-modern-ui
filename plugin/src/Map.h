#pragma once

// The Map tab. The world map itself is the game's own MapMenu, opened under
// the page while the tab is showing: the page leaves the map's area
// transparent and draws its panels over it. This builds what the panels show.
namespace Map
{
	// { place, hold, date, time, marker, counts, keys }: where the player is,
	// the custom marker, how many map markers are known, and the map's keys.
	nlohmann::json Build();

	// The marker the game's map has selected (under the cursor), or null.
	nlohmann::json Selected();

	// True while the game's MapMenu is open.
	bool IsOpen();

	// Hides the map's own bottom bar (its key hints and the date), which our
	// footer replaces. Cheap; called often, since the map may show it again.
	void HideGameBar();

	// While the Map tab shows the game's map, Q and E switch tabs. Whatever the
	// map has on those keys (E: "PlayerPosition", find the player) moves to a
	// free key for that time (C first), in the map's key map in memory, and
	// moves back with a_free false. Safe to repeat.
	void FreeTabKeys(bool a_free);
}
