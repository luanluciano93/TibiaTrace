#pragma once

#include <cstdint>
#include <string>

#include "protocol/Position.hpp"

namespace ttrace::extractor {

using Position = ttrace::protocol::Position;

enum class CreatureType : uint8_t { Player = 0, Monster = 1, NPC = 2, Unknown = 3 };

struct Outfit {
	uint16_t lookType = 0;
	uint16_t lookTypeEx = 0;  // ID do Item quando usando item como outfit
	uint8_t lookHead = 0;
	uint8_t lookBody = 0;
	uint8_t lookLegs = 0;
	uint8_t lookFeet = 0;
	uint8_t lookAddons = 0;
	uint16_t lookMount = 0;
	uint8_t lookMountHead = 0;
	uint8_t lookMountBody = 0;
	uint8_t lookMountLegs = 0;
	uint8_t lookMountFeet = 0;

	bool hasOutfit() const { return lookType != 0 || lookTypeEx != 0; }
};

class Creature {
public:
	uint32_t id = 0;
	std::string name;
	Position position;       // Posicao atual (atualizada quando a criatura se move)
	Position spawnPosition;  // Posicao inicial de spawn (definida apenas uma vez, nunca atualizada)
	Outfit outfit;
	CreatureType type = CreatureType::Unknown;
	uint16_t health = 100;
	uint16_t speed = 200;
	uint8_t direction = 0;  // 0=Norte, 1=Leste, 2=Sul, 3=Oeste

	// Informacao de luz (do parsing do protocolo)
	uint8_t lightLevel = 0;  // Intensidade da luz (0-255)
	uint8_t lightColor = 0;  // Cor da luz

	// Campos de status (do parsing do protocolo)
	uint8_t skull = 0;   // Status PK (0=Nenhum, 1=Amarelo, 2=Verde, 3=Branco, 4=Vermelho, 5=Preto, 6=Laranja)
	uint8_t shield = 0;  // Escudo de party (0=Nenhum, 1-10=Numero do membro da party)
	uint8_t emblem = 0;  // Emblema de guild (0=Nenhum, 1=Aliado, 2=Inimigo, 3=Neutro, 4=Membro, 5=Outro)
	uint8_t icon = 0;    // Icone de status (veneno, haste, espadas, etc)
	uint8_t speechBubble =
	    0;  // Tipo de balao de fala (0=Nenhum, 1=Normal, 2=Comercio, 3=Quest, 4=QuestTrader, 5=Viajante, 7=Hireling)
	bool isUnpassable = false;  // Pode atravessar esta criatura?

	Creature() = default;

	explicit Creature(uint32_t id_) : id(id_) {}
};

}  // namespace ttrace::extractor
