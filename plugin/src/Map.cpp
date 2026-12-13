#include "PCH.h"

#include "Map.h"

#include <numbers>
#include <unordered_map>

namespace
{
	using json = nlohmann::json;
	using MARKER_TYPE = RE::MARKER_TYPE;
	using MarkerFlag = RE::MapMarkerData::Flag;

	// A game unit is 1.428 cm.
	constexpr float METRES_PER_UNIT = 0.01428f;

	const char* Direction(float a_east, float a_north)
	{
		static constexpr const char* NAMES[] = { "North", "North-east", "East", "South-east", "South", "South-west", "West",
			"North-west" };
		const float degrees = std::atan2(a_east, a_north) * 180.0f / std::numbers::pi_v<float>;
		const int   sector = static_cast<int>(std::lround((degrees < 0.0f ? degrees + 360.0f : degrees) / 45.0f)) % 8;
		return NAMES[sector];
	}

	// What kind of place a marker is, as the map's legend would name it.
	const char* TypeName(MARKER_TYPE a_type)
	{
		using T = MARKER_TYPE;
		switch (a_type) {
		case T::kCity: return "City";
		case T::kTown: return "Town";
		case T::kSettlement: return "Settlement";
		case T::kCave: return "Cave";
		case T::kCamp: return "Camp";
		case T::kFort: return "Fort";
		case T::kNordicRuin: return "Nordic ruin";
		case T::kDwemerRuin: return "Dwemer ruin";
		case T::kShipwreck: return "Shipwreck";
		case T::kGrove: return "Grove";
		case T::kLandmark: return "Landmark";
		case T::kDragonLair: return "Dragon lair";
		case T::kFarm: return "Farm";
		case T::kWoodMill: return "Wood mill";
		case T::kMine: return "Mine";
		case T::kImperialCamp: return "Imperial camp";
		case T::kStormcloakCamp: return "Stormcloak camp";
		case T::kDoomstone: return "Standing stone";
		case T::kWheatMill: return "Wheat mill";
		case T::kSmelter: return "Smelter";
		case T::kStable: return "Stable";
		case T::kImperialTower: return "Imperial tower";
		case T::kClearing: return "Clearing";
		case T::kPass: return "Pass";
		case T::kAltar: return "Shrine";
		case T::kRock: return "Rock";
		case T::kLighthouse: return "Lighthouse";
		case T::kOrcStronghold: return "Orc stronghold";
		case T::kGiantCamp: return "Giant camp";
		case T::kShack: return "Shack";
		case T::kNordicTower: return "Nordic tower";
		case T::kNordicDwelling: return "Nordic dwelling";
		case T::kDocks: return "Docks";
		case T::kShrine: return "Daedric shrine";
		case T::kRiftenCastle:
		case T::kWindhelmCastle:
		case T::kWhiterunCastle:
		case T::kSolitudeCastle:
		case T::kMarkarthCastle:
		case T::kWinterholdCastle:
		case T::kMorthalCastle:
		case T::kFalkreathCastle:
		case T::kDawnstarCastle: return "Castle";
		case T::kRiftenCapitol:
		case T::kWindhelmCapitol:
		case T::kWhiterunCapitol:
		case T::kSolitudeCapitol:
		case T::kMarkarthCapitol:
		case T::kWinterholdCapitol:
		case T::kMorthalCapitol:
		case T::kFalkreathCapitol:
		case T::kDawnstarCapitol: return "Hold capital";
		case T::kDLC02MiraakTemple: return "Temple";
		case T::kDLC02RavenRock: return "Town";
		case T::kDLC02StandingStone: return "All-maker stone";
		case T::kDLC02TelvanniTower: return "Telvanni tower";
		case T::kDLC02ToSkyrim:
		case T::kDLC02ToSolstheim: return "Ship";
		case T::kDLC02CastleKarstaag: return "Castle";
		case T::kDoor: return "Door";
		case T::kPlayerSet: return "Your marker";
		default: return "";
		}
	}

	const RE::MapMarkerData* MarkerData(RE::TESObjectREFR* a_ref)
	{
		const auto* extra = a_ref ? a_ref->extraList.GetByType<RE::ExtraMapMarker>() : nullptr;
		return extra ? extra->mapData : nullptr;
	}

	// The hold a location is in (the first one up with the LocTypeHold keyword).
	const RE::BGSLocation* Hold(const RE::BGSLocation* a_location)
	{
		for (auto* up = a_location; up; up = up->parentLoc) {
			if (up->HasKeywordString("LocTypeHold")) {
				return up;
			}
		}
		return nullptr;
	}

	// Dungeons and the like, which the game counts as cleared; towns are not.
	bool Clearable(const RE::BGSLocation* a_location) { return a_location->HasKeywordString("LocTypeClearable"); }

	const char* Name(const RE::TESForm* a_form)
	{
		const char* name = a_form ? a_form->GetName() : nullptr;
		return name && *name ? name : nullptr;
	}

	// Which location each map marker belongs to (a location names its marker,
	// MNAM). Built once per Map::Build, used while the tab is open.
	std::unordered_map<const RE::TESObjectREFR*, const RE::BGSLocation*>& MarkerLocations()
	{
		static std::unordered_map<const RE::TESObjectREFR*, const RE::BGSLocation*> map;
		return map;
	}

	void IndexMarkerLocations()
	{
		auto& map = MarkerLocations();
		map.clear();
		for (auto* location : RE::TESDataHandler::GetSingleton()->GetFormArray<RE::BGSLocation>()) {
			if (location) {
				if (const auto marker = location->worldLocMarker.get()) {
					map.emplace(marker.get(), location);
				}
			}
		}
	}

	const RE::BGSLocation* LocationOf(RE::TESObjectREFR* a_marker)
	{
		const auto& map = MarkerLocations();
		const auto  it = map.find(a_marker);
		return it != map.end() ? it->second : a_marker->GetCurrentLocation();
	}

	// Distance and direction from the player, when both are in the same world.
	void AddBearing(json& a_out, RE::TESObjectREFR* a_ref, RE::PlayerCharacter* a_player, const char* a_prefix = "")
	{
		auto* world = a_player->GetWorldspace();
		if (!a_ref || !world || a_ref->GetWorldspace() != world) {
			return;
		}
		const auto from = a_player->GetPosition();
		const auto to = a_ref->GetPosition();
		a_out[std::string(a_prefix) + "metres"] = std::round(from.GetDistance(to) * METRES_PER_UNIT);
		a_out[std::string(a_prefix) + "direction"] = Direction(to.x - from.x, to.y - from.y);
	}

	std::string Ordinal(int a_day)
	{
		const int   tens = a_day % 100;
		const int   ones = a_day % 10;
		const char* suffix = (tens >= 11 && tens <= 13) ? "th" : ones == 1 ? "st" : ones == 2 ? "nd" : ones == 3 ? "rd" : "th";
		return std::to_string(a_day) + suffix;
	}

	std::string Clock(float a_hour)
	{
		int minutes = static_cast<int>(a_hour * 60.0f) % (24 * 60);
		const int hour = minutes / 60;
		minutes %= 60;
		return std::format("{}:{:02} {}", hour % 12 == 0 ? 12 : hour % 12, minutes, hour < 12 ? "AM" : "PM");
	}

	// The key the game's map uses for a control, as the footer should show it;
	// empty when it has none.
	std::string MapKey(std::string_view a_event)
	{
		auto* controls = RE::ControlMap::GetSingleton();
		auto* input = RE::BSInputDeviceManager::GetSingleton();
		if (!controls || !input) {
			return {};
		}
		constexpr auto NONE = static_cast<std::uint32_t>(RE::ControlMap::kInvalid);
		const auto     context = RE::ControlMap::InputContextID::kMap;
		if (const auto key = controls->GetMappedKey(a_event, RE::INPUT_DEVICE::kKeyboard, context); key != NONE) {
			RE::BSFixedString name;
			if (input->GetButtonNameFromID(RE::INPUT_DEVICE::kKeyboard, static_cast<std::int32_t>(key), name) && name.c_str() && *name.c_str()) {
				return name.c_str();
			}
			return std::format("Key {:#x}", key);
		}
		switch (controls->GetMappedKey(a_event, RE::INPUT_DEVICE::kMouse, context)) {
		case 0: return "Left click";
		case 1: return "Right click";
		case 2: return "Middle click";
		case 8:
		case 9: return "Scroll";
		default: return {};
		}
	}

	// Once per game: every keyboard and mouse binding of the map, for the log.
	void LogMapKeys()
	{
		static bool logged = false;
		auto*       controls = RE::ControlMap::GetSingleton();
		auto*       map = controls ? controls->controlMap[RE::ControlMap::InputContextID::kMap] : nullptr;
		if (logged || !map) {
			return;
		}
		logged = true;
		std::string line;
		for (const auto device : { RE::INPUT_DEVICE::kKeyboard, RE::INPUT_DEVICE::kMouse }) {
			for (const auto& mapping : map->deviceMappings[device]) {
				line += std::format("{}{}={:#x}", line.empty() ? "" : ", ", mapping.eventID.c_str(), mapping.inputKey);
			}
			line += device == RE::INPUT_DEVICE::kKeyboard ? " | mouse: " : "";
		}
		logger::info("Map keys (keyboard | mouse): {}", line);
	}
}

void Map::HideGameBar()
{
	auto*      ui = RE::UI::GetSingleton();
	const auto menu = ui ? ui->GetMenu<RE::MapMenu>() : nullptr;
	auto*      movie = menu ? menu->uiMovie.get() : nullptr;
	if (!movie) {
		return;
	}

	// The clips to hide, found once by name: any display object on the
	// movie's root, or one level down, whose name says "bottom". The names
	// are logged so a map replacer with other names can be added.
	// Searched again on a new map while nothing has been found: the first
	// look may come before the movie has built its clips.
	static std::vector<std::string> paths;
	static const void*              searchedMovie = nullptr;
	if (paths.empty() && searchedMovie != movie) {
		searchedMovie = movie;
		RE::GFxValue root;
		if (movie->GetVariable(&root, "_root") && root.IsObject()) {
			std::string names;
			const auto  lower = [](std::string a_text) {
                std::ranges::transform(a_text, a_text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                return a_text;
			};
			root.VisitMembers([&](const char* a_name, const RE::GFxValue& a_value) {
				if (!a_name || !a_value.IsDisplayObject()) {
					return;
				}
				const std::string path = std::string("_root.") + a_name;
				names += (names.empty() ? "" : ", ") + std::string(a_name);
				if (lower(a_name).find("bottom") != std::string::npos) {
					paths.push_back(path);
					return;
				}
				a_value.VisitMembers([&](const char* a_child, const RE::GFxValue& a_childValue) {
					if (a_child && a_childValue.IsDisplayObject() && lower(a_child).find("bottom") != std::string::npos) {
						paths.push_back(path + "." + a_child);
					}
				});
			});
			logger::info("Map movie: root clips {}; hiding {}", names, paths.empty() ? std::string("nothing (no bottom bar found)") : [&] {
				std::string list;
				for (const auto& path : paths) {
					list += (list.empty() ? "" : ", ") + path;
				}
				return list;
			}());
		}
	}

	for (const auto& path : paths) {
		RE::GFxValue clip;
		RE::GFxValue::DisplayInfo info;
		if (movie->GetVariable(&clip, path.c_str()) && clip.IsDisplayObject() && clip.GetDisplayInfo(&info) && info.GetVisible()) {
			info.SetVisible(false);
			clip.SetDisplayInfo(info);
		}
	}
}

void Map::FreeTabKeys(bool a_free)
{
	// DirectInput scan codes.
	constexpr std::uint16_t KEY_Q = 0x10;
	constexpr std::uint16_t KEY_E = 0x12;
	constexpr std::uint16_t SPARES[] = { 0x2E /* C */, 0x21 /* F */, 0x22 /* G */, 0x23 /* H */, 0x2F /* V */, 0x30 /* B */ };

	// Each moved binding: its event and the key it had.
	static std::vector<std::pair<RE::BSFixedString, std::uint16_t>> moved;

	auto* controls = RE::ControlMap::GetSingleton();
	auto* map = controls ? controls->controlMap[RE::ControlMap::InputContextID::kMap] : nullptr;
	if (!map) {
		return;
	}
	auto& mappings = map->deviceMappings[RE::INPUT_DEVICE::kKeyboard];
	const auto taken = [&](std::uint16_t a_key) {
		return std::ranges::any_of(mappings, [&](const auto& a_mapping) { return a_mapping.inputKey == a_key; });
	};

	bool changed = false;
	if (a_free && moved.empty()) {
		for (auto& mapping : mappings) {
			if (mapping.inputKey != KEY_Q && mapping.inputKey != KEY_E) {
				continue;
			}
			const auto spare = std::ranges::find_if(SPARES, [&](std::uint16_t a_key) { return !taken(a_key); });
			if (spare == std::end(SPARES)) {
				logger::warn("Map keys: no free key for \"{}\"; it stays on {:#x}", mapping.eventID.c_str(), mapping.inputKey);
				continue;
			}
			moved.emplace_back(mapping.eventID, mapping.inputKey);
			logger::info("Map keys: \"{}\" moved from {:#x} to {:#x} while the Map tab is open", mapping.eventID.c_str(), mapping.inputKey, *spare);
			mapping.inputKey = *spare;
			changed = true;
		}
	} else if (!a_free && !moved.empty()) {
		for (const auto& [event, key] : moved) {
			for (auto& mapping : mappings) {
				if (mapping.eventID == event && mapping.inputKey != key && std::ranges::find(SPARES, mapping.inputKey) != std::end(SPARES)) {
					mapping.inputKey = key;
					changed = true;
					break;
				}
			}
		}
		moved.clear();
		logger::info("Map keys: put back");
	}
	// The game finds a key's event by binary search in a list sorted by key.
	if (changed) {
		std::stable_sort(mappings.begin(), mappings.end(), [](const auto& a_lhs, const auto& a_rhs) { return a_lhs.inputKey < a_rhs.inputKey; });
	}
}

bool Map::IsOpen()
{
	auto* ui = RE::UI::GetSingleton();
	return ui && ui->IsMenuOpen(RE::MapMenu::MENU_NAME);
}

json Map::Build()
{
	auto* player = RE::PlayerCharacter::GetSingleton();
	IndexMarkerLocations();
	LogMapKeys();

	json out = json::object();

	// Where and when.
	auto* location = player->GetCurrentLocation();
	if (const char* name = Name(location)) {
		out["place"] = name;
	}
	if (const char* hold = Name(Hold(location))) {
		out["hold"] = hold;
	} else if (auto* world = player->GetWorldspace(); Name(world)) {
		out["hold"] = Name(world);
	}
	if (auto* calendar = RE::Calendar::GetSingleton()) {
		out["date"] = Ordinal(static_cast<int>(calendar->GetDay())) + " of " + calendar->GetMonthName();
		out["time"] = Clock(calendar->GetHour());
	}

	// Map markers the player has found.
	int discovered = 0;
	int cleared = 0;
	int fastTravel = 0;
	auto* world = player->GetWorldspace();
	std::vector<std::pair<RE::TESObjectREFR*, const char*>> known;  // visible markers in this world, for "north of ..."
	for (const auto& handle : player->GetPlayerRuntimeData().currentMapMarkers) {
		const auto ref = handle.get();
		const auto* data = MarkerData(ref.get());
		if (!data || !data->flags.any(MarkerFlag::kVisible)) {
			continue;
		}
		++discovered;
		if (data->flags.any(MarkerFlag::kCanTravelTo)) {
			++fastTravel;
		}
		if (const auto* place = LocationOf(ref.get()); place && Clearable(place) && place->IsCleared()) {
			++cleared;
		}
		if (world && ref->GetWorldspace() == world) {
			known.emplace_back(ref.get(), data->locationName.fullName.c_str());
		}
	}
	out["counts"] = { { "discovered", discovered }, { "cleared", cleared }, { "fastTravel", fastTravel } };

	// The custom marker: how far, and where it is from the nearest known place.
	if (const auto marker = player->GetInfoRuntimeData().playerMapMarker.get()) {
		json row = json::object();
		AddBearing(row, marker.get(), player);
		const auto at = marker->GetPosition();
		const std::pair<RE::TESObjectREFR*, const char*>* nearest = nullptr;
		float best = 0.0f;
		for (const auto& entry : known) {
			const float distance = entry.first->GetPosition().GetDistance(at);
			if (entry.second && *entry.second && (!nearest || distance < best)) {
				nearest = &entry;
				best = distance;
			}
		}
		if (nearest) {
			const auto from = nearest->first->GetPosition();
			// Closer than about 150 m reads as "near", further as a direction.
			row["near"] = best * METRES_PER_UNIT < 150.0f ? std::format("Near {}", nearest->second) :
			                                                std::format("{} of {}", Direction(at.x - from.x, at.y - from.y), nearest->second);
		}
		out["marker"] = std::move(row);
	}

	// The map's own keys, for the footer.
	json keys = json::object();
	for (const auto& [id, event] : { std::pair{ "placeMarker", "PlacePlayerMarker" }, std::pair{ "playerPosition", "PlayerPosition" },
			 std::pair{ "localMap", "LocalMap" }, std::pair{ "click", "Click" } }) {
		if (auto key = MapKey(event); !key.empty()) {
			keys[id] = std::move(key);
		}
	}
	out["keys"] = std::move(keys);
	return out;
}

json Map::Selected()
{
	auto* ui = RE::UI::GetSingleton();
	const auto menu = ui ? ui->GetMenu<RE::MapMenu>() : nullptr;
	auto* data = menu ? menu->GetRuntimeData2() : nullptr;
	if (!data) {
		return nullptr;
	}
	// Read defensively: the layout is CommonLib's, not checked on every game version.
	const auto count = data->mapMarkers.size();
	const auto index = data->selectedMarker;
	if (index < 0 || count > 20000 || static_cast<std::uint32_t>(index) >= count) {
		return nullptr;
	}
	const auto& entry = data->mapMarkers[static_cast<std::uint32_t>(index)];
	const auto  ref = RE::TESObjectREFR::LookupByHandle(entry.ref);
	if (!ref) {
		return nullptr;
	}

	auto*       player = RE::PlayerCharacter::GetSingleton();
	const auto* marker = MarkerData(ref.get());
	json        out = { { "id", std::format("0x{:08X}", ref->GetFormID()) } };

	const char* name = marker ? marker->locationName.fullName.c_str() : nullptr;
	if ((!name || !*name) && entry.fullName) {
		name = entry.fullName->fullName.c_str();
	}
	if ((!name || !*name) && entry.customMarker) {
		name = entry.customMarker;
	}
	out["name"] = name && *name ? name : "";

	if (marker) {
		out["type"] = TypeName(marker->type.get());
		out["discovered"] = marker->flags.any(MarkerFlag::kCanTravelTo);
		out["fastTravel"] = marker->flags.any(MarkerFlag::kCanTravelTo);
	}
	if (const auto* place = LocationOf(ref.get())) {
		if (Clearable(place)) {
			out["cleared"] = place->IsCleared();
		}
		if (const char* hold = Name(Hold(place))) {
			out["hold"] = hold;
		}
		if (const char* placeName = Name(place)) {
			out["place"] = placeName;
		}
	}
	AddBearing(out, ref.get(), player);
	return out;
}
