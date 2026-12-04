#pragma once

#include <mutex>
#include <unordered_set>

#include "enums/OTClientFeatures.hpp"

namespace ttrace::protocol {

/**
 * @brief Gerencia funcionalidades CUSTOMIZADAS do OTClient habilitadas pelo servidor
 *
 * Este singleton rastreia quais funcionalidades CUSTOMIZADAS/ESTENDIDAS foram habilitadas via
 * pacote SERVER_FEATURES (0x43). Sao funcionalidades especificas do OTClient que
 * estendem o protocolo vanilla do Tibia com melhorias visuais como asas,
 * auras, efeitos e shaders.
 *
 * As funcionalidades controlam campos opcionais de pacotes que NAO estao presentes nos
 * clientes oficiais do Tibia. O parser deve verificar se uma funcionalidade esta habilitada antes
 * de tentar ler campos opcionais.
 *
 * Thread-safe para cenarios multi-sessao.
 *
 * @note Estas sao funcionalidades CUSTOMIZADAS para OTClient, nao funcionalidades oficiais do Tibia
 * @see Enum OTClientFeature para funcionalidades customizadas disponiveis
 */
class OTClientFeatureManager {
public:
	static OTClientFeatureManager& getInstance() {
		static OTClientFeatureManager instance;
		return instance;
	}

	// Deletar construtor de copia e atribuicao
	OTClientFeatureManager(const OTClientFeatureManager&) = delete;
	OTClientFeatureManager& operator=(const OTClientFeatureManager&) = delete;

	/**
	 * @brief Habilitar uma funcionalidade CUSTOMIZADA do OTClient
	 * @param feature A funcionalidade customizada a habilitar
	 */
	void enableFeature(enums::OTClientFeature feature) {
		std::lock_guard<std::mutex> lock(mutex_);
		enabledFeatures_.insert(static_cast<uint16_t>(feature));
	}

	/**
	 * @brief Desabilitar uma funcionalidade CUSTOMIZADA do OTClient
	 * @param feature A funcionalidade customizada a desabilitar
	 */
	void disableFeature(enums::OTClientFeature feature) {
		std::lock_guard<std::mutex> lock(mutex_);
		enabledFeatures_.erase(static_cast<uint16_t>(feature));
	}

	/**
	 * @brief Verificar se uma funcionalidade CUSTOMIZADA do OTClient esta habilitada
	 * @param feature A funcionalidade customizada a verificar
	 * @return verdadeiro se habilitada, falso caso contrario
	 */
	bool isFeatureEnabled(enums::OTClientFeature feature) const {
		std::lock_guard<std::mutex> lock(mutex_);
		return enabledFeatures_.contains(static_cast<uint16_t>(feature));
	}

	/**
	 * @brief Limpar todas as funcionalidades CUSTOMIZADAS habilitadas
	 *
	 * Deve ser chamado ao iniciar uma nova sessao/gravacao para resetar
	 * o estado das funcionalidades customizadas do OTClient.
	 */
	void reset() {
		std::lock_guard<std::mutex> lock(mutex_);
		enabledFeatures_.clear();
	}

	/**
	 * @brief Obter contagem de funcionalidades CUSTOMIZADAS do OTClient habilitadas
	 */
	size_t getEnabledCount() const {
		std::lock_guard<std::mutex> lock(mutex_);
		return enabledFeatures_.size();
	}

private:
	OTClientFeatureManager() = default;
	~OTClientFeatureManager() = default;

	mutable std::mutex mutex_;
	std::unordered_set<uint16_t> enabledFeatures_;
};

}  // namespace ttrace::protocol
