#pragma once

#include <cstdint>
#include <map>
#include <string>

namespace ttrace::extractor {

/**
 * Mapeia nomes/tipos de criaturas para seus efeitos sonoros correspondentes.
 * Baseado no enum ESoundEffectType do sounds-common.proto.
 *
 * Referencia de IDs de som:
 * - Sons de bark (ruido de criatura): 2500-2544
 * - Sons de morte: 2600-2644
 */
struct CreatureSoundInfo {
	uint32_t barkSoundId = 0;   // Som de ruido da criatura
	uint32_t deathSoundId = 0;  // Som de morte
	std::string category;       // Nome da categoria (ex.: "Demon", "Dragon")
};

/**
 * Classe auxiliar para mapear tipos de criaturas aos seus sons.
 * Usa correspondencia de padroes em nomes comuns de criaturas.
 */
class CreatureSoundMapper {
public:
	/**
	 * Obter informacoes de som de uma criatura baseado no nome.
	 * Usa correspondencia de padroes em nomes comuns de criaturas.
	 */
	static CreatureSoundInfo getSoundByName(const std::string& creatureName);

	/**
	 * Obter categoria da criatura a partir do nome (ex.: "Demon Lord" -> "Demon")
	 */
	static std::string getCategoryFromName(const std::string& creatureName);

private:
	// IDs de tipo de efeito sonoro do sounds-common.proto
	enum ESoundEffectType : uint32_t {
		// Sons de bark (ruido de criatura)
		SOUND_EFFECT_TYPE_AmphibicBark = 2500,
		SOUND_EFFECT_TYPE_AquaticBeastBark = 2501,
		SOUND_EFFECT_TYPE_AquaticCritterBark = 2502,
		SOUND_EFFECT_TYPE_AquaticDeeplingBark = 2503,
		SOUND_EFFECT_TYPE_AquaticQuaraBark = 2504,
		SOUND_EFFECT_TYPE_BirdBark = 2505,
		SOUND_EFFECT_TYPE_ConstructBark = 2506,
		SOUND_EFFECT_TYPE_DemonBark = 2507,
		SOUND_EFFECT_TYPE_DragonBark = 2508,
		SOUND_EFFECT_TYPE_ElementalEarthBark = 2509,
		SOUND_EFFECT_TYPE_ElementalEnergyBark = 2510,
		SOUND_EFFECT_TYPE_ElementalFireBark = 2511,
		SOUND_EFFECT_TYPE_ElementalWaterBark = 2512,
		SOUND_EFFECT_TYPE_ExtraDimensionalBeastBark = 2513,
		SOUND_EFFECT_TYPE_ExtraDimensionalEnergyBark = 2514,
		SOUND_EFFECT_TYPE_ExtraDimensionalHorrorBark = 2515,
		SOUND_EFFECT_TYPE_FeyBark = 2516,
		SOUND_EFFECT_TYPE_GiantBark = 2517,
		SOUND_EFFECT_TYPE_HumanFemaleBark = 2518,
		SOUND_EFFECT_TYPE_HumanMaleBark = 2519,
		SOUND_EFFECT_TYPE_HumanoidGoblinBark = 2520,
		SOUND_EFFECT_TYPE_HumanoidOrcBark = 2521,
		SOUND_EFFECT_TYPE_LycanthropeBark = 2522,
		SOUND_EFFECT_TYPE_MagicalEnergyBark = 2523,
		SOUND_EFFECT_TYPE_MagicalHorrorBark = 2524,
		SOUND_EFFECT_TYPE_MammalBearBark = 2525,
		SOUND_EFFECT_TYPE_MammalCritterBark = 2526,
		SOUND_EFFECT_TYPE_MammalDogBark = 2527,
		SOUND_EFFECT_TYPE_MammalElephantBark = 2528,
		SOUND_EFFECT_TYPE_MammalFeralBark = 2529,
		SOUND_EFFECT_TYPE_MammalHorseBark = 2530,
		SOUND_EFFECT_TYPE_MammalMammothBark = 2531,
		SOUND_EFFECT_TYPE_MonsterBark = 2532,
		SOUND_EFFECT_TYPE_PhantomBark = 2533,
		SOUND_EFFECT_TYPE_PlantBark = 2534,
		SOUND_EFFECT_TYPE_ReptileLargeBark = 2535,
		SOUND_EFFECT_TYPE_ReptileSmallBark = 2536,
		SOUND_EFFECT_TYPE_SlimeBark = 2537,
		SOUND_EFFECT_TYPE_UndeadBark = 2538,
		SOUND_EFFECT_TYPE_VerminCritterBark = 2539,
		SOUND_EFFECT_TYPE_VerminInsectBark = 2540,
		SOUND_EFFECT_TYPE_VerminRotwormBark = 2541,
		SOUND_EFFECT_TYPE_HumanSageBark = 2542,
		SOUND_EFFECT_TYPE_HumanCroneBark = 2543,
		SOUND_EFFECT_TYPE_ApeBark = 2544,

		// Sons de morte
		SOUND_EFFECT_TYPE_AmphibicDeath = 2600,
		SOUND_EFFECT_TYPE_AquaticBeastDeath = 2601,
		SOUND_EFFECT_TYPE_AquaticCritterDeath = 2602,
		SOUND_EFFECT_TYPE_AquaticDeeplingDeath = 2603,
		SOUND_EFFECT_TYPE_AquaticQuaraDeath = 2604,
		SOUND_EFFECT_TYPE_BirdDeath = 2605,
		SOUND_EFFECT_TYPE_ConstructDeath = 2606,
		SOUND_EFFECT_TYPE_DemonDeath = 2607,
		SOUND_EFFECT_TYPE_DragonDeath = 2608,
		SOUND_EFFECT_TYPE_ElementalEarthDeath = 2609,
		SOUND_EFFECT_TYPE_ElementalEnergyDeath = 2610,
		SOUND_EFFECT_TYPE_ElementalFireDeath = 2611,
		SOUND_EFFECT_TYPE_ElementalWaterDeath = 2612,
		SOUND_EFFECT_TYPE_ExtraDimensionalBeastDeath = 2613,
		SOUND_EFFECT_TYPE_ExtraDimensionalEnergyDeath = 2614,
		SOUND_EFFECT_TYPE_ExtraDimensionalHorrorDeath = 2615,
		SOUND_EFFECT_TYPE_FeyDeath = 2616,
		SOUND_EFFECT_TYPE_GiantDeath = 2617,
		SOUND_EFFECT_TYPE_HumanFemaleDeath = 2618,
		SOUND_EFFECT_TYPE_HumanMaleDeath = 2619,
		SOUND_EFFECT_TYPE_HumanoidGoblinDeath = 2620,
		SOUND_EFFECT_TYPE_HumanoidOrcDeath = 2621,
		SOUND_EFFECT_TYPE_LycanthropeDeath = 2622,
		SOUND_EFFECT_TYPE_MagicalEnergyDeath = 2623,
		SOUND_EFFECT_TYPE_MagicalHorrorDeath = 2624,
		SOUND_EFFECT_TYPE_MammalBearDeath = 2625,
		SOUND_EFFECT_TYPE_MammalCritterDeath = 2626,
		SOUND_EFFECT_TYPE_MammalDogDeath = 2627,
		SOUND_EFFECT_TYPE_MammalElephantDeath = 2628,
		SOUND_EFFECT_TYPE_MammalFeralDeath = 2629,
		SOUND_EFFECT_TYPE_MammalHorseDeath = 2630,
		SOUND_EFFECT_TYPE_MammalMammothDeath = 2631,
		SOUND_EFFECT_TYPE_MonsterDeath = 2632,
		SOUND_EFFECT_TYPE_PhantomDeath = 2633,
		SOUND_EFFECT_TYPE_PlantDeath = 2634,
		SOUND_EFFECT_TYPE_ReptileLargeDeath = 2635,
		SOUND_EFFECT_TYPE_ReptileSmallDeath = 2636,
		SOUND_EFFECT_TYPE_SlimeDeath = 2637,
		SOUND_EFFECT_TYPE_UndeadDeath = 2638,
		SOUND_EFFECT_TYPE_VerminCritterDeath = 2639,
		SOUND_EFFECT_TYPE_VerminInsectDeath = 2640,
		SOUND_EFFECT_TYPE_VerminRotwormDeath = 2641,
		SOUND_EFFECT_TYPE_HumanSageDeath = 2642,
		SOUND_EFFECT_TYPE_HumanCroneDeath = 2643,
		SOUND_EFFECT_TYPE_ApeDeath = 2644,
	};
};

}  // namespace ttrace::extractor
