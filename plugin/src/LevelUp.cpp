#include "PCH.h"

#include "LevelUp.h"

namespace
{
	using AV = RE::ActorValue;

	RE::PlayerCharacter::PlayerSkills* Skills(RE::PlayerCharacter* a_player)
	{
		auto* skills = a_player ? a_player->GetInfoRuntimeData().skills : nullptr;
		return skills && skills->data ? skills : nullptr;
	}

	bool Supported() { return REL::Module::IsAE(); }

	// The game's numbers for a level-up, with its defaults when a setting is missing.
	int Gain()
	{
		auto* settings = RE::GameSettingCollection::GetSingleton();
		auto* setting = settings ? settings->GetSetting("iAVDhmsLevelUp") : nullptr;
		return setting ? setting->GetInteger() : 10;
	}

	float CarryGain()
	{
		auto* settings = RE::GameSettingCollection::GetSingleton();
		auto* setting = settings ? settings->GetSetting("fLevelUpCarryWeightMod") : nullptr;
		return setting ? setting->GetFloat() : 5.0f;
	}

	std::optional<AV> Attribute(std::string_view a_name)
	{
		if (a_name == "health") {
			return AV::kHealth;
		}
		if (a_name == "magicka") {
			return AV::kMagicka;
		}
		if (a_name == "stamina") {
			return AV::kStamina;
		}
		return std::nullopt;
	}
}

nlohmann::json LevelUp::Build()
{
	auto*      player = RE::PlayerCharacter::GetSingleton();
	auto*      skills = Skills(player);
	auto*      av = player->AsActorValueOwner();
	const bool pending = skills && skills->CanLevelUp();
	// The values the game's LevelUp menu shows: base plus permanent changes,
	// without what is damaged or fortified for now.
	const auto value = [&](AV a_value) { return static_cast<int>(std::round(av->GetPermanentActorValue(a_value))); };
	return {
		{ "pending", pending },
		{ "supported", Supported() },
		{ "nextLevel", player->GetLevel() + 1 },
		{ "gain", Gain() },
		{ "carryGain", CarryGain() },
		{ "health", value(AV::kHealth) },
		{ "magicka", value(AV::kMagicka) },
		{ "stamina", value(AV::kStamina) },
	};
}

bool LevelUp::Apply(std::string_view a_attribute)
{
	auto*      player = RE::PlayerCharacter::GetSingleton();
	auto*      skills = Skills(player);
	const auto attribute = Attribute(a_attribute);
	if (!attribute) {
		logger::warn("Level up: unknown attribute {}", a_attribute);
		return false;
	}
	if (!skills || !skills->CanLevelUp()) {
		logger::info("Level up: none waiting");
		return false;
	}
	if (!Supported()) {
		logger::warn("Level up: only on AE (1.6.x and later); use the game's skills menu");
		return false;
	}

	using RaiseLevel = void (*)(RE::PlayerCharacter::PlayerSkills*);
	static REL::Relocation<RaiseLevel> raiseLevel{ REL::ID(41566) };

	const auto before = player->GetLevel();
	raiseLevel(skills);
	const auto after = player->GetLevel();
	if (after <= before) {
		logger::warn("Level up: the game did not raise the level ({})", before);
		return false;
	}

	auto& perkPoints = player->GetGameStatsData().perkCount;
	if (perkPoints < 255) {
		++perkPoints;
	}

	auto*       av = player->AsActorValueOwner();
	const auto  gain = static_cast<float>(Gain());
	av->ModBaseActorValue(*attribute, gain);
	if (*attribute == AV::kStamina) {
		av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kPermanent, AV::kCarryWeight, CarryGain());
	}

	skills->AdvanceLevel(false);
	logger::info("Level up: {} to {}, +{} {}, {} perk point(s), XP {:.0f}/{:.0f}{}", before, after, gain, a_attribute, perkPoints,
		skills->data->xp, skills->data->levelThreshold, skills->CanLevelUp() ? "; another level is waiting" : "");
	return true;
}
