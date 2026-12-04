#include "network/store/GameEndpointStore.hpp"

namespace {  // namespace anonimo (ligacao interna)

bool looksLikeHostPortObject(const nlohmann::json& objectJson, GameEndpointStore::Endpoint& endpoint) noexcept {
	if (!objectJson.is_object()) {
		spdlog::info("[looksLikeHostPortObject] Objeto JSON nao e um objeto.");
		return false;
	}

	auto getString = [&](const char* key, std::string& destination) noexcept {
		if (objectJson.contains(key) && objectJson[key].is_string()) {
			destination = objectJson[key].get<std::string>();
			spdlog::info("[looksLikeHostPortObject] Campo de string encontrado '{}'.", destination);
		}
	};

	auto getPort = [&](const char* key, uint16_t& destination) noexcept {
		if (!objectJson.contains(key)) {
			return;
		}

		const auto& value = objectJson[key];

		if (value.is_number_integer()) {
			int portNumber = value.get<int>();
			if (portNumber >= 0 && portNumber <= 65535) {
				destination = static_cast<uint16_t>(portNumber);
				spdlog::info("[looksLikeHostPortObject] Campo inteiro encontrado '{}' com valor '{}'.", key, portNumber);
			}
		} else if (value.is_string()) {
			try {
				int portNumber = std::stoi(value.get<std::string>());
				if (portNumber >= 0 && portNumber <= 65535) {
					destination = static_cast<uint16_t>(portNumber);
				}
			} catch (const std::invalid_argument& ia) {
				spdlog::info("[looksLikeHostPortObject] Erro ao analisar campo de string '{}' para numero inteiro: {}", key,
				             ia.what());
			} catch (const std::out_of_range& oor) {
				spdlog::info("[looksLikeHostPortObject] Erro ao analisar campo de string '{}' para numero inteiro: {}", key,
				             oor.what());
			}
		}
	};

	auto getWorldId = [&](const char* key, std::optional<int>& destination) noexcept {
		if (!objectJson.contains(key)) {
			return;
		}

		const auto& value = objectJson[key];
		if (value.is_number_integer()) {
			destination = value.get<int>();
			spdlog::info("[looksLikeHostPortObject] Campo inteiro encontrado '{}' com valor '{}'.", key, *destination);
		} else if (value.is_string()) {
			try {
				destination = std::stoi(value.get<std::string>());
			} catch (const std::invalid_argument& ia) {
				spdlog::info("[looksLikeHostPortObject] Erro ao analisar campo de string '{}' para numero inteiro: {}", key,
				             ia.what());
			} catch (const std::out_of_range& oor) {
				spdlog::info("[looksLikeHostPortObject] Erro ao analisar campo de string '{}' para numero inteiro: {}", key,
				             oor.what());
			}
		}
	};

	// Candidatos de host
	getString("host", endpoint.host);
	if (endpoint.host.empty())
		getString("ip", endpoint.host);
	if (endpoint.host.empty())
		getString("hostname", endpoint.host);
	if (endpoint.host.empty())
		getString("address", endpoint.host);
	if (endpoint.host.empty())
		getString("externaladdress", endpoint.host);
	if (endpoint.host.empty())
		getString("externaladdressunprotected", endpoint.host);
	if (endpoint.host.empty())
		getString("externaladdressprotected", endpoint.host);

	// Nome do mundo (opcional)
	if (endpoint.worldName.empty())
		getString("name", endpoint.worldName);
	if (!endpoint.worldId.has_value())
		getWorldId("id", endpoint.worldId);

	// Candidatos de porta
	getPort("port", endpoint.port);
	if (endpoint.port == 0)
		getPort("gameport", endpoint.port);
	if (endpoint.port == 0)
		getPort("game_port", endpoint.port);
	if (endpoint.port == 0)
		getPort("externalport", endpoint.port);
	if (endpoint.port == 0)
		getPort("externalportprotected", endpoint.port);
	if (endpoint.port == 0)
		getPort("externalportunprotected", endpoint.port);

	return !endpoint.host.empty() && endpoint.port != 0;
}

}  // namespace

namespace {

std::optional<int> getPreferredWorldIdFromCharacters(const nlohmann::json& playdata) {
	if (!playdata.contains("characters") || !playdata["characters"].is_array()) {
		return std::nullopt;
	}

	const auto& characters = playdata["characters"];
	const nlohmann::json* selectedCharacter = nullptr;

	for (const auto& character : characters) {
		if (character.is_object() && character.contains("ismaincharacter") && character["ismaincharacter"].is_boolean()) {
			if (character["ismaincharacter"].get<bool>()) {
				selectedCharacter = &character;
				break;
			}
		}
	}

	if (!selectedCharacter && characters.size() == 1) {
		selectedCharacter = &characters.front();
	}

	if (!selectedCharacter || !selectedCharacter->contains("worldid")) {
		return std::nullopt;
	}

	const auto& worldIdValue = (*selectedCharacter)["worldid"];
	if (worldIdValue.is_number_integer()) {
		return worldIdValue.get<int>();
	}
	if (worldIdValue.is_string()) {
		try {
			return std::stoi(worldIdValue.get<std::string>());
		} catch (const std::invalid_argument&) {
			return std::nullopt;
		} catch (const std::out_of_range&) {
			return std::nullopt;
		}
	}

	return std::nullopt;
}

}  // namespace

void GameEndpointStore::extractEndpointFromWorldObject(const nlohmann::json& world, std::vector<Endpoint>& output) {
	Endpoint endpoint;
	try {
		if (looksLikeHostPortObject(world, endpoint)) {
			spdlog::info("[extractEndpointFromWorldObject] Objeto WORLD analisado = {} / {} / {}.", endpoint.host,
			             endpoint.port, endpoint.worldName);
			output.push_back(std::move(endpoint));
		}
	} catch (const std::exception& e) {
		spdlog::error("[extractEndpointFromWorldObject] Objeto WORLD analisado causou excecao: {}", e.what());
	}
}

void GameEndpointStore::collectEndpointsRecursively(const nlohmann::json& jsonObj, std::vector<Endpoint>& output) {
	if (jsonObj.is_object()) {
		try {
			extractEndpointFromWorldObject(jsonObj, output);
		} catch (const std::exception& e) {
			spdlog::error("[{}] Erro ao parsear objeto WORLD: {}", __FUNCTION__, e.what());
		}

		for (auto it = jsonObj.begin(); it != jsonObj.end(); ++it) {
			const auto& value = it.value();
			if (value.is_object() || value.is_array()) {
				try {
					spdlog::info("[{}] Objeto/matriz encontrado dentro do objeto, recursivamente com val = {}.", __FUNCTION__,
					             value.dump());
					collectEndpointsRecursively(value, output);
				} catch (const std::exception& e) {
					spdlog::error("[{}] Erro ao recursivamente processar objeto/matriz: {}.", __FUNCTION__, e.what());
				}
			}
		}
	} else if (jsonObj.is_array()) {
		for (const auto& value : jsonObj) {
			if (value.is_object() || value.is_array()) {
				try {
					collectEndpointsRecursively(value, output);
				} catch (const std::exception& e) {
					spdlog::error("[{}] Erro ao recursivamente processar objeto/matriz dentro de matriz: {}.", __FUNCTION__,
					              e.what());
				}
			}
		}
	}
}

int GameEndpointStore::updateFromLoginJson(const nlohmann::json& jsonLogin) {
	m_endpointsVector.clear();
	m_preferredWorldId.reset();

	// 1) Caminhos comuns no JSON
	if (jsonLogin.is_object()) {
		if (jsonLogin.contains("playdata") && jsonLogin["playdata"].is_object()) {
			const nlohmann::json& playdata = jsonLogin["playdata"];

			m_preferredWorldId = getPreferredWorldIdFromCharacters(playdata);

			if (playdata.contains("worlds") && playdata["worlds"].is_array()) {
				for (const auto& world : playdata["worlds"]) {
					extractEndpointFromWorldObject(world, m_endpointsVector);
				}
			}

			if (playdata.contains("world") && playdata["world"].is_object()) {
				const auto& world = playdata["world"];
				extractEndpointFromWorldObject(world, m_endpointsVector);
			}
		}

		if (m_endpointsVector.empty()) {
			if (jsonLogin.contains("worlds") && jsonLogin["worlds"].is_array()) {
				for (const auto& world : jsonLogin["worlds"]) {
					extractEndpointFromWorldObject(world, m_endpointsVector);
				}
			}

			if (jsonLogin.contains("world") && jsonLogin["world"].is_object()) {
				const auto& world = jsonLogin["world"];
				extractEndpointFromWorldObject(world, m_endpointsVector);
			}
		}
	}

	// 2) fallback: varredura profunda geral (deep scan)
	if (m_endpointsVector.empty()) {
		spdlog::info("[{}] Usando fallback de varredura profunda (deepScan).", __FUNCTION__);
		collectEndpointsRecursively(jsonLogin, m_endpointsVector);
	}

	// Deduplicacao por (host, porta, worldId): worlds distintos podem compartilhar
	// o mesmo host:porta atras de um load balancer da CipSoft (ex.: Wintera e Zunera
	// ambos em prod-lb-na.tibia.com:7171). Incluir worldId preserva esses worlds.
	std::sort(m_endpointsVector.begin(), m_endpointsVector.end(), [](const Endpoint& a, const Endpoint& b) {
		if (a.host != b.host) {
			return a.host < b.host;
		}
		if (a.port != b.port) {
			return a.port < b.port;
		}
		return a.worldId < b.worldId;
	});

	m_endpointsVector.erase(std::unique(m_endpointsVector.begin(), m_endpointsVector.end(),
	                                    [](const Endpoint& a, const Endpoint& b) {
		                                    return a.host == b.host && a.port == b.port && a.worldId == b.worldId;
	                                    }),
	                        m_endpointsVector.end());

	spdlog::debug("[{}] WORLDS encontrados: {}.", __FUNCTION__, m_endpointsVector.size());

	for (const auto& endpointVector : m_endpointsVector) {
		spdlog::debug("[{}]   World: {} | Host: {} | Port: {}", __FUNCTION__,
		              endpointVector.worldName.empty() ? "?" : endpointVector.worldName, endpointVector.host,
		              endpointVector.port);
	}

	if (m_preferredWorldId.has_value()) {
		spdlog::debug("[{}] WorldId preferido detectado = {}.", __FUNCTION__, *m_preferredWorldId);
	}

	return static_cast<int>(m_endpointsVector.size());
}

std::optional<GameEndpointStore::Endpoint> GameEndpointStore::selectPrimaryEndpoint() const {
	if (m_endpointsVector.empty()) {
		spdlog::info("[{}] Nenhum WORLD encontrado.", __FUNCTION__);
		return std::nullopt;
	}

	if (m_preferredWorldId.has_value()) {
		auto it = std::find_if(m_endpointsVector.begin(), m_endpointsVector.end(), [this](const Endpoint& endpoint) {
			return endpoint.worldId.has_value() && endpoint.worldId.value() == m_preferredWorldId.value();
		});
		if (it != m_endpointsVector.end()) {
			spdlog::debug("Conexao TCP real para o servidor (worldId {}) em {}:{}.", *m_preferredWorldId, it->host, it->port);
			return *it;
		}
	}

	spdlog::debug("Conexao TCP real para o servidor em {}:{}.", m_endpointsVector.front().host,
	              m_endpointsVector.front().port);

	return m_endpointsVector.front();
}
