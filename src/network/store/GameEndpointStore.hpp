#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

class GameEndpointStore {
public:
	struct Endpoint {
		std::string host;
		uint16_t port = 0;
		std::string worldName;
		std::optional<int> worldId;
	};

	// Atualiza os endpoints coletados a partir do JSON de resposta do login
	int updateFromLoginJson(const nlohmann::json& loginResponseJson);

	// Seleciona o endpoint primario usado pelo TcpProxy
	std::optional<Endpoint> selectPrimaryEndpoint() const;

private:
	static void extractEndpointFromWorldObject(const nlohmann::json& worldJson, std::vector<Endpoint>& endpoints);
	static void collectEndpointsRecursively(const nlohmann::json& jsonNode, std::vector<Endpoint>& endpoints);

	std::vector<Endpoint> m_endpointsVector;
	std::optional<int> m_preferredWorldId;
};
