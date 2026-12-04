#pragma once

// Utilitarios comuns para o TibiaTrace
// Fornece auxiliares de manipulacao de bytes e depuracao

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <format>
#include <fstream>
#include <limits>
#include <mutex>
#include <spdlog/sinks/base_sink.h>
#include <spdlog/spdlog.h>
#include <string>
#include <string_view>
#include <vector>

namespace ttrace::utils::common {

// ============================================================================
// Logger de Arquivo - salva TODAS as mensagens de log em arquivos com timestamp
// ============================================================================
class FileLogger {
public:
	static FileLogger& instance() {
		static FileLogger inst;
		return inst;
	}

	void log(const std::string& message) {
		std::lock_guard<std::mutex> lock(m_mutex);
		ensureFileOpen();
		if (m_file.is_open()) {
			m_file << message << "\n";
			m_file.flush();
		}
	}

	void logLine(const std::string& message) {
		std::lock_guard<std::mutex> lock(m_mutex);
		ensureFileOpen();
		if (m_file.is_open()) {
			m_file << message << "\n";
		}
	}

	void flush() {
		std::lock_guard<std::mutex> lock(m_mutex);
		if (m_file.is_open()) {
			m_file.flush();
		}
	}

private:
	FileLogger() = default;

	~FileLogger() {
		if (m_file.is_open()) {
			m_file.close();
		}
	}

	void ensureFileOpen() {
		if (m_file.is_open())
			return;

		// Criar diretorio de logs
		std::error_code ec;
		std::filesystem::create_directories("logs", ec);

		// Gerar nome do arquivo com timestamp YYYYMMDD_HHMMSS
		std::time_t t = std::time(nullptr);
		std::tm tm{};
#ifdef _WIN32
		localtime_s(&tm, &t);
#else
		localtime_r(&t, &tm);
#endif
		char buf[32];
		std::strftime(buf, sizeof(buf), "%Y%m%d_%H%M%S", &tm);

		m_filename = std::string("logs/") + buf + "_trace.log";
		m_file.open(m_filename, std::ios::out | std::ios::app);

		if (m_file.is_open()) {
			m_file << "=== TibiaTrace Log - " << buf << " ===\n\n";
		}
	}

	std::ofstream m_file;
	std::mutex m_mutex;
	std::string m_filename;
};

// ============================================================================
// Sink personalizado do spdlog que escreve no nosso FileLogger
// ============================================================================
template <typename Mutex>
class FileLoggerSink : public spdlog::sinks::base_sink<Mutex> {
protected:
	void sink_it_(const spdlog::details::log_msg& msg) override {
		// Formatar a mensagem
		spdlog::memory_buf_t formatted;
		spdlog::sinks::base_sink<Mutex>::formatter_->format(msg, formatted);
		std::string formattedStr = fmt::to_string(formatted);

		// Remover quebra de linha final se presente
		if (!formattedStr.empty() && formattedStr.back() == '\n') {
			formattedStr.pop_back();
		}

		FileLogger::instance().logLine(formattedStr);
	}

	void flush_() override { FileLogger::instance().flush(); }
};

using FileLoggerSinkMt = FileLoggerSink<std::mutex>;

// Funções utilitárias para leitura/escrita de bytes em little-endian
// ============================================================================

inline uint16_t readU16LittleEndian(const uint8_t* buffer) {
	return static_cast<uint16_t>(buffer[0]) | (static_cast<uint16_t>(buffer[1]) << 8);
}

inline uint32_t readU32LittleEndian(const uint8_t* buffer) {
	return static_cast<uint32_t>(buffer[0]) | (static_cast<uint32_t>(buffer[1]) << 8) |
	       (static_cast<uint32_t>(buffer[2]) << 16) | (static_cast<uint32_t>(buffer[3]) << 24);
}

inline void writeU32LittleEndian(uint8_t* buffer, uint32_t value) {
	buffer[0] = static_cast<uint8_t>(value & 0xFF);
	buffer[1] = static_cast<uint8_t>((value >> 8) & 0xFF);
	buffer[2] = static_cast<uint8_t>((value >> 16) & 0xFF);
	buffer[3] = static_cast<uint8_t>((value >> 24) & 0xFF);
}

// ============================================================================
// Funcao auxiliar global para hexdump (usada por varias partes do codigo)
// ============================================================================
inline void hexdumpPacketOne(const std::string& spdlogPrefix, const char* prefix, const uint8_t* data, size_t len,
                             bool hex = true, bool ascii = false) {
	if (!data || len == 0) {
		spdlog::info("{} <empty>", prefix);
		return;
	}

	const auto logLevelFromPrefix = [](std::string_view prefix) {
		if (prefix == "debug") {
			return spdlog::level::debug;
		}
		if (prefix == "warn") {
			return spdlog::level::warn;
		}
		if (prefix == "error") {
			return spdlog::level::err;
		}

		return spdlog::level::info;
	};

	const auto level = logLevelFromPrefix(spdlogPrefix);

	std::string hexDump;
	hexDump.reserve(len * 3 + 32);

	std::string asciiDump;
	asciiDump.reserve(len + 32);

	for (size_t i = 0; i < len; ++i) {
		char buffer[4];
		std::snprintf(buffer, sizeof(buffer), "%02X ", data[i]);
		hexDump += buffer;

		unsigned char c = data[i];
		if (c >= 32 && c < 127) {
			asciiDump.push_back(static_cast<char>(c));
		} else {
			asciiDump.push_back('.');
		}
	}

	if (!hexDump.empty() && hexDump.back() == ' ') {
		hexDump.pop_back();
	}

	if (hex) {
		spdlog::log(level, "{} (total bytes: {}) hex = [{}]", prefix, len, hexDump);
	}

	if (ascii) {
		spdlog::log(level, "{} ascii = [{}]", prefix, asciiDump);
	}
}

inline void spacer(std::size_t width = 77) {
	std::cout << std::string(width, '-') << '\n';
}

inline bool isAsciiPrintable(uint8_t c) {
	return c >= 32 && c < 127;
}

// Verificar se a posicao esta no prefixo de tamanho de uma string (tamanho U16 + dados da string)
inline bool isLikelyString(const uint8_t* data, size_t dataLen, size_t offset) {
	if (offset + 2 > dataLen)
		return false;

	uint16_t strLen = static_cast<uint16_t>(data[offset]) | (static_cast<uint16_t>(data[offset + 1]) << 8);

	// Validacao do tamanho da string: tamanho razoavel e cabe no buffer
	// Limite aumentado para 8192 para lidar com strings maiores (descricoes de itens, dialogos de NPCs, etc.)
	if (strLen == 0 || strLen > 8192 || offset + 2 + strLen > dataLen) {
		return false;
	}

	// Verificar se todos os caracteres sao ASCII imprimiveis
	size_t printableCount = 0;
	size_t maxConsecutiveNonPrintable = 0;
	size_t currentConsecutiveNonPrintable = 0;

	for (size_t i = 0; i < strLen; ++i) {
		uint8_t c = data[offset + 2 + i];
		if (isAsciiPrintable(c)) {
			++printableCount;
			currentConsecutiveNonPrintable = 0;
		} else {
			++currentConsecutiveNonPrintable;
			if (currentConsecutiveNonPrintable > maxConsecutiveNonPrintable) {
				maxConsecutiveNonPrintable = currentConsecutiveNonPrintable;
			}
		}
	}

	// Validacao rigorosa para strings:
	// - Pelo menos 95% devem ser caracteres imprimiveis
	// - No maximo 3 caracteres nao imprimiveis consecutivos
	bool hasEnoughPrintable = (printableCount * 100 / strLen) >= 95;
	bool noLongNonPrintableRuns = maxConsecutiveNonPrintable <= 3;

	return hasEnoughPrintable && noLongNonPrintableRuns;
}

// Verificar se a posicao atual esta dentro de uma string olhando 2 bytes atras para o tamanho
// Isto e util ao analisar byte-a-byte e encontramos um caractere imprimivel
inline bool isInsideString(const uint8_t* data, size_t dataLen, size_t pos, size_t& stringStart, size_t& stringLen) {
	// Precisa de pelo menos 2 bytes antes da posicao atual para o tamanho U16
	if (pos < 2)
		return false;

	size_t lengthPos = pos - 2;

	// Verificar se ha uma string valida comecando em lengthPos
	if (isLikelyString(data, dataLen, lengthPos)) {
		uint16_t strLen = static_cast<uint16_t>(data[lengthPos]) | (static_cast<uint16_t>(data[lengthPos + 1]) << 8);

		// Verificar se a posicao atual esta dentro dos dados da string
		if (pos >= lengthPos + 2 && pos < lengthPos + 2 + strLen) {
			stringStart = lengthPos;
			stringLen = strLen;
			return true;
		}
	}

	return false;
}

inline std::string extractString(const uint8_t* data, size_t dataLen, size_t offset, size_t& outLen) {
	if (offset + 2 > dataLen) {
		outLen = 0;
		return "";
	}

	uint16_t strLen = static_cast<uint16_t>(data[offset]) | (static_cast<uint16_t>(data[offset + 1]) << 8);

	if (strLen == 0 || offset + 2 + strLen > dataLen) {
		outLen = 0;
		return "";
	}

	outLen = strLen;
	std::string result;
	result.reserve(strLen);
	for (size_t i = 0; i < strLen; ++i) {
		uint8_t c = data[offset + 2 + i];
		result.push_back(isAsciiPrintable(c) ? static_cast<char>(c) : '.');
	}
	return result;
}

// ============================================================================
// Deteccao de double (1 byte precisao + 4 bytes valor escalado = 5 bytes)
// Formato: precisao (U8) + valorEscalado (U32)
// Valor = (valorEscalado - INT32_MAX) / (10^precisao)
// ============================================================================
constexpr double SCALING_BASE = 10.0;

struct DoubleInfo {
	uint8_t precision;
	uint32_t scaledValue;
	double value;
	bool isValid;
};

inline DoubleInfo decodeDouble(const uint8_t* data, size_t dataLen, size_t offset) {
	DoubleInfo result = {0, 0, 0.0, false};

	if (offset + 5 > dataLen) {
		return result;
	}

	result.precision = data[offset];
	result.scaledValue = static_cast<uint32_t>(data[offset + 1]) | (static_cast<uint32_t>(data[offset + 2]) << 8) |
	                     (static_cast<uint32_t>(data[offset + 3]) << 16) |
	                     (static_cast<uint32_t>(data[offset + 4]) << 24);

	// Decodificar valor
	double value = static_cast<double>(result.scaledValue) - static_cast<double>(std::numeric_limits<int32_t>::max());
	value = value / std::pow(SCALING_BASE, result.precision);
	result.value = value;

	// Validar: precisao deve ser razoavel (0-10), e valor deve estar na faixa tipica do jogo
	if (result.precision <= 10) {
		// Verificar se o valor esta em uma faixa razoavel para valores do jogo
		// (-1000000 a 1000000 cobre a maioria dos valores do jogo como vida, mana, porcentagens, etc.)
		if (result.value >= -1000000.0 && result.value <= 1000000.0) {
			result.isValid = true;
		}
	}

	return result;
}

// ============================================================================
// Deteccao de timestamp (timestamps Unix - segundos desde 1970)
// Faixa valida: 2000-01-01 a 2100-01-01
// ============================================================================
struct TimestampInfo {
	uint32_t timestamp;
	std::string formatted;
	bool isValid;
};

inline TimestampInfo decodeTimestamp(const uint8_t* data, size_t dataLen, size_t offset) {
	TimestampInfo result = {0, "", false};

	if (offset + 4 > dataLen) {
		return result;
	}

	result.timestamp = static_cast<uint32_t>(data[offset]) | (static_cast<uint32_t>(data[offset + 1]) << 8) |
	                   (static_cast<uint32_t>(data[offset + 2]) << 16) | (static_cast<uint32_t>(data[offset + 3]) << 24);

	// Obter ano atual
	std::time_t now = std::time(nullptr);
	std::tm nowTm{};
#ifdef _WIN32
	gmtime_s(&nowTm, &now);
#else
	gmtime_r(&now, &nowTm);
#endif
	int currentYear = nowTm.tm_year + 1900;

	// Converter timestamp para verificar o ano
	std::time_t t = static_cast<std::time_t>(result.timestamp);
	std::tm tm{};
#ifdef _WIN32
	gmtime_s(&tm, &t);
#else
	gmtime_r(&t, &tm);
#endif
	int timestampYear = tm.tm_year + 1900;

	// Aceitar apenas se o ano for o atual, anterior ou proximo (ex.: 2024, 2025, 2026)
	if (timestampYear >= currentYear - 1 && timestampYear <= currentYear + 1) {
		result.isValid = true;

		char buf[32];
		std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tm);
		result.formatted = buf;
	}

	return result;
}

// ============================================================================
// Historico de pacotes parseados na mensagem atual (thread-local)
// Usado para que, quando um pacote falha, o log do erro mostre todos os
// pacotes que foram lidos com sucesso ate o ponto da falha.
// ============================================================================
struct ParsedPacketInfo {
	size_t index;                // Numero do pacote (1-based) na mensagem
	size_t offset;               // Offset onde o pacote comeca na mensagem completa
	size_t size;                 // Tamanho consumido pelo pacote (em bytes)
	uint8_t opcode;              // Opcode (primeiro byte do pacote)
	std::string opcodeName;      // Nome resolvido (magic_enum), pode ser vazio
	std::vector<uint8_t> bytes;  // Bytes consumidos por este pacote (inclui opcode)
};

inline std::vector<ParsedPacketInfo>& currentParsedPackets() {
	thread_local std::vector<ParsedPacketInfo> packets;
	return packets;
}

inline void resetParsedPackets() {
	currentParsedPackets().clear();
}

inline void recordParsedPacket(ParsedPacketInfo info) {
	currentParsedPackets().push_back(std::move(info));
}

inline void analyzePacketBytes(const std::string& spdlogPrefix, const char* prefix, const uint8_t* data, size_t dataLen,
                               size_t packetStartPos = 0, size_t errorPos = 0) {
	if (!data || dataLen == 0) {
		spdlog::error("{} <empty buffer>", prefix);
		return;
	}

	const auto logLevel = [](std::string_view p) {
		if (p == "debug")
			return spdlog::level::debug;
		if (p == "warn")
			return spdlog::level::warn;
		if (p == "error")
			return spdlog::level::err;
		return spdlog::level::info;
	}(spdlogPrefix);

	// Lambda auxiliar para log (spdlog ja escreve no arquivo via FileLoggerSink)
	auto logBoth = [&](const std::string& msg) { spdlog::log(logLevel, "{}", msg); };

	// Mostrar mensagem completa para mensagens <= 3000 bytes, caso contrario mostrar janela ao redor do erro
	size_t startPos = 0;
	size_t endPos = dataLen;

	if (dataLen > 3000) {
		// Para mensagens grandes, mostrar do inicio do pacote ate o fim
		startPos = packetStartPos;
		endPos = dataLen;
	}

	// Cabecalho
	logBoth("+==============================================================================");
	logBoth(std::format("| {} - BYTE ANALYSIS", prefix));
	if (dataLen > 3000) {
		logBoth(std::format("| Message: {} bytes (showing bytes {}-{}) | Current packet at offset: {} | Error at: {}",
		                    dataLen, startPos, endPos - 1, packetStartPos, packetStartPos + errorPos));
	} else {
		logBoth(std::format("| Message: {} bytes | Current packet at offset: {} | Error at: {}", dataLen, packetStartPos,
		                    packetStartPos + errorPos));
	}
	logBoth("+==============================================================================");

	// Lista os pacotes ja parseados com sucesso ANTES do erro, e marca o pacote
	// que falhou. Isso ajuda a identificar exatamente onde estamos na sequencia.
	const auto& history = currentParsedPackets();
	if (!history.empty() || packetStartPos < dataLen) {
		logBoth(std::format("| PACKETS PARSED IN THIS MESSAGE (before error) - total: {}", history.size()));
		logBoth("| ------------------------------------------------------------------------------");
		if (history.empty()) {
			logBoth("|   <none - error occurred on the first packet of the message>");
		} else {
			for (const auto& p : history) {
				logBoth(std::format("|   #{:<3} offset={:<6} size={:<5} opcode=0x{:02X} ({})", p.index, p.offset, p.size,
				                    p.opcode, p.opcodeName.empty() ? "UNKNOWN" : p.opcodeName));
				if (!p.bytes.empty()) {
					std::string hexLine;
					hexLine.reserve(p.bytes.size() * 3);
					for (size_t i = 0; i < p.bytes.size(); ++i) {
						hexLine += std::format("{:02X}", p.bytes[i]);
						if (i + 1 < p.bytes.size())
							hexLine += ' ';
					}
					logBoth(std::format("|         HEX: {}", hexLine));
				}
			}
		}
		if (packetStartPos < dataLen) {
			uint8_t failingOpcode = data[packetStartPos];
			logBoth("| ------------------------------------------------------------------------------");
			logBoth(std::format("| >>> FAILING PACKET #{} at offset={} opcode=0x{:02X} (failed at relative pos {}) <<<",
			                    history.size() + 1, packetStartPos, failingOpcode, errorPos));
		}
		logBoth("+==============================================================================");
	}

	// Dump hexadecimal com ASCII (do inicio do pacote ate o fim da mensagem)
	std::string hexLine, asciiLine;
	size_t windowSize = endPos - startPos;
	hexLine.reserve(windowSize * 3 + 32);
	asciiLine.reserve(windowSize + 32);

	for (size_t i = startPos; i < endPos; ++i) {
		char buf[8];
		if (i == errorPos) {
			std::snprintf(buf, sizeof(buf), "[%02X]", data[i]);
		} else {
			std::snprintf(buf, sizeof(buf), "%02X ", data[i]);
		}
		hexLine += buf;

		uint8_t c = data[i];
		asciiLine.push_back(isAsciiPrintable(c) ? static_cast<char>(c) : '.');
	}

	logBoth(std::format("| HEX:   {}", hexLine));
	logBoth(std::format("| ASCII: {}", asciiLine));
	logBoth("+==============================================================================");

	// Analise byte-a-byte (do inicio do pacote ate o fim da mensagem)
	// Limitar a janela de analise byte-a-byte: na pratica so os primeiros bytes
	// apos o ponto de falha sao uteis para diagnostico. Dump irrestrito gera
	// milhares de linhas em mensagens grandes (login, map description).
	constexpr size_t BYTE_BY_BYTE_MAX = 48;
	const size_t analysisEndPos = std::min(endPos, startPos + BYTE_BY_BYTE_MAX);
	logBoth(std::format("| BYTE-BY-BYTE ANALYSIS (from pos {} to {}{}):", startPos, analysisEndPos - 1,
	                    analysisEndPos < endPos ? std::format(", truncated of {}", endPos - analysisEndPos) : ""));
	logBoth("| ------------------------------------------------------------------------------");

	for (size_t pos = startPos; pos < analysisEndPos; ++pos) {
		std::string interpretation;

		// U8 (8 bits sem sinal)
		uint8_t u8Val = data[pos];
		char asciiChar = isAsciiPrintable(u8Val) ? static_cast<char>(u8Val) : '.';

		interpretation = std::format("U8={:<3} ASCII='{}'", u8Val, asciiChar);

		// U16 (se 2 bytes disponiveis)
		if (pos + 2 <= dataLen) {
			uint16_t u16Val = static_cast<uint16_t>(data[pos]) | (static_cast<uint16_t>(data[pos + 1]) << 8);
			interpretation += std::format(" | U16={:<5}", u16Val);
		}

		// U32 (se 4 bytes disponiveis)
		if (pos + 4 <= dataLen) {
			uint32_t u32Val = static_cast<uint32_t>(data[pos]) | (static_cast<uint32_t>(data[pos + 1]) << 8) |
			                  (static_cast<uint32_t>(data[pos + 2]) << 16) | (static_cast<uint32_t>(data[pos + 3]) << 24);
			interpretation += std::format(" | U32={:<10}", u32Val);
		}

		// U64 (se 8 bytes disponiveis)
		if (pos + 8 <= dataLen) {
			uint64_t u64Val = 0;
			for (int i = 0; i < 8; ++i) {
				u64Val |= static_cast<uint64_t>(data[pos + i]) << (i * 8);
			}
			interpretation += std::format(" | U64={}", u64Val);
		}

		// Deteccao de timestamp (requer 4 bytes)
		if (pos + 4 <= dataLen) {
			TimestampInfo ts = decodeTimestamp(data, dataLen, pos);
			if (ts.isValid) {
				interpretation += std::format(" | TIMESTAMP={}", ts.formatted);
			}
		}

		// Deteccao de double (5 bytes: 1 precisao + 4 valor escalado)
		if (pos + 5 <= dataLen) {
			DoubleInfo d = decodeDouble(data, dataLen, pos);
			if (d.isValid) {
				interpretation += std::format(" | DOUBLE={:.4f}", d.value);
			}
		}

		// Deteccao de string: verificar tanto na posicao atual quanto 2 bytes antes
		bool foundString = false;
		size_t strStart = 0;
		size_t strLen = 0;

		// Verificar se a posicao atual e o inicio de uma string (prefixo de tamanho U16)
		if (pos + 2 <= dataLen && isLikelyString(data, dataLen, pos)) {
			strStart = pos;
			strLen = static_cast<uint16_t>(data[pos]) | (static_cast<uint16_t>(data[pos + 1]) << 8);
			foundString = true;
		}
		// Se o byte atual e imprimivel, verificar se esta dentro de uma string (olhar 2 bytes atras)
		else if (isAsciiPrintable(u8Val) && isInsideString(data, dataLen, pos, strStart, strLen)) {
			foundString = true;
		}

		if (foundString) {
			size_t extractedLen;
			std::string strContent = extractString(data, dataLen, strStart, extractedLen);
			interpretation += std::format(" | STR[{}]=\"{}\"", extractedLen, strContent);
		}

		// Imprimir bytes hexadecimais nesta posicao
		std::string hexBytes;
		for (size_t j = pos; j < std::min(pos + 8, dataLen); ++j) {
			char buf[4];
			std::snprintf(buf, sizeof(buf), "%02X ", data[j]);
			hexBytes += buf;
		}

		logBoth(std::format("| [{:04}] {} | {}", pos, hexBytes, interpretation));
	}

	logBoth("+==============================================================================");
	logBoth("");  // Separador de linha vazia
}

}  // namespace ttrace::utils::common
