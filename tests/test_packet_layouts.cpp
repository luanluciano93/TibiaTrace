// Formatos de pacote que mudam com a versao do protocolo. Cada caso confere que o
// parser consome exatamente os bytes do pacote: um byte a mais ou a menos
// desalinha todos os pacotes seguintes da mesma mensagem.

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "protocol/parsers/ClientPacketParser.hpp"
#include "protocol/parsers/ServerPacketParser.hpp"
#include "utils/Constants.hpp"
#include "web/PacketNotifier.hpp"

using ttrace::protocol::parsers::ClientPacketParser;
using ttrace::protocol::parsers::ServerPacketParser;
using ttrace::utils::constants::OPENTIBIASERVER_TYPE;

namespace {

class Packet {
public:
	explicit Packet(uint8_t opcode) { u8(opcode); }

	Packet& u8(uint8_t value) { return integer(value, 1); }

	Packet& u16(uint16_t value) { return integer(value, 2); }

	Packet& u32(uint32_t value) { return integer(value, 4); }

	Packet& u64(uint64_t value) { return integer(value, 8); }

	Packet& real(int count = 1) { return zeros(5 * static_cast<size_t>(count)); }

	Packet& position() { return u16(1000).u16(1001).u8(7); }

	Packet& zeros(size_t count) {
		m_bytes.insert(m_bytes.end(), count, 0);
		return *this;
	}

	Packet& text(std::string_view value) {
		u16(static_cast<uint16_t>(value.size()));
		m_bytes.insert(m_bytes.end(), value.begin(), value.end());
		return *this;
	}

	const std::vector<uint8_t>& bytes() const { return m_bytes; }

private:
	Packet& integer(uint64_t value, int size) {
		for (int i = 0; i < size; ++i) {
			m_bytes.push_back(static_cast<uint8_t>(value >> (8 * i)));
		}
		return *this;
	}

	std::vector<uint8_t> m_bytes;
};

struct Parsed {
	size_t consumed = 0;
	std::string opcodeName;
	std::string summary;

	bool contains(std::string_view text) const { return summary.find(text) != std::string::npos; }
};

template <typename Parser>
Parsed capture(Parser&& parser) {
	Parsed result;
	ttrace::web::g_packetNotifier = [&result](const std::string&, uint8_t, const std::string& opcodeName, size_t size,
	                                          const uint8_t*, size_t,
	                                          const std::string& summary) { result = {size, opcodeName, summary}; };
	parser();
	ttrace::web::g_packetNotifier = nullptr;
	return result;
}

Parsed parseServer(uint16_t version, const Packet& packet) {
	return capture([&] { ServerPacketParser::parseDecryptedServerPacket(version, packet.bytes()); });
}

Parsed parseClient(uint16_t version, const Packet& packet) {
	return capture([&] { ClientPacketParser::parseDecryptedClientPacket(version, packet.bytes()); });
}

// Troca o tipo de servidor durante um teste e restaura no fim
class ServerType {
public:
	explicit ServerType(std::string type) : m_previous(OPENTIBIASERVER_TYPE) { OPENTIBIASERVER_TYPE = std::move(type); }

	~ServerType() { OPENTIBIASERVER_TYPE = m_previous; }

private:
	std::string m_previous;
};

// Atualizacao completa (0x8B, tipo 0) de um monstro ainda desconhecido pelo cliente
Packet creaturePacket(bool is1530) {
	Packet packet(0x8B);
	packet.u32(0x40000001).u8(0).u16(0x61).u32(0).u32(0x40000001).u8(1).text("Rat").u8(100).u8(2);
	packet.u16(21).zeros(5).u16(0);   // outfit e montaria
	packet.u8(0).u8(0).u16(134);      // luz e velocidade
	packet.u8(1).u8(4).u8(1).u16(9);  // um icone
	if (is1530) {
		packet.u8(1);              // byte extra do icone
		packet.u8(2).u8(5).u8(6);  // segunda lista: so os ids
	}
	packet.u8(0).u8(0).u8(0);  // skull, party e guild
	return packet.u8(1).u8(0).u8(0xFF).u8(0).u8(1);
}

#define CHECK_CONSUMED(result, packet) CHECK((result).consumed == (packet).bytes().size())

}  // namespace

TEST_CASE("Descricao de criatura ganha uma segunda lista de icones na 15.30", "[layouts]") {
	for (const uint16_t version : {1524, 1525, 1530}) {
		CAPTURE(version);
		const Packet packet = creaturePacket(version >= 1530);
		CHECK_CONSUMED(parseServer(version, packet), packet);
	}
}

TEST_CASE("Atualizacao de icones da criatura leva um byte por icone na 15.30", "[layouts]") {
	Packet old(0x8B);
	old.u32(1).u8(14).u8(1).u8(4).u8(1).u16(9);
	CHECK_CONSUMED(parseServer(1525, old), old);

	Packet current(0x8B);
	current.u32(1).u8(14).u8(1).u8(4).u8(1).u16(9).u8(0);
	CHECK_CONSUMED(parseServer(1530, current), current);

	const Packet secondList = Packet(0x8B).u32(1).u8(15).u8(2).u8(5).u8(6);
	CHECK_CONSUMED(parseServer(1530, secondList), secondList);
}

TEST_CASE("Fim do login na 15.30 tem moedas, campanha e tipo de mundo", "[layouts]") {
	const auto login = [] { return Packet(0x17).u32(1).u16(50).real(3).u8(0).u8(0).text("url"); };
	const Packet old = login().u16(25).u8(1);
	const Parsed parsedOld = parseServer(1525, old);
	CHECK_CONSUMED(parsedOld, old);
	CHECK(parsedOld.contains("coinPacket: 25, exivaButtonEnabled: enabled"));

	const Packet current = login().u8(25).u8(0).u8(2);
	const Parsed parsed = parseServer(1530, current);
	CHECK_CONSUMED(parsed, current);
	CHECK(parsed.contains("coinPacket: 25, campaignId: 0, worldType: 2"));
}

TEST_CASE("Filtro de tipos de mundo do ranking vira lista na 15.30", "[layouts]") {
	const auto server = [](bool is1530) {
		Packet packet(0xB1);
		packet.u8(0).u8(1).text("Antica").text("Antica");
		is1530 ? packet.u8(2).u8(0).u8(3) : packet.u8(0xFF);
		packet.u8(1).u8(1).u32(0xFFFFFFFF).text("(all)").u32(0xFFFFFFFF);
		return packet.u8(1).u8(0).text("Experience").u8(0).u16(1).u16(1).u8(0).u8(0xFF).u8(0).u8(1).u32(0);
	};
	CHECK_CONSUMED(parseServer(1525, server(false)), server(false));
	const Parsed parsed = parseServer(1530, server(true));
	CHECK_CONSUMED(parsed, server(true));
	CHECK(parsed.contains("gameWorldCategory: [0, 3], battlEyeWorldType: 1"));

	const Packet oldClient = Packet(0xB1).u8(0).u8(0).u32(0).text("Antica").u8(0xFF).u8(1).u16(1).u8(20);
	const Packet currentClient = Packet(0xB1).u8(0).u8(0).u32(0).text("Antica").u8(2).u8(0).u8(3).u8(1).u16(1).u8(20);
	CHECK_CONSUMED(parseClient(1525, oldClient), oldClient);
	const Parsed parsedClient = parseClient(1530, currentClient);
	CHECK_CONSUMED(parsedClient, currentClient);
	CHECK(parsedClient.contains("worldCat: [0, 3]"));
}

TEST_CASE("Saldo da moeda de troca com NPC passa a u32 na 15.30", "[layouts]") {
	const Packet old = Packet(0xEE).u8(0x3C).u64(7);
	const Packet current = Packet(0xEE).u8(0x3C).u32(7);
	const Packet bank = Packet(0xEE).u8(0).u64(7);
	CHECK_CONSUMED(parseServer(1525, old), old);
	CHECK_CONSUMED(parseServer(1530, current), current);
	CHECK_CONSUMED(parseServer(1530, bank), bank);
}

TEST_CASE("Historico da forja pede pagina e quantidade na 15.30", "[layouts]") {
	const Packet old = Packet(0xC0).u8(2);
	const Packet current = Packet(0xC0).u16(2).u8(9);
	CHECK_CONSUMED(parseClient(1525, old), old);
	const Parsed parsed = parseClient(1530, current);
	CHECK_CONSUMED(parsed, current);
	CHECK(parsed.contains("page: 2, entriesPerPage: 9"));
}

TEST_CASE("Chance de critico tem um setimo valor no cliente oficial", "[layouts]") {
	const auto stats = [](int chanceValues) {
		Packet packet(0xDA);
		packet.u8(13).u8(0).real(chanceValues).real(6).real(5).real(5);  // critico (chance e dano) e leeches
		packet.real(5).zeros(2 * 7).zeros(2 * 3);                        // investida, cleave, tiro perfeito e dano fixo
		packet.u16(0).u16(0).u16(0).u8(11).u16(0).u16(0).u8(0).real().u8(0).u8(0);  // arma
		packet.real().u16(0).u8(0).real(2).u8(0).real(2).u16(0).u16(0).u16(0).u16(0).u8(0).u8(0).u8(0);
		return packet.real(3).u8(0);
	};
	{
		const ServerType cipsoft("CIPSOFT");
		CHECK_CONSUMED(parseServer(1524, stats(6)), stats(6));
		CHECK_CONSUMED(parseServer(1532, stats(7)), stats(7));
	}
	const ServerType crystal("CRYSTAL");
	CHECK_CONSUMED(parseServer(1530, stats(6)), stats(6));
}

TEST_CASE("Cancelar ataque", "[layouts]") {
	const Packet old = Packet(0xA3).u32(0);
	const Packet current = Packet(0xA3).u32(0).u32(0);
	CHECK_CONSUMED(parseServer(1525, old), old);
	CHECK_CONSUMED(parseServer(1530, current), current);
}

TEST_CASE("Modos de luta perdem o primeiro byte na 15.25", "[layouts]") {
	const Packet old = Packet(0xA7).u8(1).u8(1).u8(0).u8(0);
	const Packet current = Packet(0xA7).u8(1).u8(0).u8(0);
	CHECK_CONSUMED(parseServer(1524, old), old);
	CHECK_CONSUMED(parseServer(1525, current), current);

	const Packet oldClient = Packet(0xA0).u8(1).u8(1).u8(0).u8(0);
	const Packet currentClient = Packet(0xA0).u8(1).u8(0).u8(0);
	CHECK_CONSUMED(parseClient(1524, oldClient), oldClient);
	CHECK_CONSUMED(parseClient(1525, currentClient), currentClient);
}

TEST_CASE("Dados e janela da forja usam um byte para o limite de po na 15.25", "[layouts]") {
	const auto prices = [] {
		Packet packet(0x86);
		packet.u8(1).u8(4).u8(1).u8(0).u64(25000);
		packet.u8(1).u8(1).u8(1);
		packet.u8(1).u8(0).u64(55000000);
		return packet.u8(1).u8(1).u64(65000000);
	};
	const Packet old = prices().zeros(4).u16(100).u16(225).zeros(7);
	const Packet current = prices().u8(5);
	CHECK_CONSUMED(parseServer(1524, old), old);
	const Parsed parsed = parseServer(1525, current);
	CHECK_CONSUMED(parsed, current);
	CHECK(parsed.contains("limite de po: 200"));

	const Packet oldWindow = Packet(0x87).u16(0).u16(0).u8(0).u8(0).u16(200);
	const Packet currentWindow = Packet(0x87).u16(0).u16(0).u8(0).u8(0).u8(5);
	const Parsed parsedOld = parseServer(1524, oldWindow);
	const Parsed parsedCurrent = parseServer(1525, currentWindow);
	CHECK_CONSUMED(parsedOld, oldWindow);
	CHECK_CONSUMED(parsedCurrent, currentWindow);
	CHECK(parsedOld.contains("dustLevel: 200"));
	CHECK(parsedCurrent.contains("dustLevel: 200"));
}

TEST_CASE("Lista do bestiario", "[layouts]") {
	const Packet old = Packet(0xD6).text("Mammal").u16(2).u16(21).u8(0).u16(0).u16(22).u8(3).u8(1).u16(0).u16(0);
	const Packet current =
	    Packet(0xD6).text("Mammal").u16(2).u16(21).u8(0).u8(0).u16(0).u16(22).u8(1).u8(3).u8(2).u8(1).u16(0).u16(0);
	CHECK_CONSUMED(parseServer(1525, old), old);
	const Parsed parsed = parseServer(1530, current);
	CHECK_CONSUMED(parsed, current);
	CHECK(parsed.contains("isLeaderKilled: 1, progress: 3, difficulty: 2, occurrence: 1"));
}

TEST_CASE("Criatura do bestiario", "[layouts]") {
	const ServerType crystal("CRYSTAL");
	const auto header = [](uint8_t progress) {
		return Packet(0xD7).u16(21).text("Mammal").u8(progress).u16(0).u16(0).u32(0).u16(25).u16(250).u16(500);
	};

	// Ate a 15.25 a raridade e a lista de itens vem mesmo sem progresso
	const Packet old = header(0).u8(1).u8(0).u8(0);
	CHECK_CONSUMED(parseServer(1525, old), old);

	const Packet locked = header(0).u8(0).u8(1);
	CHECK_CONSUMED(parseServer(1530, locked), locked);
	{
		const ServerType cipsoft("CIPSOFT");
		const Packet officialLocked = header(0).u8(0);
		CHECK_CONSUMED(parseServer(1530, officialLocked), officialLocked);
	}

	const Packet started = header(1).u8(7).u8(3).u8(2).u8(1).u16(0).u8(1).u8(0);
	const Parsed parsed = parseServer(1530, started);
	CHECK_CONSUMED(parsed, started);
	CHECK(parsed.contains("leaderCharmPoints: 7, bestiaryStars: 3, bestiaryOccurrence: 2, lootList: 1"));
}

TEST_CASE("Criaturas disponiveis para charms no Crystal Server", "[layouts]") {
	const ServerType crystal("CRYSTAL");
	const auto header = [](uint16_t races) { return Packet(0xD8).u64(0).u8(1).u8(0).u8(0).u8(0).u8(2).u16(races); };

	// Cliente oficial: livre, so charms menores, e com um charm menor atribuido
	const Packet official = header(3).u16(21).u8(0).u8(0).u16(22).u8(1).u8(0).u16(23).u8(0).u8(1).u8(2);
	const Parsed parsed = parseServer(1524, official);
	CHECK_CONSUMED(parsed, official);
	CHECK(parsed.contains("raceId: 23"));
	CHECK(parsed.contains("hasAssignedCharm: 1, assignedCharmType: 2"));

	// OTClient/OTCR: um u32 por criatura
	const Packet otclient = header(2).u32(21).u32(2500);
	const Parsed parsedOtclient = parseServer(1524, otclient);
	CHECK_CONSUMED(parsedOtclient, otclient);
	CHECK(parsedOtclient.contains("raceId: 2500"));
}

TEST_CASE("Estatisticas de defesa perdem os bonus de taticas na 15.25", "[layouts]") {
	const auto stats = [](bool hasTactics) {
		Packet packet(0xDA);
		packet.u8(14).u8(0).real(5).u32(0).u16(0).real().u16(0).u16(0).u16(0).u16(0).u16(0).u8(6).u16(0).u16(0);
		if (hasTactics) {
			packet.u16(0);
		}
		packet.real(hasTactics ? 6 : 5);
		return packet.u8(1).u8(4).u8(0).real();
	};
	CHECK_CONSUMED(parseServer(1524, stats(true)), stats(true));
	CHECK_CONSUMED(parseServer(1525, stats(false)), stats(false));
}

TEST_CASE("Posturas ativas substituem a virtude na 15.25", "[layouts]") {
	const Packet old = Packet(0xC1).u8(2).u8(3);
	const Packet current = Packet(0xC1).u8(2).u8(2).u16(294).u16(301);
	CHECK_CONSUMED(parseServer(1524, old), old);
	const Parsed parsed = parseServer(1525, current);
	CHECK_CONSUMED(parsed, current);
	CHECK(parsed.contains("[294, 301]"));

	const Packet harmony = Packet(0xC1).u8(0).u8(4);
	CHECK(parseServer(1525, harmony).contains("HARMONY ACTION, value: 4"));
}

TEST_CASE("Proficiencia de arma", "[layouts]") {
	const Packet old = Packet(0xC4).u16(3264).u32(100).u8(1).u8(0).u8(1);
	const Packet current = Packet(0xC4).u16(3264).u32(100).u8(1).u8(0).u8(1).u8(1).u8(0).u8(1).u16(300).u8(2);
	CHECK_CONSUMED(parseServer(1525, old), old);
	CHECK_CONSUMED(parseServer(1530, current), current);

	const Packet pickOffer = Packet(0xB3).u8(8).u16(3264).u8(0).u8(1).u8(2).u8(0);
	const Parsed parsed = parseClient(1530, pickOffer);
	CHECK_CONSUMED(parsed, pickOffer);
	CHECK(parsed.contains("offerIndex 2"));

	const Packet clearSlot = Packet(0xB3).u8(9).u16(3264).u8(0).u8(1).u8(0xF2);
	CHECK_CONSUMED(parseClient(1530, clearSlot), clearSlot);
}

TEST_CASE("Opcodes reaproveitados a partir da 15.30", "[layouts]") {
	const Packet reshape = Packet(0xBB).u16(3264).u8(0).u8(1).u8(2).u16(300).u8(0).u16(301).u8(0);
	const Parsed parsedReshape = parseServer(1530, reshape);
	CHECK_CONSUMED(parsedReshape, reshape);
	CHECK(parsedReshape.opcodeName == "SERVER_WEAPON_PROFICIENCY_RESHAPE_OFFERS");
	const Packet hunting = Packet(0xBB).u8(0).u8(0).u8(1).u32(0);
	const Parsed parsedHunting = parseServer(1525, hunting);
	CHECK_CONSUMED(parsedHunting, hunting);
	CHECK(parsedHunting.opcodeName == "SERVER_TASK_HUNTING_DATA");

	const Packet gem = Packet(0xC5).u16(12);
	const Parsed parsedGem = parseServer(1530, gem);
	CHECK_CONSUMED(parsedGem, gem);
	CHECK(parsedGem.contains("gemIndex: 12"));

	const Packet guildMessage = Packet(0xAE).text("Bem-vindos");
	const Parsed parsedMessage = parseServer(1530, guildMessage);
	CHECK_CONSUMED(parsedMessage, guildMessage);
	CHECK(parsedMessage.contains("Bem-vindos"));
	const Packet channel = Packet(0xAE).u16(3);
	CHECK_CONSUMED(parseServer(1525, channel), channel);
}

TEST_CASE("Banners de tarefas, magias e Echo Warden", "[layouts]") {
	for (const Packet& packet : {Packet(0x75).u8(11).u16(21), Packet(0x75).u8(12).u16(21), Packet(0x75).u8(13).u32(294),
	                             Packet(0x75).u8(14).u16(21).u32(5)}) {
		CHECK_CONSUMED(parseServer(1530, packet), packet);
	}
}

TEST_CASE("Mapa da cyclopedia", "[layouts]") {
	const Packet old = Packet(0xDD).u8(5).u16(7).u8(7).u8(1).position().u8(0);
	const Packet current = Packet(0xDD).u8(5).u16(7).u8(1).u8(7).u8(1).position().u8(0);
	CHECK_CONSUMED(parseServer(1524, old), old);
	CHECK_CONSUMED(parseServer(1530, current), current);

	const Packet exploring = Packet(0xDD).u8(11).u16(42);
	CHECK_CONSUMED(parseServer(1530, exploring), exploring);

	const Packet donation = Packet(0xDB).u8(1).u16(7).u32(5000).u8(0);
	const Parsed parsed = parseClient(1530, donation);
	CHECK_CONSUMED(parsed, donation);
	CHECK(parsed.contains("areaId 7 amount 5000"));
}

TEST_CASE("Selecao de dificuldade do boss", "[layouts]") {
	const Packet close = Packet(0x2F).u8(1);
	CHECK_CONSUMED(parseServer(1530, close), close);

	Packet open(0x2F);
	open.u8(0).u32(1).u8(0).u16(2000).u16(0).u16(10).u16(8).u32(1500);
	open.text("a").text("b").text("").text("").text("").u16(0).u8(1).text("mais dano").u8(1).text("mais loot");
	const Parsed parsed = parseServer(1530, open);
	CHECK_CONSUMED(parsed, open);
	CHECK(parsed.contains("mais loot"));

	const Packet start = Packet(0xC2).u32(1).u8(0).u16(12).u8(0);
	CHECK_CONSUMED(parseClient(1530, start), start);
	const Packet cancel = Packet(0xC2).u32(1).u8(1);
	CHECK_CONSUMED(parseClient(1530, cancel), cancel);
}

TEST_CASE("Modificacoes de magias e texto para denuncia", "[layouts]") {
	const Packet spells = Packet(0x60).u16(2).u16(294).u8(1).u32(2).u16(301).u8(1).u32(3);
	CHECK_CONSUMED(parseServer(1530, spells), spells);

	const Packet report = Packet(0x81).u32(0).text("texto").text("autor");
	CHECK_CONSUMED(parseServer(1530, report), report);
	const Packet request = Packet(0x9D).position().u16(2819).u8(1);
	CHECK_CONSUMED(parseClient(1530, request), request);
}

TEST_CASE("Sistema de amigos", "[layouts]") {
	const auto outfit = [](Packet& packet) -> Packet& { return packet.u16(128).zeros(5); };

	Packet list(0x74);
	list.u8(2).u16(1).u32(10).u32(20).text("Alguem").text("").text("Mundo").text("Knight").u16(100);
	outfit(list).u8(1).u32(10);

	Packet profile(0x74);
	profile.u8(5).u32(10).u8(1).u8(0).u8(1).u8(1).u32(0).u8(1).text("Sage").u8(0);
	profile.u8(1).u32(20).text("Alguem").u8(1).text("").text("Mundo").text("Knight").u16(100).u8(1).u16(0).u16(3031);

	const std::vector<Packet> packets = {
	    list,
	    profile,
	    Packet(0x74).u8(0).u8(1).text("erro"),
	    Packet(0x74).u8(1),
	    Packet(0x74).u8(3).u16(1).u8(1).u32(10).text("Alguem").text("").text("Outro").u32(1),
	    Packet(0x74).u8(4).u16(1).u32(10).text("Alguem").u32(1),
	    Packet(0x74).u8(5).u32(0).u8(0).u8(0).u8(0).u8(0),
	    Packet(0x74).u8(6).u8(1).u32(1).text("Badge").text("descricao").u8(1).u8(0),
	    Packet(0x74).u8(7),
	    Packet(0x74).u8(8).u8(1).u8(0).u8(1).u8(1).u8(0),
	};
	for (const Packet& packet : packets) {
		CAPTURE(static_cast<int>(packet.bytes()[1]));
		CHECK_CONSUMED(parseServer(1530, packet), packet);
	}

	for (const Packet& packet : {Packet(0x81).u8(0), Packet(0x81).u8(3).u32(10), Packet(0x81).u8(4).u32(10).u8(1),
	                             Packet(0x81).u8(11).text("Alguem"), Packet(0x81).u8(13).u32(1).u8(1),
	                             Packet(0x81).u8(14).u8(2), Packet(0x81).u8(16).u8(0).u8(1).u8(1).u8(0)}) {
		CAPTURE(static_cast<int>(packet.bytes()[1]));
		CHECK_CONSUMED(parseClient(1530, packet), packet);
	}
}

TEST_CASE("Fala do cliente com mira na 15.25", "[layouts]") {
	const Packet plain = Packet(0x96).u8(1).text("oi");
	CHECK_CONSUMED(parseClient(1524, plain), plain);
	CHECK_CONSUMED(parseClient(1525, plain), plain);

	const Packet noAim = Packet(0x96).u8(1).text("exura").u8(0);
	CHECK_CONSUMED(parseClient(1525, noAim), noAim);

	const Packet aimed = Packet(0x96).u8(1).text("exevo").u8(2).position().u8(9);
	const Parsed parsed = parseClient(1525, aimed);
	CHECK_CONSUMED(parsed, aimed);
	CHECK(parsed.contains("aimMode: 2 aimPosition: (1000,1001,7) sequence: 9"));

	// Modo 3 (alvo ou si mesmo) nao leva posicao
	const Packet onTarget = Packet(0x96).u8(1).text("exura sio").u8(3);
	CHECK_CONSUMED(parseClient(1525, onTarget), onTarget);
}

TEST_CASE("Opcoes do cliente e treino offline", "[layouts]") {
	const Packet options = Packet(0x2E).u8(0).u8(1);
	CHECK_CONSUMED(parseClient(1524, options), options);
	CHECK(parseClient(1524, Packet(0x74).u8(6)).contains("Fist"));
}

TEST_CASE("Login do cliente Linux com e sem as strings extras", "[layouts]") {
	const auto login = [](bool hasExtraStrings) {
		Packet packet(0x0A);
		packet.u16(4).u16(1524).u32(1524).text("15.24").text("hash").u8(0);
		packet.u8(0).zeros(16).u8(0).text("sessao");
		if (hasExtraStrings) {
			packet.text("Ubuntu").text("24.04");
		}
		return packet.text("Fulano").u32(0x6950A1B2).u8(77).zeros(40);
	};
	for (const bool hasExtraStrings : {false, true}) {
		CAPTURE(hasExtraStrings);
		const Packet packet = login(hasExtraStrings);
		const Parsed parsed = parseClient(1524, packet);
		CHECK_CONSUMED(parsed, packet);
		CHECK(parsed.contains("characterName = 'Fulano'"));
	}
}
