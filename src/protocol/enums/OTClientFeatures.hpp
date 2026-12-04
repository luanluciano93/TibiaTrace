#pragma once

#include <cstdint>

namespace ttrace::protocol::enums {

/**
 * @brief Funcionalidades CUSTOMIZADAS de Jogo do OTClient
 *
 * Estas sao funcionalidades CUSTOMIZADAS/ESTENDIDAS especificas do OTClient (OpenTibia Client),
 * NAO fazem parte do protocolo oficial do Tibia. Adicionam melhorias visuais como
 * asas, auras, efeitos e shaders que nao estao presentes no cliente vanilla.
 *
 * Estes IDs de funcionalidade sao enviados por servidores compativeis com OTClient no pacote
 * SERVER_FEATURES (0x43) para indicar quais funcionalidades customizadas opcionais estao habilitadas.
 *
 * Referencia: mehah/otclient src/client/const.h (linhas 438-566)
 * @see https://github.com/mehah/otclient
 */
enum class OTClientFeature : uint16_t {
	// Efeitos Visuais - Extensoes CUSTOMIZADAS do OTClient
	OTC_GameCreatureAttachedEffect = 103,  // Efeitos customizados acoplados em criaturas
	OTC_GameItemShader = 101,              // Efeitos de shader customizados em itens
	OTC_GameCreatureShader = 102,          // Efeitos de shader customizados em criaturas
	OTC_GameEnhancedAnimations = 59,       // Suporte a animacoes aprimoradas
	OTC_GameOGLInformation = 60,           // Exibicao de informacoes OpenGL

	/**
	 * Asas, Auras, Efeitos, Shader - Funcionalidade CUSTOMIZADA principal para extensoes de outfit
	 * Quando esta funcionalidade esta habilitada, pacotes de outfit incluem 4 campos adicionais:
	 * - uint16_t wings
	 * - uint16_t aura
	 * - uint16_t effects
	 * - string shader
	 */
	OTC_GameWingsAurasEffectsShader = 118,

	// Adicionar mais funcionalidades CUSTOMIZADAS do OTClient conforme necessario
};

}  // namespace ttrace::protocol::enums
