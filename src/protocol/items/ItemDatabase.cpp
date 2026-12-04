#include "protocol/items/ItemDatabase.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <vector>

#include "appearances.pb.h"
#include "protocol/items/AppearancesLoader.hpp"

namespace ttrace::protocol::items {

ItemDatabase& ItemDatabase::getInstance() {
	static ItemDatabase instance;
	return instance;
}

const ItemType& ItemDatabase::getItemDatabase(uint16_t itemId) const {
	auto it = items_.find(itemId);
	if (it != items_.end()) {
		return it->second;
	}
	return emptyItem_;
}

bool ItemDatabase::hasItem(uint16_t itemId) const {
	return items_.find(itemId) != items_.end();
}

ItemType ItemDatabase::buildItemType(const tibia::protobuf::appearances::Appearance& object) const {
	ItemType item;
	item.id = static_cast<uint16_t>(object.id());
	item.name = object.name();

	if (!object.has_flags()) {
		return item;
	}

	const auto& flags = object.flags();

	if (flags.container()) {
		item.isContainer = true;
	}

	if (flags.liquidcontainer()) {
		item.isFluidContainer = true;
	}

	if (flags.liquidpool()) {
		item.isSplash = true;
	}

	if (flags.cumulative()) {
		item.stackable = true;
	}

	if (flags.show_off_socket()) {
		item.isPodium = true;
	}

	if (flags.deco_item_kit()) {
		item.isDecoKit = true;
	}

	if (flags.has_upgradeclassification()) {
		item.upgradeClassification = static_cast<uint8_t>(flags.upgradeclassification().upgrade_classification());
	}

	if (flags.expire()) {
		item.expire = true;
	}

	if (flags.expirestop()) {
		item.expireStop = true;
	}

	if (flags.clockexpire()) {
		item.clockExpire = true;
	}

	if (flags.wearout()) {
		item.wearOut = true;
	}

	return item;
}

bool ItemDatabase::loadFromProtobuf(const std::string& filepath) {
	using namespace tibia::protobuf::appearances;

	spdlog::info("[ItemDatabase] Loading items from protobuf: {}\n", filepath);

	// Carregar appearances usando o AppearancesLoader
	auto& loader = AppearancesLoader::getInstance();
	if (!loader.loadFromFile(filepath)) {
		spdlog::error("[ItemDatabase] Failed to load appearances file");
		return false;
	}

	const auto* appearances = loader.getAppearances();
	if (!appearances) {
		spdlog::error("[ItemDatabase] Appearances data is null");
		return false;
	}

	// Limpar itens existentes
	items_.clear();
	appearanceIndex_.clear();

	// Processar todos os objetos (itens)
	for (int i = 0; i < appearances->object_size(); ++i) {
		const auto& object = appearances->object(i);

		// Validar objeto
		if (!object.has_id()) {
			continue;
		}

		uint16_t itemId = static_cast<uint16_t>(object.id());

		// Construir indice para acesso direto ao protobuf
		appearanceIndex_[itemId] = &object;

		// Construir ItemType em cache para API legada
		if (object.has_flags()) {
			items_[itemId] = buildItemType(object);
		} else {
			// Itens sem flags (como tiles de chao) nao possuem propriedades especiais
			// Isto esta CORRETO - eles nao consomem bytes extras alem do seu ID
			ItemType item;
			item.id = itemId;
			item.name = object.name();
			items_[itemId] = item;
		}
	}

	loaded_ = true;

	spdlog::info("[ItemDatabase] Loaded {} items from protobuf", items_.size());
	logItemStatistics();

	return true;
}

// ========== Metodos de Acesso Direto ao Protobuf ==========

const tibia::protobuf::appearances::Appearance* ItemDatabase::getAppearance(uint16_t itemId) const {
	auto it = appearanceIndex_.find(itemId);
	if (it != appearanceIndex_.end()) {
		return it->second;
	}
	return nullptr;
}

std::string ItemDatabase::getItemName(uint16_t itemId) const {
	const auto* appearance = getAppearance(itemId);
	if (appearance && appearance->has_name()) {
		return appearance->name();
	}
	return "";
}

std::string ItemDatabase::getItemDescription(uint16_t itemId) const {
	const auto* appearance = getAppearance(itemId);
	if (appearance && appearance->has_description()) {
		return appearance->description();
	}
	return "";
}

bool ItemDatabase::isStackable(uint16_t itemId) const {
	const auto* appearance = getAppearance(itemId);
	if (appearance && appearance->has_flags()) {
		return appearance->flags().cumulative();
	}
	return false;
}

bool ItemDatabase::isContainer(uint16_t itemId) const {
	const auto* appearance = getAppearance(itemId);
	if (appearance && appearance->has_flags()) {
		return appearance->flags().container();
	}
	return false;
}

bool ItemDatabase::isFluidContainer(uint16_t itemId) const {
	const auto* appearance = getAppearance(itemId);
	if (appearance && appearance->has_flags()) {
		return appearance->flags().liquidcontainer();
	}
	return false;
}

bool ItemDatabase::isSplash(uint16_t itemId) const {
	const auto* appearance = getAppearance(itemId);
	if (appearance && appearance->has_flags()) {
		return appearance->flags().liquidpool();
	}
	return false;
}

bool ItemDatabase::isPodium(uint16_t itemId) const {
	const auto* appearance = getAppearance(itemId);
	if (appearance && appearance->has_flags()) {
		return appearance->flags().show_off_socket();
	}
	return false;
}

bool ItemDatabase::isDecoKit(uint16_t itemId) const {
	const auto* appearance = getAppearance(itemId);
	if (appearance && appearance->has_flags()) {
		return appearance->flags().deco_item_kit();
	}
	return false;
}

bool ItemDatabase::hasExpire(uint16_t itemId) const {
	const auto* appearance = getAppearance(itemId);
	if (appearance && appearance->has_flags()) {
		const auto& flags = appearance->flags();
		return flags.expire() || flags.expirestop() || flags.clockexpire();
	}
	return false;
}

bool ItemDatabase::hasWearOut(uint16_t itemId) const {
	const auto* appearance = getAppearance(itemId);
	if (appearance && appearance->has_flags()) {
		return appearance->flags().wearout();
	}
	return false;
}

uint8_t ItemDatabase::getUpgradeClassification(uint16_t itemId) const {
	const auto* appearance = getAppearance(itemId);
	if (appearance && appearance->has_flags()) {
		const auto& flags = appearance->flags();
		if (flags.has_upgradeclassification()) {
			return static_cast<uint8_t>(flags.upgradeclassification().upgrade_classification());
		}
	}
	return 0;
}

int ItemDatabase::getWeaponType(uint16_t itemId) const {
	const auto* appearance = getAppearance(itemId);
	if (appearance && appearance->has_flags()) {
		const auto& flags = appearance->flags();
		if (flags.has_weapon_type()) {
			return static_cast<int>(flags.weapon_type());
		}
	}
	return 0;  // WEAPON_TYPE_NOWEAPON (sem arma)
}

uint32_t ItemDatabase::getMinimumLevel(uint16_t itemId) const {
	const auto* appearance = getAppearance(itemId);
	if (appearance && appearance->has_flags()) {
		const auto& flags = appearance->flags();
		if (flags.has_minimum_level()) {
			return flags.minimum_level();
		}
	}
	return 0;
}

std::vector<uint16_t> ItemDatabase::getAllItemIds() const {
	std::vector<uint16_t> ids;
	ids.reserve(items_.size());
	for (const auto& [id, item] : items_) {
		ids.push_back(id);
	}
	return ids;
}

void ItemDatabase::logItemStatistics() const {
	// empilhavel
	int stackableCount = 0;
	int stackableContainer = 0;
	int stackableFluidContainer = 0;
	int stackableSplash = 0;
	int stackableUpgradeable = 0;
	int stackablePodium = 0;
	int stackableWearOut = 0;
	int stackableExpire = 0;
	int stackableDecoKit = 0;

	// contêiner
	int containerCount = 0;
	int containerFluidContainer = 0;
	int containerSplash = 0;
	int containerUpgradeable = 0;
	int containerPodium = 0;
	int containerWearOut = 0;
	int containerExpire = 0;
	int containerDecoKit = 0;

	// contêiner de fluido
	int fluidContainerCount = 0;
	int fluidContainerSplash = 0;
	int fluidContainerUpgradeable = 0;
	int fluidContainerPodium = 0;
	int fluidContainerWearOut = 0;
	int fluidContainerExpire = 0;
	int fluidContainerDecoKit = 0;

	// respingo
	int splashCount = 0;
	int splashUpgradeable = 0;
	int splashPodium = 0;
	int splashWearOut = 0;
	int splashExpire = 0;
	int splashDecoKit = 0;

	// aprimoravel
	int upgradeableCount = 0;
	int upgradeablePodium = 0;
	int upgradeableWearOut = 0;
	int upgradeableExpire = 0;
	int upgradeableDecoKit = 0;

	// podio
	int podiumCount = 0;
	int podiumWearOut = 0;
	int podiumExpire = 0;
	int podiumDecoKit = 0;

	// desgaste
	int wearOutCount = 0;
	int wearOutExpire = 0;
	int wearOutDecoKit = 0;

	// expiracao
	int expireCount = 0;
	int expireDecoKit = 0;

	// kit de decoracao
	int decoKitCount = 0;

	for (const auto& [id, item] : items_) {
		(void)id;
		if (item.stackable) {
			stackableCount++;

			if (item.isContainer)
				stackableContainer++;
			if (item.isFluidContainer)
				stackableFluidContainer++;
			if (item.isSplash)
				stackableSplash++;
			if (item.upgradeClassification > 0)
				stackableUpgradeable++;
			if (item.isPodium)
				stackablePodium++;
			if (item.wearOut)
				stackableWearOut++;
			if (item.expire || item.expireStop || item.clockExpire)
				stackableExpire++;
			if (item.isDecoKit)
				stackableDecoKit++;
		}

		if (item.isContainer) {
			containerCount++;

			if (item.isFluidContainer)
				containerFluidContainer++;
			if (item.isSplash)
				containerSplash++;
			if (item.upgradeClassification > 0)
				containerUpgradeable++;
			if (item.isPodium)
				containerPodium++;
			if (item.wearOut)
				containerWearOut++;
			if (item.expire || item.expireStop || item.clockExpire)
				containerExpire++;
			if (item.isDecoKit)
				containerDecoKit++;
		}

		if (item.isFluidContainer) {
			fluidContainerCount++;

			if (item.isSplash)
				fluidContainerSplash++;
			if (item.upgradeClassification > 0)
				fluidContainerUpgradeable++;
			if (item.isPodium)
				fluidContainerPodium++;
			if (item.wearOut)
				fluidContainerWearOut++;
			if (item.expire || item.expireStop || item.clockExpire)
				fluidContainerExpire++;
			if (item.isDecoKit)
				fluidContainerDecoKit++;
		}

		if (item.isSplash) {
			splashCount++;

			if (item.upgradeClassification > 0)
				splashUpgradeable++;
			if (item.isPodium)
				splashPodium++;
			if (item.wearOut)
				splashWearOut++;
			if (item.expire || item.expireStop || item.clockExpire)
				splashExpire++;
			if (item.isDecoKit)
				splashDecoKit++;
		}

		if (item.upgradeClassification > 0) {
			upgradeableCount++;

			if (item.isPodium)
				upgradeablePodium++;
			if (item.wearOut)
				upgradeableWearOut++;
			if (item.expire || item.expireStop || item.clockExpire)
				upgradeableExpire++;
			if (item.isDecoKit)
				upgradeableDecoKit++;
		}

		if (item.isPodium) {
			podiumCount++;

			if (item.wearOut)
				podiumWearOut++;
			if (item.expire || item.expireStop || item.clockExpire)
				podiumExpire++;
			if (item.isDecoKit)
				podiumDecoKit++;
		}

		if (item.wearOut) {
			wearOutCount++;

			if (item.expire || item.expireStop || item.clockExpire)
				wearOutExpire++;
			if (item.isDecoKit)
				wearOutDecoKit++;
		}

		if (item.expire || item.expireStop || item.clockExpire) {
			expireCount++;

			if (item.isDecoKit)
				expireDecoKit++;
		}

		if (item.isDecoKit) {
			decoKitCount++;
		}
	}

	spdlog::debug("[ItemDatabase] Stats Stackable: stackable count = {}, "
	              "stackable + containers = {}, stackable + fluidContainer = {}, "
	              "stackable + splashCount = {}, stackable + upgradeable = {}, "
	              "stackable + podiums = {}, stackable + wearOut = {}, "
	              "stackable + expire = {}, stackable + decoKits = {}\n",
	              stackableCount, stackableContainer, stackableFluidContainer, stackableSplash, stackableUpgradeable,
	              stackablePodium, stackableWearOut, stackableExpire, stackableDecoKit);

	spdlog::debug("[ItemDatabase] Stats Containers: containers count = {}, "
	              "containers + fluidContainer = {}, "
	              "containers + splashCount = {}, containers + upgradeable = {}, "
	              "containers + podiums = {}, containers + wearOut = {}, "
	              "containers + expire = {}, containers + decoKits = {}\n",
	              containerCount, containerFluidContainer, containerSplash, containerUpgradeable, containerPodium,
	              containerWearOut, containerExpire, containerDecoKit);

	spdlog::debug("[ItemDatabase] Stats fluidContainer: fluidContainer count = {}, "
	              "fluidContainer + splashCount = {}, fluidContainer + upgradeable = {}, "
	              "fluidContainer + podiums = {}, fluidContainer + wearOut = {}, "
	              "fluidContainer + expire = {}, fluidContainer + decoKits = {}\n",
	              fluidContainerCount, fluidContainerSplash, fluidContainerUpgradeable, fluidContainerPodium,
	              fluidContainerWearOut, fluidContainerExpire, fluidContainerDecoKit);

	spdlog::debug("[ItemDatabase] Stats splash: splash count = {}, "
	              "splash + upgradeable = {}, "
	              "splash + podiums = {}, splash + wearOut = {}, "
	              "splash + expire = {}, splash + decoKits = {}\n",
	              splashCount, splashUpgradeable, splashPodium, splashWearOut, splashExpire, splashDecoKit);

	spdlog::debug("[ItemDatabase] Stats upgradeable: upgradeable count = {}, "
	              "upgradeable + podiums = {}, upgradeable + wearOut = {}, "
	              "upgradeable + expire = {}, upgradeable + decoKits = {}\n",
	              upgradeableCount, upgradeablePodium, upgradeableWearOut, upgradeableExpire, upgradeableDecoKit);

	spdlog::debug("[ItemDatabase] Stats podium: podium count = {}, "
	              "podium + wearOut = {}, "
	              "podium + expire = {}, podium + decoKits = {}\n",
	              podiumCount, podiumWearOut, podiumExpire, podiumDecoKit);

	spdlog::debug("[ItemDatabase] Stats wearOut: wearOut count = {}, "
	              "wearOut + expire = {}, wearOut + decoKits = {}\n",
	              wearOutCount, wearOutExpire, wearOutDecoKit);

	spdlog::debug("[ItemDatabase] Stats expire: expire count = {}, "
	              "expire + decoKits = {}\n",
	              expireCount, expireDecoKit);

	spdlog::debug("[ItemDatabase] Stats decoKit: decoKit count = {}\n", decoKitCount);

	spdlog::info("[ItemDatabase] Stats: stackable={}, containers={}, fluidContainer={}, splashCount={}, upgradeable={}",
	             stackableCount, containerCount, fluidContainerCount, splashCount, upgradeableCount);

	spdlog::info("[ItemDatabase] Special: podiums={}, wearOut={}, expire={}, decoKits={}", podiumCount, wearOutCount,
	             expireCount, decoKitCount);
}

bool ItemDatabase::exportAllItemsToFile(const std::string& filepath) const {
	if (!loaded_) {
		spdlog::error("[ItemDatabase] Cannot export: database not loaded");
		return false;
	}

	// Criar diretorio pai se nao existir
	std::filesystem::path filePath(filepath);
	if (filePath.has_parent_path()) {
		std::error_code ec;
		std::filesystem::create_directories(filePath.parent_path(), ec);
		if (ec) {
			spdlog::error("[ItemDatabase] Failed to create directory: {}", ec.message());
			return false;
		}
	}

	std::ofstream file(filepath);
	if (!file.is_open()) {
		spdlog::error("[ItemDatabase] Failed to open file for export: {}", filepath);
		return false;
	}

	// Lambda auxiliar para escapar caracteres especiais do XML
	auto escapeXML = [](const std::string& text) -> std::string {
		std::string escaped;
		escaped.reserve(text.size());
		for (char c : text) {
			switch (c) {
			case '&':
				escaped += "&amp;";
				break;
			case '<':
				escaped += "&lt;";
				break;
			case '>':
				escaped += "&gt;";
				break;
			default:
				escaped += c;
				break;
			}
		}
		return escaped;
	};

	// Auxiliar para converter enum PLAYER_ACTION para string
	auto playerActionToString = [](int action) -> std::string {
		switch (action) {
		case 0:
			return "none";
		case 1:
			return "look";
		case 2:
			return "use";
		case 3:
			return "open";
		case 4:
			return "autowalk_highlight";
		default:
			return std::to_string(action);
		}
	};

	// Auxiliar para converter enum ITEM_CATEGORY para string
	auto itemCategoryToString = [](int category) -> std::string {
		switch (category) {
		case 1:
			return "armors";
		case 2:
			return "amulets";
		case 3:
			return "boots";
		case 4:
			return "containers";
		case 5:
			return "decoration";
		case 6:
			return "food";
		case 7:
			return "helmets_hats";
		case 8:
			return "legs";
		case 9:
			return "others";
		case 10:
			return "potions";
		case 11:
			return "rings";
		case 12:
			return "runes";
		case 13:
			return "shields";
		case 14:
			return "tools";
		case 15:
			return "valuables";
		case 16:
			return "ammunition";
		case 17:
			return "axes";
		case 18:
			return "clubs";
		case 19:
			return "distance_weapons";
		case 20:
			return "swords";
		case 21:
			return "wands_rods";
		case 22:
			return "premium_scrolls";
		case 23:
			return "tibia_coins";
		case 24:
			return "creature_products";
		case 25:
			return "quiver";
		case 26:
			return "soul_cores";
		case 27:
			return "fist_weapons";
		default:
			return std::to_string(category);
		}
	};

	// Auxiliar para converter enum WEAPON_TYPE para string
	auto weaponTypeToString = [](int type) -> std::string {
		switch (type) {
		case 0:
			return "none";
		case 1:
			return "sword";
		case 2:
			return "axe";
		case 3:
			return "club";
		case 4:
			return "fist";
		case 5:
			return "bow";
		case 6:
			return "crossbow";
		case 7:
			return "wand_rod";
		case 8:
			return "throw";
		default:
			return std::to_string(type);
		}
	};

	// Auxiliar para converter enum VOCATION para string
	auto vocationToString = [](int vocation) -> std::string {
		switch (vocation) {
		case -1:
			return "any";
		case 0:
			return "none";
		case 1:
			return "knight";
		case 2:
			return "paladin";
		case 3:
			return "sorcerer";
		case 4:
			return "druid";
		case 5:
			return "monk";
		case 10:
			return "promoted";
		default:
			return std::to_string(vocation);
		}
	};

	// Auxiliar para converter enum HOOK_TYPE para string
	auto hookTypeToString = [](int hook) -> std::string {
		switch (hook) {
		case 1:
			return "south";
		case 2:
			return "east";
		default:
			return std::to_string(hook);
		}
	};

	// Coletar todos os IDs e ordena-los para saida consistente
	std::vector<uint16_t> sortedIds;
	sortedIds.reserve(appearanceIndex_.size());
	for (const auto& [id, appearance] : appearanceIndex_) {
		sortedIds.push_back(id);
	}
	std::sort(sortedIds.begin(), sortedIds.end());

	// Escrever cabecalho XML
	file << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
	file << "<items>\n";

	int exportedCount = 0;
	for (auto id : sortedIds) {
		const auto* appearance = appearanceIndex_.at(id);
		if (!appearance) {
			continue;
		}

		file << "\t<item id=\"" << id << "\"";

		// Informacoes basicas
		if (appearance->has_name() && !appearance->name().empty()) {
			file << " name=\"" << escapeXML(appearance->name()) << "\"";
		}

		if (appearance->has_description() && !appearance->description().empty()) {
			file << " description=\"" << escapeXML(appearance->description()) << "\"";
		}

		// Verificar se o item possui flags
		if (appearance->has_flags()) {
			const auto& flags = appearance->flags();

			// Flags booleanas
			if (flags.clip())
				file << " clip=\"true\"";
			if (flags.bottom())
				file << " bottom=\"true\"";
			if (flags.top())
				file << " top=\"true\"";
			if (flags.container())
				file << " container=\"true\"";
			if (flags.cumulative())
				file << " stackable=\"true\"";
			if (flags.usable())
				file << " usable=\"true\"";
			if (flags.forceuse())
				file << " forceuse=\"true\"";
			if (flags.multiuse())
				file << " multiuse=\"true\"";
			if (flags.liquidpool())
				file << " liquidpool=\"true\"";
			if (flags.unpass())
				file << " unpass=\"true\"";
			if (flags.unmove())
				file << " unmove=\"true\"";
			if (flags.unsight())
				file << " unsight=\"true\"";
			if (flags.avoid())
				file << " avoid=\"true\"";
			if (flags.no_movement_animation())
				file << " no_movement_animation=\"true\"";
			if (flags.take())
				file << " take=\"true\"";
			if (flags.liquidcontainer())
				file << " liquidcontainer=\"true\"";
			if (flags.hang())
				file << " hang=\"true\"";
			if (flags.rotate())
				file << " rotate=\"true\"";
			if (flags.dont_hide())
				file << " dont_hide=\"true\"";
			if (flags.translucent())
				file << " translucent=\"true\"";
			if (flags.lying_object())
				file << " lying_object=\"true\"";
			if (flags.animate_always())
				file << " animate_always=\"true\"";
			if (flags.fullbank())
				file << " fullbank=\"true\"";
			if (flags.ignore_look())
				file << " ignore_look=\"true\"";
			if (flags.wrap())
				file << " wrap=\"true\"";
			if (flags.unwrap())
				file << " unwrap=\"true\"";
			if (flags.topeffect())
				file << " topeffect=\"true\"";
			if (flags.corpse())
				file << " corpse=\"true\"";
			if (flags.player_corpse())
				file << " player_corpse=\"true\"";
			if (flags.ammo())
				file << " ammo=\"true\"";
			if (flags.show_off_socket())
				file << " podium=\"true\"";
			if (flags.reportable())
				file << " reportable=\"true\"";
			if (flags.reverse_addons_east())
				file << " reverse_addons_east=\"true\"";
			if (flags.reverse_addons_west())
				file << " reverse_addons_west=\"true\"";
			if (flags.reverse_addons_south())
				file << " reverse_addons_south=\"true\"";
			if (flags.reverse_addons_north())
				file << " reverse_addons_north=\"true\"";
			if (flags.wearout())
				file << " wearout=\"true\"";
			if (flags.clockexpire())
				file << " clockexpire=\"true\"";
			if (flags.expire())
				file << " expire=\"true\"";
			if (flags.expirestop())
				file << " expirestop=\"true\"";
			if (flags.deco_item_kit())
				file << " deco_item_kit=\"true\"";
			if (flags.dual_wielding())
				file << " dual_wielding=\"true\"";

			// Banco (waypoints)
			if (flags.has_bank()) {
				file << " bank_waypoints=\"" << flags.bank().waypoints() << "\"";
			}

			// Escrita
			if (flags.has_write()) {
				file << " writable=\"true\" max_text_length=\"" << flags.write().max_text_length() << "\"";
			}

			// Escrita unica
			if (flags.has_write_once()) {
				file << " writable_once=\"true\" max_text_length_once=\"" << flags.write_once().max_text_length_once() << "\"";
			}

			// Luz
			if (flags.has_light()) {
				file << " light_brightness=\"" << flags.light().brightness() << "\"";
				file << " light_color=\"" << flags.light().color() << "\"";
			}

			// Altura (elevacao)
			if (flags.has_height()) {
				file << " elevation=\"" << flags.height().elevation() << "\"";
			}

			// Deslocamento
			if (flags.has_shift()) {
				file << " shift_x=\"" << flags.shift().x() << "\"";
				file << " shift_y=\"" << flags.shift().y() << "\"";
			}

			// Slot de vestimenta
			if (flags.has_clothes()) {
				file << " clothes_slot=\"" << flags.clothes().slot() << "\"";
			}

			// Acao padrao
			if (flags.has_default_action()) {
				file << " default_action=\"" << playerActionToString(flags.default_action().action()) << "\"";
			}

			// Gancho
			if (flags.has_hook()) {
				file << " hook=\"" << hookTypeToString(flags.hook().direction()) << "\"";
			}

			// Cor do automapa
			if (flags.has_automap()) {
				file << " automap_color=\"" << flags.automap().color() << "\"";
			}

			// Ajuda de lente
			if (flags.has_lenshelp()) {
				file << " lenshelp_id=\"" << flags.lenshelp().id() << "\"";
			}

			// Mercado
			if (flags.has_market()) {
				const auto& market = flags.market();
				if (market.has_category()) {
					file << " market_category=\"" << itemCategoryToString(market.category()) << "\"";
				}
				if (market.has_trade_as_object_id()) {
					file << " market_trade_as=\"" << market.trade_as_object_id() << "\"";
				}
				if (market.has_show_as_object_id()) {
					file << " market_show_as=\"" << market.show_as_object_id() << "\"";
				}
			}

			// Alterado para expirar
			if (flags.has_changedtoexpire()) {
				file << " former_object_id=\"" << flags.changedtoexpire().former_object_typeid() << "\"";
			}

			// Cyclopedia (enciclopedia)
			if (flags.has_cyclopediaitem()) {
				file << " cyclopedia_type=\"" << flags.cyclopediaitem().cyclopedia_type() << "\"";
			}

			// Classificacao de melhoria
			if (flags.has_upgradeclassification()) {
				file << " upgrade_classification=\"" << flags.upgradeclassification().upgrade_classification() << "\"";
			}

			// Gema da roda de habilidades
			if (flags.has_skillwheel_gem()) {
				file << " gem_quality_id=\"" << flags.skillwheel_gem().gem_quality_id() << "\"";
				file << " gem_vocation_id=\"" << flags.skillwheel_gem().vocation_id() << "\"";
			}

			// Imbuivel
			if (flags.has_imbueable()) {
				file << " imbuement_slots=\"" << flags.imbueable().slot_count() << "\"";
			}

			// Proficiencia
			if (flags.has_proficiency()) {
				file << " proficiency_id=\"" << flags.proficiency().proficiency_id() << "\"";
			}

			// Nivel minimo
			if (flags.has_minimum_level()) {
				file << " minimum_level=\"" << flags.minimum_level() << "\"";
			}

			// Tipo de arma
			if (flags.has_weapon_type()) {
				file << " weapon_type=\"" << weaponTypeToString(flags.weapon_type()) << "\"";
			}

			// Restringir por vocacao
			if (flags.restrict_to_vocation_size() > 0) {
				file << " vocations=\"";
				for (int i = 0; i < flags.restrict_to_vocation_size(); ++i) {
					if (i > 0)
						file << ",";
					file << vocationToString(flags.restrict_to_vocation(i));
				}
				file << "\"";
			}

			// Dados de venda do NPC
			if (flags.npcsaledata_size() > 0) {
				file << ">\n";
				for (int i = 0; i < flags.npcsaledata_size(); ++i) {
					const auto& npc = flags.npcsaledata(i);
					file << "\t\t<npc";
					if (npc.has_name())
						file << " name=\"" << escapeXML(npc.name()) << "\"";
					if (npc.has_location())
						file << " location=\"" << escapeXML(npc.location()) << "\"";
					if (npc.has_sale_price())
						file << " sale_price=\"" << npc.sale_price() << "\"";
					if (npc.has_buy_price())
						file << " buy_price=\"" << npc.buy_price() << "\"";
					if (npc.has_currency_object_type_id())
						file << " currency_id=\"" << npc.currency_object_type_id() << "\"";
					if (npc.has_currency_quest_flag_display_name())
						file << " currency_quest=\"" << escapeXML(npc.currency_quest_flag_display_name()) << "\"";
					file << " />\n";
				}
				file << "\t</item>\n";
			} else {
				file << " />\n";
			}
		} else {
			file << " />\n";
		}

		exportedCount++;
	}

	file << "</items>\n";
	file.close();

	spdlog::info("[ItemDatabase] Exported {} items to {}", exportedCount, filepath);
	return true;
}

uint32_t ItemDatabase::getEffectCount() const {
	return AppearancesLoader::getInstance().getEffectCount();
}

uint32_t ItemDatabase::getMissileCount() const {
	return AppearancesLoader::getInstance().getMissileCount();
}

uint32_t ItemDatabase::getMaxEffectId() const {
	return AppearancesLoader::getInstance().getMaxEffectId();
}

uint32_t ItemDatabase::getMaxMissileId() const {
	return AppearancesLoader::getInstance().getMaxMissileId();
}

}  // namespace ttrace::protocol::items
