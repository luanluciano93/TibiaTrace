#pragma once

#include <cstdint>

namespace ttrace::protocol {

/**
 * @brief Representa uma posicao 3D no mundo do jogo
 */
struct Position {
	uint16_t x{0};
	uint16_t y{0};
	uint8_t z{0};

	Position() = default;

	Position(uint16_t px, uint16_t py, uint8_t pz)
		: x(px), y(py), z(pz) {}

	bool operator==(const Position& other) const {
		return x == other.x && y == other.y && z == other.z;
	}

	bool operator!=(const Position& other) const {
		return !(*this == other);
	}
};

} // namespace ttrace::protocol
