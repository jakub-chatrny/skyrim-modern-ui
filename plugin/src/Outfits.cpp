#include "PCH.h"

#include "Outfits.h"

#include "Equipment.h"

#include <filesystem>
#include <fstream>

namespace
{
	constexpr std::uint32_t UNIQUE_ID = 'SMUI';
	constexpr std::uint32_t RECORD = 'OUTF';
	constexpr std::uint32_t VERSION = 1;
	// Outfit names, a record of their own so saves from before names still load
	// (and older versions of the plugin skip it).
	constexpr std::uint32_t NAMES_RECORD = 'ONAM';
	constexpr std::uint32_t NAMES_VERSION = 1;

	struct Outfit
	{
		bool               defined = false;
		Equipment::FormSet forms{};
	};

	struct State
	{
		std::uint32_t                      active = 0;
		std::array<Outfit, Outfits::COUNT> outfits{};
		// Items the last switch wanted but the player no longer had. Not saved.
		std::uint32_t missing = 0;
		std::array<std::string, Outfits::COUNT> names{};
	};

	// Up to a_max characters (UTF-8 code points), without control characters
	// and without spaces at either end.
	std::string CleanName(std::string_view a_name, std::size_t a_max)
	{
		std::string out;
		std::size_t characters = 0;
		for (std::size_t i = 0; i < a_name.size() && characters < a_max;) {
			const auto lead = static_cast<unsigned char>(a_name[i]);
			const std::size_t size = lead < 0x80 ? 1 : (lead >> 5) == 0x6 ? 2 : (lead >> 4) == 0xE ? 3 : (lead >> 3) == 0x1E ? 4 : 0;
			if (size == 0 || i + size > a_name.size()) {
				break;  // not UTF-8: keep what came before
			}
			if (!(size == 1 && lead < 0x20)) {
				out.append(a_name.substr(i, size));
				++characters;
			}
			i += size;
		}
		const auto first = out.find_first_not_of(' ');
		if (first == std::string::npos) {
			return {};
		}
		return out.substr(first, out.find_last_not_of(' ') - first + 1);
	}

	::State state;

	// ---- names per character ----------------------------------------------

	using Names = std::array<std::string, Outfits::COUNT>;

	// The game's ID for the character being played (new game: a fresh one);
	// 0 before a game is loaded.
	std::uint32_t CharacterID()
	{
		auto* saves = RE::BGSSaveLoadManager::GetSingleton();
		return saves ? saves->currentCharacterID : 0;
	}

	std::string CharacterKey(std::uint32_t a_id) { return std::format("{:08X}", a_id); }

	std::optional<std::filesystem::path> NamesFile()
	{
		const auto folder = logger::log_directory();
		if (!folder) {
			return std::nullopt;
		}
		return *folder / "SkyrimModernUI_OutfitNames.json";
	}

	// The whole file: { "characters": { "<ID>": { "name": ..., "outfits": [4 names] } } }.
	nlohmann::json& NamesDocument()
	{
		static nlohmann::json document;
		static bool           read = false;
		if (!read) {
			read = true;
			if (const auto path = NamesFile()) {
				std::ifstream file(*path);
				document = file ? nlohmann::json::parse(file, nullptr, false) : nlohmann::json();
			}
			if (!document.is_object() || !document.contains("characters") || !document["characters"].is_object()) {
				document = { { "characters", nlohmann::json::object() } };
			}
		}
		return document;
	}

	std::optional<Names> FileNames(std::uint32_t a_id)
	{
		if (a_id == 0) {
			return std::nullopt;
		}
		const auto& characters = NamesDocument()["characters"];
		const auto  entry = characters.find(CharacterKey(a_id));
		if (entry == characters.end() || !entry->contains("outfits") || !(*entry)["outfits"].is_array()) {
			return std::nullopt;
		}
		Names names{};
		const auto& list = (*entry)["outfits"];
		for (std::size_t i = 0; i < Outfits::COUNT && i < list.size(); ++i) {
			if (list[i].is_string()) {
				names[i] = list[i].get<std::string>();
			}
		}
		return names;
	}

	void WriteFileNames(std::uint32_t a_id, const Names& a_names)
	{
		const auto path = NamesFile();
		if (a_id == 0 || !path) {
			return;
		}
		auto* player = RE::PlayerCharacter::GetSingleton();
		auto& entry = NamesDocument()["characters"][CharacterKey(a_id)];
		entry["name"] = player && player->GetName() ? player->GetName() : "";
		entry["outfits"] = nlohmann::json(a_names);
		// Write a new file, then swap it in: a crash mid-write keeps the old one.
		auto temporary = *path;
		temporary += ".tmp";
		{
			std::ofstream file(temporary, std::ios::trunc);
			file << NamesDocument().dump(2);
			if (!file) {
				logger::error("Outfits: could not write {}", temporary.string());
				return;
			}
		}
		std::error_code error;
		std::filesystem::rename(temporary, *path, error);
		if (error) {
			logger::error("Outfits: could not replace {}: {}", path->string(), error.message());
		}
	}

	// What the screen shows: the character's names if the file has them, else
	// the ones this save carried.
	Names CurrentNames()
	{
		return FileNames(CharacterID()).value_or(state.names);
	}

	// ---- co-save ---------------------------------------------------------

	void OnSave(SKSE::SerializationInterface* a_intfc)
	{
		// The active outfit is whatever is worn at save time.
		state.outfits[state.active] = { true, Equipment::CurrentForms() };

		if (!a_intfc->OpenRecord(RECORD, VERSION)) {
			logger::error("Outfits: could not open the co-save record");
			return;
		}
		a_intfc->WriteRecordData(state.active);
		for (const auto& outfit : state.outfits) {
			const std::uint8_t defined = outfit.defined ? 1 : 0;
			a_intfc->WriteRecordData(defined);
			for (const auto formID : outfit.forms) {
				a_intfc->WriteRecordData(formID);
			}
		}

		if (!a_intfc->OpenRecord(NAMES_RECORD, NAMES_VERSION)) {
			logger::error("Outfits: could not open the co-save record for names");
			return;
		}
		for (const auto& name : CurrentNames()) {
			const auto size = static_cast<std::uint8_t>(std::min<std::size_t>(name.size(), 255));
			a_intfc->WriteRecordData(size);
			if (size > 0) {
				a_intfc->WriteRecordData(name.data(), size);
			}
		}
	}

	void OnLoad(SKSE::SerializationInterface* a_intfc)
	{
		state = {};

		std::uint32_t type = 0;
		std::uint32_t version = 0;
		std::uint32_t length = 0;
		std::array<std::string, Outfits::COUNT> names{};
		while (a_intfc->GetNextRecordInfo(type, version, length)) {
			if (type == NAMES_RECORD && version == NAMES_VERSION) {
				for (auto& name : names) {
					std::uint8_t size = 0;
					std::string  text(255, '\0');
					if (a_intfc->ReadRecordData(size) != sizeof(size) || (size > 0 && a_intfc->ReadRecordData(text.data(), size) != size)) {
						logger::error("Outfits: names record is damaged");
						names = {};
						break;
					}
					name = CleanName(std::string_view(text.data(), size), Outfits::NAME_LENGTH);
				}
				continue;
			}
			if (type != RECORD || version != VERSION) {
				logger::warn("Outfits: skipping unknown co-save record {:#x} v{}", type, version);
				continue;
			}

			::State loaded;
			bool    ok = a_intfc->ReadRecordData(loaded.active) == sizeof(loaded.active) && loaded.active < Outfits::COUNT;
			for (auto& outfit : loaded.outfits) {
				std::uint8_t defined = 0;
				ok = ok && a_intfc->ReadRecordData(defined) == sizeof(defined);
				outfit.defined = defined != 0;
				for (auto& formID : outfit.forms) {
					RE::FormID saved = 0;
					ok = ok && a_intfc->ReadRecordData(saved) == sizeof(saved);
					// Load order can change between sessions; a form that no longer
					// resolves (its mod was removed) becomes an empty slot.
					if (saved != 0 && !a_intfc->ResolveFormID(saved, formID)) {
						formID = 0;
					}
				}
			}

			if (ok) {
				state = loaded;
				logger::info("Outfits: loaded, outfit {} active (character {})", state.active + 1, CharacterKey(CharacterID()));
			} else {
				logger::error("Outfits: co-save record is damaged; starting with empty outfits");
			}
		}
		state.names = std::move(names);
	}

	void OnRevert(SKSE::SerializationInterface*)
	{
		state = {};
	}
}

void Outfits::Install()
{
	const auto* serialization = SKSE::GetSerializationInterface();
	serialization->SetUniqueID(UNIQUE_ID);
	serialization->SetSaveCallback(OnSave);
	serialization->SetLoadCallback(OnLoad);
	serialization->SetRevertCallback(OnRevert);
}

bool Outfits::Switch(std::size_t a_index)
{
	if (a_index >= COUNT || a_index == state.active) {
		return false;
	}

	const auto worn = Equipment::CurrentForms();
	state.outfits[state.active] = { true, worn };

	auto& target = state.outfits[a_index];
	if (!target.defined) {
		// First visit: it starts out as what is being worn.
		target = { true, worn };
	}

	state.missing = static_cast<std::uint32_t>(Equipment::Apply(target.forms));
	state.active = static_cast<std::uint32_t>(a_index);
	logger::info("Outfits: switched to outfit {} ({} item(s) missing)", a_index + 1, state.missing);
	return true;
}

bool Outfits::Rename(std::size_t a_index, std::string_view a_name)
{
	if (a_index >= COUNT) {
		return false;
	}
	auto names = CurrentNames();
	names[a_index] = CleanName(a_name, NAME_LENGTH);
	state.names = names;
	WriteFileNames(CharacterID(), names);
	logger::info("Outfits: outfit {} named \"{}\" (character {})", a_index + 1, names[a_index], CharacterKey(CharacterID()));
	return true;
}

nlohmann::json Outfits::State()
{
	auto       defined = nlohmann::json::array();
	auto       names = nlohmann::json::array();
	const auto current = CurrentNames();
	for (std::size_t i = 0; i < COUNT; ++i) {
		defined.push_back(state.outfits[i].defined || i == state.active);
		names.push_back(current[i]);
	}
	return {
		{ "active", state.active },
		{ "defined", std::move(defined) },
		{ "missing", state.missing },
		{ "names", std::move(names) },
	};
}
