#include "protocol/items/AppearancesLoader.hpp"

#include <google/protobuf/stubs/common.h>

#include "appearances.pb.h"

namespace ttrace::protocol::items {

AppearancesLoader& AppearancesLoader::getInstance() {
	static AppearancesLoader instance;
	return instance;
}

bool AppearancesLoader::loadFromFile(const std::string& filePath) {
	spdlog::info("Loading appearances from: {}", filePath);

	// Abrir arquivo em modo binario
	std::fstream fileStream(filePath, std::ios::in | std::ios::binary);
	if (!fileStream.is_open()) {
		spdlog::error("Failed to open appearances file: {}", filePath);
		return false;
	}

	// Verificar versao do protobuf
	GOOGLE_PROTOBUF_VERIFY_VERSION;

	// Criar instancia de aparencias
	m_appearances = std::make_unique<tibia::protobuf::appearances::Appearances>();

	// Fazer parsing do arquivo binario
	if (!m_appearances->ParseFromIstream(&fileStream)) {
		spdlog::error("Failed to parse appearances file: {}", filePath);
		fileStream.close();
		m_appearances.reset();
		return false;
	}

	fileStream.close();
	m_loaded = true;

	spdlog::info("Appearances loaded successfully:");
	spdlog::info("  - Objects (items): {}", getObjectCount());
	spdlog::info("  - Outfits: {}", getOutfitCount());
	spdlog::info("  - Effects: {} (max ID: {})", getEffectCount(), getMaxEffectId());
	spdlog::info("  - Missiles: {} (max ID: {})", getMissileCount(), getMaxMissileId());

	return true;
}

const tibia::protobuf::appearances::Appearances* AppearancesLoader::getAppearances() const {
	return m_appearances.get();
}

uint32_t AppearancesLoader::getObjectCount() const {
	if (!m_appearances)
		return 0;
	return m_appearances->object_size();
}

uint32_t AppearancesLoader::getOutfitCount() const {
	if (!m_appearances)
		return 0;
	return m_appearances->outfit_size();
}

uint32_t AppearancesLoader::getEffectCount() const {
	if (!m_appearances)
		return 0;
	return m_appearances->effect_size();
}

uint32_t AppearancesLoader::getMissileCount() const {
	if (!m_appearances)
		return 0;
	return m_appearances->missile_size();
}

uint32_t AppearancesLoader::getMaxEffectId() const {
	if (!m_appearances)
		return 0;

	uint32_t maxId = 0;
	for (int i = 0; i < m_appearances->effect_size(); ++i) {
		const auto& effect = m_appearances->effect(i);
		if (effect.has_id() && effect.id() > maxId) {
			maxId = effect.id();
		}
	}

	return maxId;
}

uint32_t AppearancesLoader::getMaxMissileId() const {
	if (!m_appearances)
		return 0;

	uint32_t maxId = 0;
	for (int i = 0; i < m_appearances->missile_size(); ++i) {
		const auto& missile = m_appearances->missile(i);
		if (missile.has_id() && missile.id() > maxId) {
			maxId = missile.id();
		}
	}

	return maxId;
}

}  // namespace ttrace::protocol::items
