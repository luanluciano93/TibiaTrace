#pragma once

#include <cstdint>
#include <memory>
#include <string>

namespace tibia {
namespace protobuf {
namespace appearances {
class Appearances;
}
}  // namespace protobuf
}  // namespace tibia

namespace ttrace::protocol::items {

/**
 * @brief Carrega e gerencia dados de aparencias do cliente Tibia usando protobuf
 *
 * Esta classe e responsavel por carregar o arquivo appearances.dat do
 * cliente Tibia, que contem todas as definicoes de itens, outfits, efeitos e misseis
 * em formato protobuf.
 */
class AppearancesLoader {
public:
	/**
	 * @brief Obter a instancia singleton
	 */
	static AppearancesLoader& getInstance();

	/**
	 * @brief Carregar aparencias de um arquivo protobuf binario
	 *
	 * @param filePath Caminho para o arquivo appearances.dat
	 * @return true se bem-sucedido, false caso contrario
	 */
	bool loadFromFile(const std::string& filePath);

	/**
	 * @brief Verificar se as aparencias foram carregadas
	 */
	bool isLoaded() const { return m_loaded; }

	/**
	 * @brief Obter os dados de aparencias carregados
	 *
	 * @return Ponteiro para os dados de aparencias, ou nullptr se nao carregado
	 */
	const tibia::protobuf::appearances::Appearances* getAppearances() const;

	/**
	 * @brief Obter o numero de objetos (itens) carregados
	 */
	uint32_t getObjectCount() const;

	/**
	 * @brief Obter o numero de outfits carregados
	 */
	uint32_t getOutfitCount() const;

	/**
	 * @brief Obter o numero de efeitos carregados
	 */
	uint32_t getEffectCount() const;

	/**
	 * @brief Obter o numero de misseis carregados
	 */
	uint32_t getMissileCount() const;

	/**
	 * @brief Obter o ID maximo de efeito (maior ID na lista de efeitos)
	 * Nota: IDs de efeitos nao sao sequenciais, entao retorna o maior ID, nao a contagem
	 */
	uint32_t getMaxEffectId() const;

	/**
	 * @brief Obter o ID maximo de missil (maior ID na lista de misseis)
	 * Nota: IDs de misseis nao sao sequenciais, entao retorna o maior ID, nao a contagem
	 */
	uint32_t getMaxMissileId() const;

	// Deletar construtor de copia e operador de atribuicao
	AppearancesLoader(const AppearancesLoader&) = delete;
	AppearancesLoader& operator=(const AppearancesLoader&) = delete;

private:
	AppearancesLoader() = default;
	~AppearancesLoader() = default;

	bool m_loaded = false;
	std::unique_ptr<tibia::protobuf::appearances::Appearances> m_appearances;
};

}  // namespace ttrace::protocol::items
