#include "PCH.h"

#include "Skills.h"

#include <unordered_map>

namespace
{
	using json = nlohmann::json;
	using AV = RE::ActorValue;

	struct SkillInfo
	{
		AV          value;
		const char* id;
		const char* name;
		const char* tree;
	};
	// In the order of PlayerSkills::Data::Skills (actor values 6..23), which
	// the experience data is indexed by.
	constexpr SkillInfo SKILLS[] = {
		{ AV::kOneHanded, "OneHanded", "One-Handed", "warrior" },
		{ AV::kTwoHanded, "TwoHanded", "Two-Handed", "warrior" },
		{ AV::kArchery, "Archery", "Archery", "warrior" },
		{ AV::kBlock, "Block", "Block", "warrior" },
		{ AV::kSmithing, "Smithing", "Smithing", "warrior" },
		{ AV::kHeavyArmor, "HeavyArmor", "Heavy Armor", "warrior" },
		{ AV::kLightArmor, "LightArmor", "Light Armor", "thief" },
		{ AV::kPickpocket, "Pickpocket", "Pickpocket", "thief" },
		{ AV::kLockpicking, "Lockpicking", "Lockpicking", "thief" },
		{ AV::kSneak, "Sneak", "Sneak", "thief" },
		{ AV::kAlchemy, "Alchemy", "Alchemy", "thief" },
		{ AV::kSpeech, "Speech", "Speech", "thief" },
		{ AV::kAlteration, "Alteration", "Alteration", "mage" },
		{ AV::kConjuration, "Conjuration", "Conjuration", "mage" },
		{ AV::kDestruction, "Destruction", "Destruction", "mage" },
		{ AV::kIllusion, "Illusion", "Illusion", "mage" },
		{ AV::kRestoration, "Restoration", "Restoration", "mage" },
		{ AV::kEnchanting, "Enchanting", "Enchanting", "mage" },
	};

	std::vector<RE::BGSPerk*> Ranks(RE::BGSPerk* a_first)
	{
		std::vector<RE::BGSPerk*> ranks;
		for (auto* perk = a_first; perk && ranks.size() < 10 && std::ranges::find(ranks, perk) == ranks.end(); perk = perk->nextPerk) {
			ranks.push_back(perk);
		}
		return ranks;
	}

	// The skill level a perk rank asks for: its GetBaseActorValue condition on
	// the skill, as the perk menu shows it. 0 when it asks for none.
	int RequiredSkill(RE::BGSPerk* a_perk, AV a_skill)
	{
		for (auto* item = a_perk ? a_perk->perkConditions.head : nullptr; item; item = item->next) {
			const auto& function = item->data.functionData;
			if (function.function.get() == RE::FUNCTION_DATA::FunctionID::kGetBaseActorValue &&
				static_cast<AV>(reinterpret_cast<std::uintptr_t>(function.params[0])) == a_skill) {
				return static_cast<int>(item->data.comparisonValue.f);
			}
		}
		return 0;
	}

	std::string Description(RE::BGSPerk* a_perk)
	{
		RE::BSString out;
		a_perk->GetDescription(out, a_perk);
		return out.c_str() ? std::string(out.c_str()) : std::string();
	}

	std::string Id(const RE::TESForm* a_form) { return std::format("0x{:08X}", a_form->GetFormID()); }

	// Every node of a skill's perk tree that holds a perk, breadth first.
	std::vector<RE::BGSSkillPerkTreeNode*> Nodes(RE::BGSSkillPerkTreeNode* a_root)
	{
		std::vector<RE::BGSSkillPerkTreeNode*> nodes;
		std::vector<RE::BGSSkillPerkTreeNode*> queue{ a_root };
		for (std::size_t i = 0; i < queue.size() && queue.size() < 512; ++i) {
			for (auto* child : queue[i]->children) {
				if (child && std::ranges::find(queue, child) == queue.end()) {
					queue.push_back(child);
				}
			}
		}
		for (auto* node : queue) {
			if (node && node->perk) {
				nodes.push_back(node);
			}
		}
		return nodes;
	}

	bool ParentTaken(RE::PlayerCharacter* a_player, RE::BGSSkillPerkTreeNode* a_node)
	{
		bool fromRoot = false;
		for (auto* parent : a_node->parents) {
			if (!parent || !parent->perk) {
				fromRoot = true;  // hangs off the tree's root: no parent perk needed
				continue;
			}
			if (a_player->HasPerk(parent->perk)) {
				return true;
			}
		}
		return fromRoot || a_node->parents.empty();
	}

	std::uint8_t& PerkPoints(RE::PlayerCharacter* a_player) { return a_player->GetGameStatsData().perkCount; }
}

json Skills::Build()
{
	auto* player = RE::PlayerCharacter::GetSingleton();
	auto* av = player->AsActorValueOwner();
	const auto* progress = player->GetInfoRuntimeData().skills ? player->GetInfoRuntimeData().skills->data : nullptr;
	const int  points = PerkPoints(player);

	json skills = json::array();
	for (std::size_t i = 0; i < std::size(SKILLS); ++i) {
		const auto& skill = SKILLS[i];
		const int   level = static_cast<int>(av->GetBaseActorValue(skill.value));
		auto*       info = RE::ActorValueList::GetActorValueInfo(skill.value);

		json perks = json::array();
		int  ranksTaken = 0;
		int  ranksTotal = 0;
		if (info && info->perkTree) {
			const auto nodes = Nodes(info->perkTree);
			for (auto* node : nodes) {
				const auto ranks = Ranks(node->perk);
				int        taken = 0;
				for (auto* rank : ranks) {
					taken += player->HasPerk(rank) ? 1 : 0;
				}
				ranksTaken += taken;
				ranksTotal += static_cast<int>(ranks.size());
				auto* next = taken < static_cast<int>(ranks.size()) ? ranks[taken] : nullptr;
				const int need = RequiredSkill(next ? next : ranks.back(), skill.value);
				const bool available = next && points > 0 && ParentTaken(player, node) && next->perkConditions(player, player);

				json links = json::array();
				for (auto* child : node->children) {
					if (child && child->perk) {
						links.push_back(Id(child->perk));
					}
				}
				perks.push_back({
					{ "id", Id(node->perk) },
					{ "name", node->perk->GetName() ? node->perk->GetName() : "" },
					{ "x", static_cast<float>(node->perkGridX) + node->horizontalPosition },
					{ "y", static_cast<float>(node->perkGridY) + node->verticalPosition },
					{ "ranks", ranks.size() },
					{ "rank", taken },
					{ "requires", need },
					{ "available", available },
					{ "root", ParentTaken(player, node) && std::ranges::all_of(node->parents, [](auto* p) { return !p || !p->perk; }) },
					{ "description", Description(next ? next : ranks.back()) },
					{ "links", std::move(links) },
				});
			}
		}

		json entry = {
			{ "id", skill.id },
			{ "name", skill.name },
			{ "tree", skill.tree },
			{ "level", level },
			{ "ranksTaken", ranksTaken },
			{ "ranksTotal", ranksTotal },
			{ "perks", std::move(perks) },
		};
		if (progress) {
			const auto& xp = progress->skills[i];
			entry["progress"] = xp.levelThreshold > 0.0f ? std::clamp(xp.xp / xp.levelThreshold, 0.0f, 1.0f) : 0.0f;
		}
		skills.push_back(std::move(entry));
	}
	return { { "perkPoints", points }, { "skills", std::move(skills) } };
}

bool Skills::Unlock(RE::FormID a_perk)
{
	auto* player = RE::PlayerCharacter::GetSingleton();
	auto* first = RE::TESForm::LookupByID<RE::BGSPerk>(a_perk);
	if (!first) {
		return false;
	}
	auto& points = PerkPoints(player);
	if (points == 0) {
		logger::info("Perk {}: no perk points left", first->GetName());
		return false;
	}
	// The node, for its parents.
	RE::BGSSkillPerkTreeNode* node = nullptr;
	for (const auto& skill : SKILLS) {
		auto* info = RE::ActorValueList::GetActorValueInfo(skill.value);
		if (!info || !info->perkTree) {
			continue;
		}
		for (auto* candidate : Nodes(info->perkTree)) {
			if (candidate->perk == first) {
				node = candidate;
			}
		}
	}
	if (!node || !ParentTaken(player, node)) {
		logger::info("Perk {}: the perk before it is not taken", first->GetName());
		return false;
	}
	for (auto* rank : Ranks(first)) {
		if (player->HasPerk(rank)) {
			continue;
		}
		if (!rank->perkConditions(player, player)) {
			logger::info("Perk {}: requirements not met", rank->GetName());
			return false;
		}
		player->AddPerk(rank, 0);
		--points;
		logger::info("Perk {} taken, {} point(s) left", rank->GetName(), points);
		return true;
	}
	logger::info("Perk {}: every rank already taken", first->GetName());
	return false;
}
