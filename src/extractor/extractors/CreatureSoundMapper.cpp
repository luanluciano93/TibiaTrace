#include "extractor/extractors/CreatureSoundMapper.hpp"

#include "utils/StringUtils.hpp"

namespace ttrace::extractor {

namespace {

using ttrace::utils::strings::toLower;

// Verificar se o nome contem substring (sem diferenciar maiusculas/minusculas)
bool containsIgnoreCase(const std::string& name, const std::string& substr) {
	return toLower(name).find(toLower(substr)) != std::string::npos;
}

}  // namespace

CreatureSoundInfo CreatureSoundMapper::getSoundByName(const std::string& creatureName) {
	CreatureSoundInfo info;
	std::string name = toLower(creatureName);

	// Demonios
	if (containsIgnoreCase(name, "demon") || containsIgnoreCase(name, "devil") || containsIgnoreCase(name, "hellspawn") ||
	    containsIgnoreCase(name, "juggernaut") || containsIgnoreCase(name, "destroyer") ||
	    containsIgnoreCase(name, "infernal") || containsIgnoreCase(name, "hellfire") ||
	    containsIgnoreCase(name, "fury")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_DemonBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_DemonDeath;
		info.category = "Demon";
		return info;
	}

	// Dragoes
	if (containsIgnoreCase(name, "dragon") || containsIgnoreCase(name, "wyrm") || containsIgnoreCase(name, "draken") ||
	    containsIgnoreCase(name, "hydra") || containsIgnoreCase(name, "wyvern") ||
	    containsIgnoreCase(name, "serpent spawn")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_DragonBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_DragonDeath;
		info.category = "Dragon";
		return info;
	}

	// Mortos-vivos
	if (containsIgnoreCase(name, "skeleton") || containsIgnoreCase(name, "zombie") || containsIgnoreCase(name, "ghoul") ||
	    containsIgnoreCase(name, "mummy") || containsIgnoreCase(name, "lich") || containsIgnoreCase(name, "vampire") ||
	    containsIgnoreCase(name, "undead") || containsIgnoreCase(name, "wight") || containsIgnoreCase(name, "bonelord") ||
	    containsIgnoreCase(name, "crypt") || containsIgnoreCase(name, "spectre") || containsIgnoreCase(name, "wraith")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_UndeadBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_UndeadDeath;
		info.category = "Undead";
		return info;
	}

	// Fantasmas/Espectros
	if (containsIgnoreCase(name, "ghost") || containsIgnoreCase(name, "phantom") || containsIgnoreCase(name, "banshee") ||
	    containsIgnoreCase(name, "spirit") || containsIgnoreCase(name, "haunt") ||
	    containsIgnoreCase(name, "poltergeist")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_PhantomBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_PhantomDeath;
		info.category = "Phantom";
		return info;
	}

	// Orques
	if (containsIgnoreCase(name, "orc") || containsIgnoreCase(name, "ork")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_HumanoidOrcBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_HumanoidOrcDeath;
		info.category = "Orc";
		return info;
	}

	// Goblins
	if (containsIgnoreCase(name, "goblin") || containsIgnoreCase(name, "hobgoblin")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_HumanoidGoblinBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_HumanoidGoblinDeath;
		info.category = "Goblin";
		return info;
	}

	// Gigantes
	if (containsIgnoreCase(name, "giant") || containsIgnoreCase(name, "cyclops") || containsIgnoreCase(name, "titan") ||
	    containsIgnoreCase(name, "behemoth") || containsIgnoreCase(name, "colossus") ||
	    containsIgnoreCase(name, "troll")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_GiantBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_GiantDeath;
		info.category = "Giant";
		return info;
	}

	// Elementais - Terra
	if (containsIgnoreCase(name, "earth elemental") || containsIgnoreCase(name, "stone golem") ||
	    containsIgnoreCase(name, "clay guardian") || containsIgnoreCase(name, "massive earth") ||
	    containsIgnoreCase(name, "mud golem")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_ElementalEarthBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_ElementalEarthDeath;
		info.category = "Elemental Earth";
		return info;
	}

	// Elementais - Fogo
	if (containsIgnoreCase(name, "fire elemental") || containsIgnoreCase(name, "fire devil") ||
	    containsIgnoreCase(name, "hellhound") || containsIgnoreCase(name, "flame") || containsIgnoreCase(name, "lava") ||
	    containsIgnoreCase(name, "magma")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_ElementalFireBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_ElementalFireDeath;
		info.category = "Elemental Fire";
		return info;
	}

	// Elementais - Agua
	if (containsIgnoreCase(name, "water elemental") || containsIgnoreCase(name, "ice") ||
	    containsIgnoreCase(name, "frost") || containsIgnoreCase(name, "blizzard")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_ElementalWaterBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_ElementalWaterDeath;
		info.category = "Elemental Water";
		return info;
	}

	// Elementais - Energia
	if (containsIgnoreCase(name, "energy elemental") || containsIgnoreCase(name, "sparkion") ||
	    containsIgnoreCase(name, "electric")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_ElementalEnergyBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_ElementalEnergyDeath;
		info.category = "Elemental Energy";
		return info;
	}

	// Construtos/Golems
	if (containsIgnoreCase(name, "golem") || containsIgnoreCase(name, "automaton") ||
	    containsIgnoreCase(name, "construct") || containsIgnoreCase(name, "walker") ||
	    containsIgnoreCase(name, "iron") && !containsIgnoreCase(name, "ironblight")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_ConstructBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_ConstructDeath;
		info.category = "Construct";
		return info;
	}

	// Ursos
	if (containsIgnoreCase(name, "bear") || containsIgnoreCase(name, "werebear")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_MammalBearBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_MammalBearDeath;
		info.category = "Bear";
		return info;
	}

	// Caes/Lobos
	if (containsIgnoreCase(name, "wolf") || containsIgnoreCase(name, "dog") || containsIgnoreCase(name, "warg") ||
	    containsIgnoreCase(name, "hound") || containsIgnoreCase(name, "werewolf")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_MammalDogBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_MammalDogDeath;
		info.category = "Canine";
		return info;
	}

	// Cavalos
	if (containsIgnoreCase(name, "horse") || containsIgnoreCase(name, "unicorn") ||
	    containsIgnoreCase(name, "nightmare") || containsIgnoreCase(name, "undead cavalier")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_MammalHorseBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_MammalHorseDeath;
		info.category = "Horse";
		return info;
	}

	// Licantropos
	if (containsIgnoreCase(name, "lycanthrope") || containsIgnoreCase(name, "werecreature") ||
	    containsIgnoreCase(name, "werefox") || containsIgnoreCase(name, "werehyaena") ||
	    containsIgnoreCase(name, "wereboar") || containsIgnoreCase(name, "werebadger")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_LycanthropeBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_LycanthropeDeath;
		info.category = "Lycanthrope";
		return info;
	}

	// Insetos
	if (containsIgnoreCase(name, "spider") || containsIgnoreCase(name, "wasp") || containsIgnoreCase(name, "beetle") ||
	    containsIgnoreCase(name, "scarab") || containsIgnoreCase(name, "ant") || containsIgnoreCase(name, "larva") ||
	    containsIgnoreCase(name, "insect") || containsIgnoreCase(name, "bug") || containsIgnoreCase(name, "scorpion") ||
	    containsIgnoreCase(name, "crawler")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_VerminInsectBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_VerminInsectDeath;
		info.category = "Insect";
		return info;
	}

	// Rotworms
	if (containsIgnoreCase(name, "rotworm") || containsIgnoreCase(name, "carrion")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_VerminRotwormBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_VerminRotwormDeath;
		info.category = "Rotworm";
		return info;
	}

	// Gosmas
	if (containsIgnoreCase(name, "slime") || containsIgnoreCase(name, "blob") || containsIgnoreCase(name, "ooze") ||
	    containsIgnoreCase(name, "defiler")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_SlimeBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_SlimeDeath;
		info.category = "Slime";
		return info;
	}

	// Plantas
	if (containsIgnoreCase(name, "plant") || containsIgnoreCase(name, "carniphila") ||
	    containsIgnoreCase(name, "flower") || containsIgnoreCase(name, "thorn") || containsIgnoreCase(name, "wood") ||
	    containsIgnoreCase(name, "treeling")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_PlantBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_PlantDeath;
		info.category = "Plant";
		return info;
	}

	// Repteis - Grandes
	if (containsIgnoreCase(name, "lizard") || containsIgnoreCase(name, "crocodile") ||
	    containsIgnoreCase(name, "tortoise") || containsIgnoreCase(name, "terrapin")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_ReptileLargeBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_ReptileLargeDeath;
		info.category = "Reptile";
		return info;
	}

	// Repteis - Pequenos (cobras)
	if (containsIgnoreCase(name, "snake") || containsIgnoreCase(name, "cobra") ||
	    containsIgnoreCase(name, "serpent") && !containsIgnoreCase(name, "spawn")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_ReptileSmallBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_ReptileSmallDeath;
		info.category = "Snake";
		return info;
	}

	// Passaros
	if (containsIgnoreCase(name, "bird") || containsIgnoreCase(name, "parrot") || containsIgnoreCase(name, "raven") ||
	    containsIgnoreCase(name, "eagle") || containsIgnoreCase(name, "terror bird") ||
	    containsIgnoreCase(name, "vulture") || containsIgnoreCase(name, "owl") || containsIgnoreCase(name, "seagull")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_BirdBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_BirdDeath;
		info.category = "Bird";
		return info;
	}

	// Anfibios
	if (containsIgnoreCase(name, "frog") || containsIgnoreCase(name, "toad") || containsIgnoreCase(name, "salamander")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_AmphibicBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_AmphibicDeath;
		info.category = "Amphibic";
		return info;
	}

	// Aquaticos - Quara
	if (containsIgnoreCase(name, "quara")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_AquaticQuaraBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_AquaticQuaraDeath;
		info.category = "Quara";
		return info;
	}

	// Aquaticos - Deepling
	if (containsIgnoreCase(name, "deepling")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_AquaticDeeplingBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_AquaticDeeplingDeath;
		info.category = "Deepling";
		return info;
	}

	// Criaturas feeericas
	if (containsIgnoreCase(name, "fairy") || containsIgnoreCase(name, "pixie") || containsIgnoreCase(name, "nymph") ||
	    containsIgnoreCase(name, "dryad") || containsIgnoreCase(name, "elf") || containsIgnoreCase(name, "faun") ||
	    containsIgnoreCase(name, "swan maiden") || containsIgnoreCase(name, "pooka")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_FeyBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_FeyDeath;
		info.category = "Fey";
		return info;
	}

	// Primatas
	if (containsIgnoreCase(name, "ape") || containsIgnoreCase(name, "kongra") || containsIgnoreCase(name, "merlkin") ||
	    containsIgnoreCase(name, "sibang")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_ApeBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_ApeDeath;
		info.category = "Ape";
		return info;
	}

	// Mamutes
	if (containsIgnoreCase(name, "mammoth")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_MammalMammothBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_MammalMammothDeath;
		info.category = "Mammoth";
		return info;
	}

	// Elefantes
	if (containsIgnoreCase(name, "elephant") || containsIgnoreCase(name, "mastodon")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_MammalElephantBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_MammalElephantDeath;
		info.category = "Elephant";
		return info;
	}

	// Horror Magico
	if (containsIgnoreCase(name, "nightmare") || containsIgnoreCase(name, "horror") ||
	    containsIgnoreCase(name, "nightmare scion") || containsIgnoreCase(name, "dark torturer")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_MagicalHorrorBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_MagicalHorrorDeath;
		info.category = "Magical Horror";
		return info;
	}

	// Extradimensional
	if (containsIgnoreCase(name, "reality reaver") || containsIgnoreCase(name, "breach") ||
	    containsIgnoreCase(name, "anomaly") || containsIgnoreCase(name, "silencer") ||
	    containsIgnoreCase(name, "ripper specter") || containsIgnoreCase(name, "burster")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_ExtraDimensionalHorrorBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_ExtraDimensionalHorrorDeath;
		info.category = "Extra Dimensional";
		return info;
	}

	// NPCs humanos (nomes ou padroes femininos)
	if (containsIgnoreCase(name, "amazon") || containsIgnoreCase(name, "banshee") || containsIgnoreCase(name, "witch") ||
	    containsIgnoreCase(name, "valkyrie") || containsIgnoreCase(name, "priestess") ||
	    containsIgnoreCase(name, "siren") || containsIgnoreCase(name, "naga")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_HumanFemaleBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_HumanFemaleDeath;
		info.category = "Human Female";
		return info;
	}

	// NPCs humanos (padroes masculinos)
	if (containsIgnoreCase(name, "knight") || containsIgnoreCase(name, "warrior") ||
	    containsIgnoreCase(name, "barbarian") || containsIgnoreCase(name, "hero") ||
	    containsIgnoreCase(name, "assassin") || containsIgnoreCase(name, "pirate") ||
	    containsIgnoreCase(name, "hunter") || containsIgnoreCase(name, "bandit") || containsIgnoreCase(name, "thief") ||
	    containsIgnoreCase(name, "outlaw") || containsIgnoreCase(name, "monk") ||
	    containsIgnoreCase(name, "dark") && containsIgnoreCase(name, "magician") ||
	    containsIgnoreCase(name, "necromancer")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_HumanMaleBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_HumanMaleDeath;
		info.category = "Human Male";
		return info;
	}

	// Sabio (humano velho e sabio)
	if (containsIgnoreCase(name, "sage") || containsIgnoreCase(name, "sorcerer") || containsIgnoreCase(name, "warlock") ||
	    containsIgnoreCase(name, "archmage")) {
		info.barkSoundId = SOUND_EFFECT_TYPE_HumanSageBark;
		info.deathSoundId = SOUND_EFFECT_TYPE_HumanSageDeath;
		info.category = "Human Sage";
		return info;
	}

	// Padrao: Monstro Generico
	info.barkSoundId = SOUND_EFFECT_TYPE_MonsterBark;
	info.deathSoundId = SOUND_EFFECT_TYPE_MonsterDeath;
	info.category = "Monster";
	return info;
}

std::string CreatureSoundMapper::getCategoryFromName(const std::string& creatureName) {
	CreatureSoundInfo info = getSoundByName(creatureName);
	return info.category;
}

}  // namespace ttrace::extractor
