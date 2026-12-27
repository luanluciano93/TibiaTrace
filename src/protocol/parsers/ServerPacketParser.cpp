#include "protocol/parsers/ServerPacketParser.hpp"

#include "crypto/Xtea.hpp"
#include "protocol/codec/SessionState.hpp"
#include "protocol/enums/ServerOpcodeConfig.hpp"
#include "protocol/enums/ServerOpcodes.hpp"
#include "protocol/parsers/NetworkMessage.hpp"
#include "protocol/parsers/ServerPackets.hpp"
#include "recorder/Recorder.hpp"
#include "utils/Common.hpp"

using ttrace::protocol::enums::isServerOpcodeLoggingEnabled;
using ttrace::protocol::enums::shouldAddServerSpacer;
using ttrace::protocol::parsers::NetworkMessage;

namespace {

bool extractCleanMessageFromServer(std::vector<uint8_t>& bufferMessage,
                                   ttrace::protocol::codec::SessionState& session) {
	size_t bufferMessageSize = bufferMessage.size();

	// Minimo necessario: 2 (blockSize) + 4 (sequenceNumber/flag) + 8 (pelo menos 1 bloco)
	if (bufferMessageSize < 14) {
		spdlog::error("[{}] Buffer size < 14", __FUNCTION__);
		return false;
	}

	size_t offset = 0;

	// u16: quantidade de blocos de 8 bytes
	uint16_t blockSize = ttrace::utils::common::readU16LittleEndian(&bufferMessage[offset]);
	offset += 2;

	if (blockSize == 0) {
		spdlog::error("[{}] Invalid blockSize: 0", __FUNCTION__);
		return false;
	}

	// Calcula tamanho total do pacote
	const size_t encryptedDataSize = static_cast<size_t>(blockSize) * 8;
	const size_t totalPacketSize = 2 + 4 + encryptedDataSize;

	if (bufferMessageSize < totalPacketSize) {
		ttrace::utils::common::hexdumpPacketOne("error", "[extractCleanMessageFromServer]", bufferMessage.data(),
		                                        bufferMessage.size(), false, false);
		spdlog::error("[{}] Need {} bytes, have {} bytes", __FUNCTION__, totalPacketSize, bufferMessageSize);
		return false;
	}

	// u32: sequence number + flag de compressao no bit 31
	uint32_t seqAndFlags = ttrace::utils::common::readU32LittleEndian(&bufferMessage[offset]);
	offset += 4;
	bool compressed = (seqAndFlags & 0x80000000u) != 0;
	uint32_t sequenceNumber = (seqAndFlags & 0x7FFFFFFFu);

	// Rastreia o sequence number do servidor para injecao de pacotes
	session.lastServerToClientSequence = sequenceNumber;

	// Copia dados criptografados para um buffer temporario
	std::vector<uint8_t> encryptedData(encryptedDataSize);
	std::memcpy(encryptedData.data(), &bufferMessage[offset], encryptedDataSize);

	// Log antes da descriptografia XTEA
	spdlog::debug("[{}] Before decrypt: seq = {} compressed = {} encSize = {}", __FUNCTION__, sequenceNumber, compressed,
	              encryptedDataSize);

	spdlog::debug("[{}] Encrypted data ({} bytes):", __FUNCTION__, encryptedData.size());

	// Descriptografa com XTEA
	ttrace::crypto::xteaDecrypt(encryptedData.data(), encryptedData.size(), session.xtea);

	spdlog::debug("[{}] Decrypted data ({} bytes):", __FUNCTION__, encryptedData.size());

	// Agora processa os dados descriptografados
	// Estrutura apos descriptografia (formato Tibia 14.05+):
	// - 1 byte: paddingAmount (quantidade de bytes de padding no FINAL)
	// - N bytes: payload (incluindo opcode como primeiro byte)
	// - paddingAmount bytes: padding (descartado)

	if (encryptedData.empty()) {
		spdlog::error("[{}] Decrypted data is empty.", __FUNCTION__);
		return false;
	}

	// Primeiro byte: paddingAmount
	const uint8_t paddingAmount = encryptedData[0];

	spdlog::debug("[{}] Padding amount: {} (encrypted data size: {})", __FUNCTION__, paddingAmount, encryptedData.size());

	// payload: sem o byte 0 e sem o padding do final
	if (static_cast<size_t>(paddingAmount) + 1 > encryptedData.size()) {
		spdlog::error("[{}] Invalid padding amount: {} (decrypted size: {})", __FUNCTION__, paddingAmount,
		              encryptedData.size());
		return false;
	}

	// Calcula o tamanho do payload (sem o byte de padding e sem o padding no final)
	// Exemplo: Se encryptedData = 8 bytes, paddingAmount = 4
	//   payloadSize = 8 - 1 (paddingAmount byte) - 4 (padding no final) = 3 bytes
	// Estrutura: [paddingAmount][payload...][padding...]
	const size_t payloadSize = encryptedData.size() - 1 - static_cast<size_t>(paddingAmount);
	spdlog::debug("[{}] Calculated payload size: {} (encryptedSize={}, paddingAmount={})", __FUNCTION__, payloadSize,
	              encryptedData.size(), paddingAmount);

	if (payloadSize < 1) {
		spdlog::error("[{}] Payload size too small: {} (this means paddingAmount is too large)", __FUNCTION__, payloadSize);
		return false;
	}

	const uint8_t* plainStart = encryptedData.data() +
	                            1;  // aponta para o inicio do payload (ainda possivelmente comprimido)

	std::vector<uint8_t> cleanBufferMessage;

	// Usar stream persistente de compressao
	if (compressed) {
		spdlog::debug("[{}] Message is COMPRESSED, attempting decompression of {} bytes", __FUNCTION__, payloadSize);

		auto& comp = session.compressionServerToClient;
		auto& detectedMode = session.compressionModeServerToClient;

		bool decompressOk = false;
		if (detectedMode == ttrace::crypto::CompressionMode::Unknown) {
			// Auto-deteccao no primeiro pacote comprimido da sessao:
			// tenta PerPacket (Crystal Server/OTServ) primeiro, depois Stream (CipSoft 15.x).
			// Em caso de falha, decompress() ja faz inflateReset, entao a segunda
			// tentativa parte de um stream limpo.
			decompressOk = comp.decompress(plainStart, payloadSize, cleanBufferMessage,
			                               ttrace::crypto::CompressionMode::PerPacket);
			if (decompressOk) {
				detectedMode = ttrace::crypto::CompressionMode::PerPacket;
				spdlog::info("[{}] Compression mode auto-detected: PerPacket (Crystal Server/OTServ)", __FUNCTION__);
			} else {
				decompressOk = comp.decompress(plainStart, payloadSize, cleanBufferMessage,
				                               ttrace::crypto::CompressionMode::Stream);
				if (decompressOk) {
					detectedMode = ttrace::crypto::CompressionMode::Stream;
					spdlog::info("[{}] Compression mode auto-detected: Stream (CipSoft 15.x)", __FUNCTION__);
				}
			}
		} else {
			decompressOk = comp.decompress(plainStart, payloadSize, cleanBufferMessage, detectedMode);
		}

		if (!decompressOk) {
			// Descompressao falhou - SKIP a mensagem inteira ao inves de tentar parsear bytes
			// comprimidos como protocolo. Isso evita ruido de opcodes/parse errors falsos no log.
			spdlog::error("[{}] Decompression FAILED for {} bytes (seq {}). Skipping message to avoid garbage parse.",
			              __FUNCTION__, payloadSize, sequenceNumber);
			ttrace::utils::common::hexdumpPacketOne("debug", "[ServerPacketParser][Failed compressed payload]", plainStart,
			                                        payloadSize, false, false);
			return false;
		}
		spdlog::debug("[{}] Decompression SUCCESS: {} bytes -> {} bytes", __FUNCTION__, payloadSize,
		              cleanBufferMessage.size());
	} else {
		spdlog::debug("[{}] Message is NOT compressed, using {} bytes as-is", __FUNCTION__, payloadSize);
		cleanBufferMessage.assign(plainStart, plainStart + payloadSize);
	}

	spdlog::debug("[{}] cleanBufferMessage size after decompress/assign: {}", __FUNCTION__, cleanBufferMessage.size());

	// IMPORTANTE: O payload apos descomprimir pode conter MuLTIPLAS mensagens concatenadas
	// Cada mensagem interna tem a estrutura: [opcode 1 byte][dados...]
	//
	// No Crystal Server, o servidor usa OutputMessage::append() para concatenar multiplas
	// NetworkMessage objects. O append() pula os primeiros 7 bytes (INITIAL_BUFFER_POSITION)
	// de cada mensagem, copiando apenas o payload.
	//
	// Portanto, apos descriptografar + descomprimir, temos os payloads concatenados.
	// Precisamos processar cada mensagem individualmente.

	if (cleanBufferMessage.empty()) {
		spdlog::warn("[{}] Empty payload after decrypt/inflate", __FUNCTION__);
		return false;
	}

	bufferMessage = cleanBufferMessage;

	// NOTA: NAO gravamos a mensagem completa aqui!
	// A mensagem sera gravada PACOTE POR PACOTE no loop de parseServerEncryptionXteaPackets()
	// Isso garante que cada pacote seja gravado individualmente no .oxr

	// Log do payload completo apos descriptografia e descompressao
	spdlog::debug("[{}] Complete decrypted/decompressed payload: {} bytes", __FUNCTION__, cleanBufferMessage.size());

	ttrace::utils::common::hexdumpPacketOne(
	    "debug",  // Alterado de "info" para "debug" para corresponder ao nivel do spdlog
	    "[ServerPacketParser][Complete Payload]", bufferMessage.data(), bufferMessage.size(), false, false);

	return true;
}

bool parseServerPacket(uint16_t protocolVersion, const std::vector<uint8_t>& bufferMessage, size_t& bytesConsumed,
                       size_t currentPacketOffset = 0) {
	size_t bufferMessageSize = bufferMessage.size() - currentPacketOffset;

	// Interpreta o pacote e gera o log
	try {
		// Cria um span a partir do currentPacketOffset
		std::span<const uint8_t> packetSpan(bufferMessage.data() + currentPacketOffset,
		                                    bufferMessage.size() - currentPacketOffset);

		// Cria um span para a mensagem completa
		std::span<const uint8_t> fullMessageSpan(bufferMessage.data(), bufferMessage.size());

		uint32_t bytesConsumedByPacket = readServerPacket(protocolVersion, packetSpan, currentPacketOffset,
		                                                  fullMessageSpan);

		if (bytesConsumedByPacket == 0) {
			// Nao foi possivel determinar o tamanho da mensagem
			spdlog::debug("Cannot determine message size for opcode {:#04x}", bufferMessage[0]);
			spdlog::debug("Remaining {} bytes of unknown data", bufferMessageSize);
			return false;
		}

		// Verifica se temos bytes suficientes
		if (bytesConsumedByPacket > bufferMessageSize) {
			spdlog::error("Message size {} exceeds available data (have {} bytes)", bytesConsumedByPacket, bufferMessageSize);
			return false;
		}

		bytesConsumed = bytesConsumedByPacket;
		return true;

	} catch (const std::runtime_error& e) {
		// Captura erro de leitura alem do buffer (mensagem incompleta)
		spdlog::error("[{}] Incomplete packet at offset {} ({}): {} bytes remaining (message total: {} bytes)",
		              __FUNCTION__, currentPacketOffset, e.what(), bufferMessageSize,
		              currentPacketOffset + bufferMessageSize);

		// PULAR: Consome todos os bytes restantes para evitar loop infinito em pacotes malformados
		bytesConsumed = bufferMessageSize;
		return false;
	} catch (const std::exception& e) {
		spdlog::warn("[{}] Exception parsing packet: {}", __FUNCTION__, e.what());

		// PULAR: Consome todos os bytes restantes para evitar loop infinito em pacotes malformados
		bytesConsumed = bufferMessageSize;
		return false;
	}
}

size_t parseServerEncryptionXteaPackets(std::vector<uint8_t>& bufferMessage,
                                        ttrace::protocol::codec::SessionState& session,
                                        ttrace::recorder::SessionRecorder* recorder) {
	spdlog::debug("[{}] Processing message with {} bytes (encrypted)", __FUNCTION__, bufferMessage.size());

	if (!extractCleanMessageFromServer(bufferMessage, session)) {
		spdlog::warn("[{}] Failed to extract clean message.", __FUNCTION__);
		return 0;
	}

	size_t totalOffset = 0;
	size_t packetIndex = 0;
	size_t lastSuccessOffset = 0;
	uint8_t lastSuccessOpcode = 0;

	// Limpa o historico de pacotes parseados desta thread. Sera repopulado
	// pacote-a-pacote abaixo, e e usado pelo logException/analyzePacketBytes
	// para mostrar todos os pacotes lidos com sucesso ate o ponto da falha.
	ttrace::utils::common::resetParsedPackets();

	// Incrementa o ID da mensagem para que todos os pacotes desta mensagem compartilhem o mesmo ID
	ttrace::web::nextMessage();

	spdlog::debug("[{}] Processing message with {} bytes (clean)", __FUNCTION__, bufferMessage.size());

	// Log do payload completo apos descriptografia e descompressao
	if (isServerOpcodeLoggingEnabled(bufferMessage[0])) {
		ttrace::utils::common::hexdumpPacketOne(
		    "debug",  // Alterado de "info" para "debug" para corresponder ao nivel do spdlog
		    "[SERVER][Mensagem Limpa de Entrada Total]", bufferMessage.data(), bufferMessage.size(), true, true);
	}

	while (totalOffset < bufferMessage.size()) {
		spdlog::debug("[{}] --- Packet #{} at offset {} (opcode: 0x{:02X}) ---", __FUNCTION__, packetIndex + 1, totalOffset,
		              bufferMessage[totalOffset]);

		size_t bytesConsumed = 0;

		uint8_t opcode = bufferMessage[totalOffset];
		bool shouldAddSpacer = shouldAddServerSpacer(opcode);

		// Spacer ANTES do log
		if (shouldAddSpacer) {
			ttrace::utils::common::spacer();
		}

		bool parseSuccess = false;
		try {
			parseSuccess = parseServerPacket(session.protocolVersion, bufferMessage, bytesConsumed, totalOffset);
		} catch (...) {
			// Excecao ja foi logada por parseServerPacket/logException
			// Garante que o espacador DEPOIS ainda execute mesmo com excecao
			parseSuccess = false;
		}

		if (!parseSuccess) {
			if (totalOffset < bufferMessage.size()) {
				spdlog::warn("[{}] Failed to parse packet #{} at offset {} (opcode: 0x{:02X}). "
				             "Last successful packet: #{} at offset {} (opcode: 0x{:02X}). "
				             "Skipping {} bytes, message total: {} bytes",
				             __FUNCTION__, packetIndex + 1, totalOffset, opcode, packetIndex, lastSuccessOffset,
				             lastSuccessOpcode, bytesConsumed, bufferMessage.size());
			}

			// IMPORTANTE: Executa espacador DEPOIS mesmo com erro para manter simetria
			if (shouldAddSpacer) {
				ttrace::utils::common::spacer();
			}

			// Pula os bytes consumidos (mesmo com erro) para evitar loop infinito
			if (bytesConsumed > 0) {
				totalOffset += bytesConsumed;
				packetIndex++;
				continue;  // Tenta o proximo pacote ao inves de parar
			}
			break;  // So para se nao conseguiu consumir nenhum byte
		}

		// Grava CADA PACOTE individualmente no .oxr
		if (recorder && bytesConsumed > 0) {
			spdlog::debug("[ServerParser] Gravando pacote #{}: {} bytes, opcode: {:#04x}", packetIndex + 1, bytesConsumed,
			              static_cast<int>(opcode));
			recorder->writeFrame(ttrace::recorder::SessionRecorder::Dir::ServerToClient, bufferMessage.data() + totalOffset,
			                     bytesConsumed);
		}

		// Registra este pacote no historico (para diagnostico em caso de falha posterior).
		// Inclui os bytes brutos consumidos para que, em caso de drift, seja possivel
		// decodificar manualmente cada pacote anterior e descobrir qual nao consumiu
		// o numero correto de bytes.
		ttrace::utils::common::recordParsedPacket(
		    {packetIndex + 1, totalOffset, bytesConsumed, opcode,
				 std::string(magic_enum::enum_name(static_cast<ttrace::protocol::enums::ServerOpcode>(opcode))),
				 std::vector<uint8_t>(bufferMessage.data() + totalOffset, bufferMessage.data() + totalOffset + bytesConsumed)});

		lastSuccessOffset = totalOffset;
		lastSuccessOpcode = opcode;
		packetIndex++;
		totalOffset += bytesConsumed;

		// Espacador DEPOIS do log (para pacotes com sucesso)
		if (shouldAddSpacer) {
			ttrace::utils::common::spacer();
		}
	}

	spdlog::debug("[SERVER] Processed {} packet(s) from message.", packetIndex);

	return packetIndex;
}

}  // namespace

namespace ttrace::protocol::parsers {

size_t ServerPacketParser::parseServerMessage(ttrace::protocol::codec::SessionState& session,
                                              std::span<const uint8_t> chunkMessageBuffer,
                                              ttrace::recorder::SessionRecorder* recorder) {
	static size_t messageCount = 0;
	messageCount++;

	spdlog::debug("[ServerParser] Mensagem #{} - Tamanho: {} bytes, FirstMsg: {}, XteaEnabled: {}", messageCount,
	              chunkMessageBuffer.size(), session.firstMessageServerToClient, session.encryptionXteaEnabled);

	if (chunkMessageBuffer.empty()) {
		spdlog::warn("[{}] Empty message received.", __FUNCTION__);
		return 0;
	}

	// Primeira mensagem do servidor para o cliente.
	if (session.firstMessageServerToClient) {
		// Verifica se temos pelo menos o header (2 + 4 = 6 bytes)
		if (chunkMessageBuffer.size() < 6) {
			spdlog::error("[{}] Waiting for more data (need at least 6 bytes for header, have {})", __FUNCTION__,
			              chunkMessageBuffer.size());
			return 0;
		}

		size_t position = 0;

		// Le o header da mensagem
		const uint16_t blocksSize = ttrace::utils::common::readU16LittleEndian(&chunkMessageBuffer[position]);
		position += 2;

		// Pula sequence e flags
		position += 4;

		// Calcula tamanho do bloco de dados (cada bloco tem 8 bytes)
		const size_t packetSize = static_cast<size_t>(blocksSize) * 8ull;

		if (packetSize == 0) {
			spdlog::error("[{}] Invalid packetSize: 0", __FUNCTION__);
			return 0;
		}

		// Verifica se temos o pacote completo
		const size_t totalPacketSize = position + packetSize;
		if (totalPacketSize > chunkMessageBuffer.size()) {
			spdlog::debug("[{}] Waiting for more data (need {} bytes, have {})", __FUNCTION__, totalPacketSize,
			              chunkMessageBuffer.size());
			return 0;
		}

		// Primeiro byte do bloco de dados E o tamanho do padding (bytes lixos)
		const uint8_t paddingSize = chunkMessageBuffer[position];

		// Valida o padding (maximo 7 bytes)
		if (paddingSize > 7 || packetSize < static_cast<size_t>(1 + paddingSize)) {
			spdlog::error("[{}] Invalid padding: paddingSize={}, packetSize={}", __FUNCTION__, paddingSize, packetSize);
			return 0;
		}

		const uint8_t bytePadding = 1;

		// Calcula tamanho do payload (sem o byte de padding e sem o padding em si)
		const size_t payloadSize = packetSize - bytePadding - paddingSize;
		const uint8_t* payloadStart = &chunkMessageBuffer[position + bytePadding];

		std::vector<uint8_t> newDataChunk(payloadSize);

		// Copia o payload extraido
		newDataChunk.assign(payloadStart, payloadStart + payloadSize);

		// IMPORTANTE: A primeira mensagem tambem pode conter MULTIPLOS pacotes concatenados
		// Precisamos separar e gravar cada pacote individualmente, assim como fazemos nas mensagens XTEA

		// Incrementa o ID da mensagem para que todos os pacotes desta primeira mensagem compartilhem o mesmo ID
		ttrace::web::nextMessage();

		// Processa e grava cada pacote da primeira mensagem
		size_t totalOffset = 0;
		size_t packetIndex = 0;

		while (totalOffset < newDataChunk.size()) {
			std::vector<uint8_t> remainingBuffer(newDataChunk.begin() + totalOffset, newDataChunk.end());

			spdlog::debug("[{}] --- First message packet #{} at offset {} ---", __FUNCTION__, packetIndex + 1, totalOffset);

			size_t bytesConsumed = 0;

			// Spacer ANTES do log da primeira mensagem
			ttrace::utils::common::spacer();

			// Analisa o pacote para determinar seu tamanho
			bool firstMsgParseSuccess = false;
			try {
				firstMsgParseSuccess = parseServerPacket(session.protocolVersion, remainingBuffer, bytesConsumed);
			} catch (const std::exception& e) {
				spdlog::error("[{}] Exception parsing first message packet #{} at offset {}: {}", __FUNCTION__, packetIndex + 1,
				              totalOffset, e.what());
				firstMsgParseSuccess = false;
			} catch (...) {
				spdlog::error("[{}] Unknown exception parsing first message packet #{} at offset {}", __FUNCTION__,
				              packetIndex + 1, totalOffset);
				firstMsgParseSuccess = false;
			}

			if (!firstMsgParseSuccess) {
				if (remainingBuffer.size() > 0) {
					spdlog::debug("[{}] Failed to parse first message packet at offset {}, {} bytes remaining", __FUNCTION__,
					              totalOffset, remainingBuffer.size());
				}
				break;
			}

			// Grava CADA PACOTE individualmente no .oxr
			if (recorder && bytesConsumed > 0) {
				spdlog::debug("[ServerParser] Gravando PRIMEIRA mensagem pacote #{}: {} bytes, opcode: {:#04x}",
				              packetIndex + 1, bytesConsumed,
				              (remainingBuffer.size() > 0) ? static_cast<int>(remainingBuffer[0]) : 0);
				recorder->writeFrame(ttrace::recorder::SessionRecorder::Dir::ServerToClient, remainingBuffer.data(),
				                     bytesConsumed);
			} else if (!recorder) {
				spdlog::warn("[ServerParser] ⚠️ Recorder é NULO na primeira mensagem! Frame NÃO será gravado ({} bytes)",
				             bytesConsumed);
			}

			packetIndex++;
			totalOffset += bytesConsumed;

			// Spacer DEPOIS do log da primeira mensagem
			ttrace::utils::common::spacer();
		}

		spdlog::debug("[{}] First message: processed {} packet(s)", __FUNCTION__, packetIndex);

		session.firstMessageServerToClient = false;

		spdlog::debug("[{}] First message processed successfully, consumed {} bytes", __FUNCTION__, totalPacketSize);
		return totalPacketSize;
	}

	// Mensagens subsequentes (com XTEA)
	if (!session.encryptionXteaEnabled) {
		spdlog::error("[ServerParser] ❌ XTEA NAO HABILITADO! Mensagens subsequentes nao serao gravadas!");
		spdlog::error("[ServerParser] Isso significa que a primeira mensagem do CLIENTE ainda nao foi processada!");
		return 0;
	}

	// Verifica se temos pelo menos o header (2 + 4 = 6 bytes)
	if (chunkMessageBuffer.size() < 6) {
		spdlog::error("[{}] Waiting for more data (need at least 6 bytes for header, have {})", __FUNCTION__,
		              chunkMessageBuffer.size());
		return 0;
	}

	// Le o blockSize para determinar o tamanho total do pacote
	const uint16_t blockSize = ttrace::utils::common::readU16LittleEndian(&chunkMessageBuffer[0]);

	if (blockSize == 0) {
		spdlog::error("[{}] Invalid blockSize: 0", __FUNCTION__);
		return 0;
	}

	const size_t encryptedDataSize = static_cast<size_t>(blockSize) * 8;
	const size_t totalPacketSize = 2 + 4 + encryptedDataSize;

	// Verifica se temos o pacote completo
	if (totalPacketSize > chunkMessageBuffer.size()) {
		spdlog::debug("[{}] Waiting for more data (need {} bytes, have {})", __FUNCTION__, totalPacketSize,
		              chunkMessageBuffer.size());
		return 0;
	}

	// Converte o chunk para vector para processamento
	std::vector<uint8_t> messageBuffer(chunkMessageBuffer.begin(), chunkMessageBuffer.begin() + totalPacketSize);

	// Processa multiplos pacotes da mensagem
	size_t numPacketsInMessage = parseServerEncryptionXteaPackets(messageBuffer, session, recorder);
	if (numPacketsInMessage > 0) {
		spdlog::debug("[{}] Successfully processed {} packet(s), consumed {} bytes", __FUNCTION__, numPacketsInMessage,
		              totalPacketSize);
		return totalPacketSize;
	} else {
		spdlog::debug("[{}] No packets could be parsed from message", __FUNCTION__);
		return 0;
	}
}

void ServerPacketParser::parseDecryptedServerPacket(uint16_t protocolVersion, std::span<const uint8_t> packetData) {
	if (packetData.empty())
		return;
	ttrace::web::nextMessage();
	readServerPacket(protocolVersion, packetData);
}

}  // namespace ttrace::protocol::parsers
