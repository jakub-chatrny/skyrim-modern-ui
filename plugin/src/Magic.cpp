#include "PCH.h"

#include "Magic.h"

#include <unordered_map>
#include <unordered_set>

#include "Equipment.h"
#include "Snapshot.h"

#ifdef GetObject
#	undef GetObject  // windows.h renames it to GetObjectW
#endif

namespace
{
	using json = nlohmann::json;
	using AV = RE::ActorValue;
	using Archetype = RE::EffectSetting::Archetype;

	const char* SchoolId(AV a_skill)
	{
		switch (a_skill) {
		case AV::kAlteration: return "alteration";
		case AV::kConjuration: return "conjuration";
		case AV::kDestruction: return "destruction";
		case AV::kIllusion: return "illusion";
		case AV::kRestoration: return "restoration";
		default: return nullptr;
		}
	}

	// The line (row) a spell sits on within its school, from what its main
	// effect does. The Magic design shows Destruction's Fire / Frost / Shock;
	// the other schools get lines of the same kind. Ids match ui/src/lib/magic.ts.
	const char* Line(AV a_skill, const RE::EffectSetting* a_effect)
	{
		const auto archetype = a_effect->GetArchetype();
		const auto av = a_effect->data.primaryAV;
		switch (a_skill) {
		case AV::kDestruction:
			switch (a_effect->data.resistVariable) {
			case AV::kResistFire: return "fire";
			case AV::kResistFrost: return "frost";
			case AV::kResistShock: return "shock";
			default: return "other";
			}
		case AV::kRestoration:
			if (archetype == Archetype::kTurnUndead) {
				return "undead";
			}
			if (av == AV::kWardPower) {
				return "wards";
			}
			if (av == AV::kHealth || archetype == Archetype::kPeakValueModifier) {
				return "healing";
			}
			return "other";
		case AV::kIllusion:
			switch (archetype) {
			case Archetype::kCalm: return "calm";
			case Archetype::kDemoralize: return "fear";
			case Archetype::kFrenzy: return "fury";
			case Archetype::kRally: return "courage";
			default: return "stealth";
			}
		case AV::kConjuration:
			switch (archetype) {
			case Archetype::kSummonCreature: return "atronachs";
			case Archetype::kReanimate: return "necromancy";
			case Archetype::kBoundWeapon: return "bound";
			default: return "other";
			}
		case AV::kAlteration:
			if (av == AV::kDamageResist) {
				return "flesh";
			}
			switch (archetype) {
			case Archetype::kLight: return "light";
			case Archetype::kDetectLife: return "detect";
			case Archetype::kParalysis: return "paralysis";
			default: return "utility";
			}
		default:
			return "other";
		}
	}

	const char* CastType(RE::MagicSystem::CastingType a_type)
	{
		switch (a_type) {
		case RE::MagicSystem::CastingType::kConcentration: return "Concentration";
		case RE::MagicSystem::CastingType::kFireAndForget: return "Fire and Forget";
		default: return "Constant";
		}
	}

	// The order spells sit in within a tier, by how they are delivered: aimed
	// spells (the design's main line: Firebolt, Fireball, Incinerate) first.
	int DeliveryOrder(RE::MagicSystem::Delivery a_delivery)
	{
		using D = RE::MagicSystem::Delivery;
		switch (a_delivery) {
		case D::kAimed: return 0;
		case D::kTargetActor: return 1;
		case D::kTouch: return 2;
		case D::kSelf: return 3;
		default: return 4;  // target location: runes, walls
		}
	}

	std::string Description(RE::MagicItem* a_item)
	{
		std::string text;
		for (const auto* effect : a_item->effects) {
			if (!effect || !effect->baseEffect) {
				continue;
			}
			auto line = Snapshot::FillEffectText(effect->baseEffect->magicItemDescription.c_str(), effect->GetMagnitude(),
				static_cast<float>(effect->GetDuration()));
			if (!line.empty()) {
				text += text.empty() ? line : " " + line;
			}
		}
		return text;
	}

	std::vector<RE::SpellItem*> KnownSpells(RE::PlayerCharacter* a_player)
	{
		std::vector<RE::SpellItem*> spells;
		const auto add = [&](RE::SpellItem* a_spell) {
			if (a_spell && std::ranges::find(spells, a_spell) == spells.end()) {
				spells.push_back(a_spell);
			}
		};
		if (auto* base = a_player->GetActorBase()) {
			if (auto* list = base->GetSpellList(); list && list->spells) {
				for (std::uint32_t i = 0; i < list->numSpells; ++i) {
					add(list->spells[i]);
				}
			}
		}
		for (auto* spell : a_player->GetActorRuntimeData().addedSpells) {
			add(spell);
		}
		return spells;
	}

	bool IsFavorite(const RE::TESForm* a_form)
	{
		auto* favorites = RE::MagicFavorites::GetSingleton();
		return favorites && std::ranges::find(favorites->spells, a_form) != favorites->spells.end();
	}

	// Word of power flags (the engine's own; CommonLib does not name them):
	// learnt from a word wall, and unlocked with a dragon soul.
	constexpr std::uint32_t WORD_KNOWN = 1u << 16;
	constexpr std::uint32_t WORD_UNLOCKED = 1u << 17;

	std::string Id(const RE::TESForm* a_form) { return std::format("0x{:08X}", a_form->GetFormID()); }
}

json Magic::Build()
{
	auto* player = RE::PlayerCharacter::GetSingleton();
	auto* data = RE::TESDataHandler::GetSingleton();
	auto& runtime = player->GetActorRuntimeData();
	const auto* left = runtime.selectedSpells[RE::Actor::SlotTypes::kLeftHand];
	const auto* right = runtime.selectedSpells[RE::Actor::SlotTypes::kRightHand];
	const auto* voice = runtime.selectedPower;

	// Every spell a tome teaches (so unknown spells show too), with the tome's price.
	std::unordered_map<RE::SpellItem*, std::int32_t> tomes;
	for (auto* book : data->GetFormArray<RE::TESObjectBOOK>()) {
		if (book && book->TeachesSpell() && book->GetSpell() && book->GetPlayable()) {
			auto& value = tomes[book->GetSpell()];
			value = std::max(value, book->GetGoldValue());
		}
	}
	const auto known = KnownSpells(player);
	std::unordered_set<RE::SpellItem*> candidates(known.begin(), known.end());
	for (auto& [spell, value] : tomes) {
		candidates.insert(spell);
	}

	json spells = json::array();
	json powers = json::array();
	for (auto* spell : candidates) {
		const char* name = spell->GetName();
		if (!name || !*name) {
			continue;
		}
		const bool isKnown = player->HasSpell(spell);
		const auto type = spell->GetSpellType();
		if (type == RE::MagicSystem::SpellType::kPower || type == RE::MagicSystem::SpellType::kLesserPower) {
			if (isKnown) {
				powers.push_back({
					{ "id", Id(spell) },
					{ "name", name },
					{ "lesser", type == RE::MagicSystem::SpellType::kLesserPower },
					{ "equipped", spell == voice },
					{ "favorite", IsFavorite(spell) },
					{ "description", Description(spell) },
				});
			}
			continue;
		}
		if (type != RE::MagicSystem::SpellType::kSpell || spell->GetCastingType() == RE::MagicSystem::CastingType::kConstantEffect) {
			continue;
		}
		auto* effect = spell->GetCostliestEffectItem();
		const char* school = SchoolId(spell->GetAssociatedSkill());
		if (!effect || !effect->baseEffect || !school) {
			continue;
		}
		const auto minimum = effect->baseEffect->GetMinimumSkillLevel();
		const char* hand = spell == left && spell == right ? "both" : spell == left ? "left" : spell == right ? "right" : nullptr;
		const auto tome = tomes.find(spell);
		spells.push_back({
			{ "id", Id(spell) },
			{ "name", name },
			{ "school", school },
			{ "tier", std::clamp(minimum / 25, 0, 4) },
			{ "line", Line(spell->GetAssociatedSkill(), effect->baseEffect) },
			{ "order", DeliveryOrder(spell->GetDelivery()) },
			{ "known", isKnown },
			{ "cost", static_cast<int>(std::round(spell->CalculateMagickaCost(player))) },
			{ "minimumSkill", minimum },
			{ "tome", tome != tomes.end() ? json(tome->second) : json(nullptr) },
			{ "cast", CastType(spell->GetCastingType()) },
			{ "hand", hand ? json(hand) : json(nullptr) },
			{ "twoHanded", spell->IsTwoHanded() },
			{ "favorite", IsFavorite(spell) },
			{ "description", Description(spell) },
		});
	}

	json shouts = json::array();
	for (auto* shout : data->GetFormArray<RE::TESShout>()) {
		if (!shout || !player->HasShout(shout)) {
			continue;
		}
		json words = json::array();
		for (const auto& variation : shout->variations) {
			if (!variation.word) {
				continue;
			}
			const auto flags = variation.word->GetFormFlags();
			words.push_back({
				{ "word", variation.word->GetName() ? variation.word->GetName() : "" },
				{ "translation", variation.word->translation.c_str() ? variation.word->translation.c_str() : "" },
				{ "known", (flags & WORD_KNOWN) != 0 },
				{ "unlocked", (flags & WORD_UNLOCKED) != 0 },
				{ "cooldown", variation.recoveryTime },
			});
		}
		json description;
		if (auto* first = shout->variations[0].spell) {
			description = Description(first);
		}
		shouts.push_back({
			{ "id", Id(shout) },
			{ "name", shout->GetName() ? shout->GetName() : "" },
			{ "equipped", shout == voice },
			{ "favorite", IsFavorite(shout) },
			{ "words", std::move(words) },
			{ "description", description.is_null() ? json("") : description },
		});
	}

	auto* av = player->AsActorValueOwner();
	json skills = {
		{ "alteration", static_cast<int>(av->GetActorValue(AV::kAlteration)) },
		{ "conjuration", static_cast<int>(av->GetActorValue(AV::kConjuration)) },
		{ "destruction", static_cast<int>(av->GetActorValue(AV::kDestruction)) },
		{ "illusion", static_cast<int>(av->GetActorValue(AV::kIllusion)) },
		{ "restoration", static_cast<int>(av->GetActorValue(AV::kRestoration)) },
	};
	return {
		{ "skills", std::move(skills) },
		{ "spells", std::move(spells) },
		{ "powers", std::move(powers) },
		{ "shouts", std::move(shouts) },
	};
}

bool Magic::Equip(RE::FormID a_formID, std::string_view a_where)
{
	auto* player = RE::PlayerCharacter::GetSingleton();
	auto* manager = RE::ActorEquipManager::GetSingleton();
	if (auto* shout = RE::TESForm::LookupByID<RE::TESShout>(a_formID)) {
		if (!player->HasShout(shout)) {
			return false;
		}
		manager->EquipShout(player, shout);
		logger::info("Magic: shout {} equipped", shout->GetName());
		return true;
	}
	auto* spell = RE::TESForm::LookupByID<RE::SpellItem>(a_formID);
	if (!spell || !player->HasSpell(spell)) {
		logger::info("Magic: {:#010x} is not a known spell", a_formID);
		return false;
	}
	if (a_where == "voice") {
		const auto* slot = RE::BGSDefaultObjectManager::GetSingleton()->GetObject<RE::BGSEquipSlot>(RE::DEFAULT_OBJECT::kVoiceEquip);
		manager->EquipSpell(player, spell, slot);
		logger::info("Magic: power {} equipped", spell->GetName());
		return true;
	}
	return Equipment::Equip(a_formID, a_where == "left" ? Equipment::Slot::kLeftHand : Equipment::Slot::kRightHand);
}

bool Magic::ToggleFavorite(RE::FormID a_formID)
{
	auto* form = RE::TESForm::LookupByID(a_formID);
	auto* favorites = RE::MagicFavorites::GetSingleton();
	if (!form || !favorites) {
		return false;
	}
	if (IsFavorite(form)) {
		favorites->RemoveFavorite(form);
	} else {
		favorites->SetFavorite(form);
	}
	logger::info("Magic: favourite {} toggled", form->GetName());
	return true;
}
