#pragma once

#include <cstdint>
#include <functional>
#include <sstream>
#include <string>
#include <syncstream>
#include <vector>

namespace ttrace::web {

// ============================================================================
// Structs de dados capturados - acumulados durante o parsing de pacotes
// ============================================================================

/// Item capturado de getItem() durante o parsing de pacotes
struct CapturedItem {
	uint16_t itemId = 0;
	std::string name;
	bool isContainer = false;
	bool isStackable = false;
	uint8_t count = 0;
};

/// Outfit capturado de getOutfit() durante o parsing de pacotes
struct CapturedOutfit {
	uint16_t lookType = 0;
	uint8_t head = 0, body = 0, legs = 0, feet = 0, addons = 0;
	uint16_t mount = 0;
};

// ============================================================================
// Captura de Resumo - captura a saida de log do parser para o painel web
// ============================================================================

/// Buffer thread-local que acumula texto dos structs de log do parser (CyanLog, GreenLog, etc.)
inline thread_local std::ostringstream g_summaryCapture;

/// Quando true, TeeOStream tambem escreve em g_summaryCapture
inline thread_local bool g_capturingSummary = false;

/// Acumuladores thread-local para itens e outfits parseados durante um pacote
inline thread_local std::vector<CapturedItem> g_capturedItems;
inline thread_local std::vector<CapturedOutfit> g_capturedOutfits;

/// ID de mensagem thread-local — incrementado no inicio de cada mensagem de rede.
/// Todos os pacotes parseados da mesma mensagem de rede compartilham o mesmo messageId.
inline thread_local uint64_t g_currentMessageId = 0;

/// Chamar no inicio de cada nova mensagem de rede (antes do loop de pacotes)
inline void nextMessage() {
	++g_currentMessageId;
}

/// Inicia a captura da saida do parser no buffer de resumo
inline void startCapture() {
	g_summaryCapture.str("");
	g_summaryCapture.clear();
	g_capturedItems.clear();
	g_capturedOutfits.clear();
	g_capturingSummary = true;
}

/// Para a captura e retorna o texto de resumo acumulado
inline std::string stopCapture() {
	g_capturingSummary = false;
	std::string result = g_summaryCapture.str();
	g_summaryCapture.str("");
	g_summaryCapture.clear();
	return result;
}

/// Captura um item parseado por getItem()
inline void captureItem(uint16_t itemId, const std::string& name, bool isContainer, bool isStackable, uint8_t count) {
	if (g_capturingSummary) {
		g_capturedItems.push_back({itemId, name, isContainer, isStackable, count});
	}
}

/// Captura um outfit parseado por getOutfit()
inline void captureOutfit(uint16_t lookType, uint8_t head, uint8_t body, uint8_t legs, uint8_t feet, uint8_t addons,
                          uint16_t mount = 0) {
	if (g_capturingSummary) {
		g_capturedOutfits.push_back({lookType, head, body, legs, feet, addons, mount});
	}
}

// ============================================================================
// TeeOStream - escreve tanto no console (osyncstream) quanto no buffer de captura
// ============================================================================

/// Substituto direto para std::osyncstream que duplica a saida para o buffer de captura.
/// Usado como o membro `out` nos structs de log (CyanLog, GreenLog, etc.)
struct TeeOStream {
	std::osyncstream& m_primary;

	template <typename T>
	TeeOStream& operator<<(const T& val) {
		static_cast<std::ostream&>(m_primary) << val;
		if (g_capturingSummary) {
			g_summaryCapture << val;
		}
		return *this;
	}
};

// ============================================================================
// Callback global de notificacao de pacotes
// ============================================================================

/// Callback global para notificar pacotes parseados ao painel web.
/// Definido em main.cpp, chamado pelos parsers de pacotes (readServerPacket / readClientPacket).
inline std::function<void(const std::string& direction,  // "client" ou "server"
                          uint8_t opcode, const std::string& opcodeName, size_t packetSize,
                          const uint8_t* payloadData,  // bytes brutos do pacote
                          size_t payloadLen,
                          const std::string& summary  // texto de interpretacao parseado
                          )>
    g_packetNotifier;

}  // namespace ttrace::web
