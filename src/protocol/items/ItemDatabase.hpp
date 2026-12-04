#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

// Declaracoes antecipadas
namespace tibia {
namespace protobuf {
namespace appearances {
class Appearance;
}
}  // namespace protobuf
}  // namespace tibia

namespace ttrace::protocol::items {

/**
 * Propriedades de itens extraidas do appearances.dat (protobuf)
 * Baseado na estrutura de pacotes do protocolo Tibia 12.x+
 *
 * NOTA: Esta e uma struct leve de visualizacao/cache. Os dados reais residem no protobuf.
 * Use os metodos do ItemDatabase para acessar os dados ricos do protobuf diretamente.
 */
struct ItemType {
	uint16_t id = 0;
	std::string name;

	// Propriedades principais que afetam a estrutura do pacote
	bool stackable = false;             // +1 byte: count (U8)
	bool isFluidContainer = false;      // +1 byte: fluidType (U8)
	bool isSplash = false;              // +1 byte: fluidType (U8)
	bool isContainer = false;           // +1 byte: flag 0x00
	bool isPodium = false;              // +8 bytes: outfit (3xU16) + direction (U8) + visible (U8)
	uint8_t upgradeClassification = 0;  // Se > 0: +1 byte: tier
	bool expire = false;                // +5 bytes: decayTime (U32) + novo em folha (U8)
	bool expireStop = false;            // +5 bytes: mesmo que expire
	bool clockExpire = false;           // +5 bytes: mesmo que expire
	bool wearOut = false;               // +5 bytes: charges (U32) + novo em folha (U8)
	bool isDecoKit = false;             // +2 bytes: decorationAppearance (U16) - DEVE vir ANTES do podium!

	// Informacoes adicionais (nao usadas para parsing de pacotes, mas uteis para depuracao)
	uint32_t decayTime = 0;
	uint32_t charges = 0;
	uint16_t weight = 0;
};

/**
 * Banco de dados de itens carregado do appearances.dat (formato protobuf)
 * Padrao Singleton para acesso global
 *
 * Esta classe fornece acesso aos dados de itens do arquivo protobuf appearances.dat do cliente Tibia.
 * Ela mantem um indice para buscas rapidas, mas acessa os dados do protobuf diretamente para evitar duplicacao.
 */
class ItemDatabase {
public:
	static ItemDatabase& getInstance();

	// Carregar itens do arquivo protobuf appearances.dat
	bool loadFromProtobuf(const std::string& filepath);

	// Obter item por ID (retorna item vazio padrao se nao encontrado)
	const ItemType& getItemDatabase(uint16_t itemId) const;

	// Verificar se o item existe
	bool hasItem(uint16_t itemId) const;

	// Estatisticas
	size_t getItemCount() const { return items_.size(); }

	bool isLoaded() const { return loaded_; }

	// Obter contagens de efeitos/misseis do appearances para validacao
	uint32_t getEffectCount() const;
	uint32_t getMissileCount() const;

	// Obter IDs maximos de efeitos/misseis (IDs nao sao sequenciais, entao isso e diferente da contagem)
	uint32_t getMaxEffectId() const;
	uint32_t getMaxMissileId() const;

	// ========== Acesso Direto ao Protobuf (recomendado) ==========

	/**
	 * Obter o objeto protobuf Appearance de um item
	 * Retorna nullptr se o item nao for encontrado
	 */
	const tibia::protobuf::appearances::Appearance* getAppearance(uint16_t itemId) const;

	/**
	 * Obter nome do item a partir do protobuf
	 * Retorna string vazia se o item nao for encontrado
	 */
	std::string getItemName(uint16_t itemId) const;

	/**
	 * Obter descricao do item a partir do protobuf
	 * Retorna string vazia se o item nao for encontrado
	 */
	std::string getItemDescription(uint16_t itemId) const;

	/**
	 * Verificar se o item possui uma flag especifica
	 * Estes sao metodos de conveniencia para flags comuns
	 */
	bool isStackable(uint16_t itemId) const;
	bool isContainer(uint16_t itemId) const;
	bool isFluidContainer(uint16_t itemId) const;
	bool isSplash(uint16_t itemId) const;
	bool isPodium(uint16_t itemId) const;
	bool isDecoKit(uint16_t itemId) const;
	bool hasExpire(uint16_t itemId) const;
	bool hasWearOut(uint16_t itemId) const;

	/**
	 * Obter classificacao de melhoria (sistema de tier)
	 * Retorna 0 se o item nao possuir classificacao de melhoria
	 */
	uint8_t getUpgradeClassification(uint16_t itemId) const;

	/**
	 * Obter tipo de arma a partir do protobuf
	 * Retorna 0 (WEAPON_TYPE_NOWEAPON) se nao for uma arma ou nao for encontrado
	 */
	int getWeaponType(uint16_t itemId) const;

	/**
	 * Obter nivel minimo necessario para usar o item
	 * Retorna 0 se nao houver requisito de nivel ou nao for encontrado
	 */
	uint32_t getMinimumLevel(uint16_t itemId) const;

	/**
	 * Obter todos os IDs de itens do appearances.dat
	 * Usado para iterar sobre todos os itens disponiveis
	 */
	std::vector<uint16_t> getAllItemIds() const;

	// ========== Funcoes de Exportacao ==========

	/**
	 * Exportar todos os itens para um arquivo XML com id, nome e descricao
	 * @param filepath O caminho do arquivo de saida (ex.: "items-appearances.xml")
	 * @return true se a exportacao foi bem-sucedida, false caso contrario
	 *
	 * Formato de saida (XML):
	 * <?xml version="1.0" encoding="UTF-8"?>
	 * <items>
	 *	 <item id="100" name="gold coin" description="..." />
	 *	 ...
	 * </items>
	 */
	bool exportAllItemsToFile(const std::string& filepath) const;

private:
	ItemDatabase() = default;
	ItemDatabase(const ItemDatabase&) = delete;
	ItemDatabase& operator=(const ItemDatabase&) = delete;

	// Construir ItemType a partir do protobuf Appearance (para API legada)
	ItemType buildItemType(const tibia::protobuf::appearances::Appearance& appearance) const;
	void logItemStatistics() const;

	std::unordered_map<uint16_t, ItemType> items_;  // Cache legado para getItem()
	std::unordered_map<uint16_t, const tibia::protobuf::appearances::Appearance*>
	    appearanceIndex_;  // Acesso direto ao protobuf
	ItemType emptyItem_;   // Retorno padrao para itens desconhecidos
	bool loaded_ = false;
};

}  // namespace ttrace::protocol::items
