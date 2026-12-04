#include "web/WatchPlayer.hpp"

#include <cstring>
#include <spdlog/spdlog.h>

#include "protocol/parsers/ClientPacketParser.hpp"
#include "protocol/parsers/ServerPacketParser.hpp"

namespace ttrace::web {

WatchPlayer::~WatchPlayer() {
	stop();
}

// ============================================================================
// Leitura do .oxr (logica adaptada de Extractor.cpp)
// ============================================================================

uint16_t WatchPlayer::clientVersionToProtocol(const std::string& clientVersion) {
	if (clientVersion.empty())
		return 1511;

	size_t dotPos = clientVersion.find('.');
	if (dotPos == std::string::npos)
		return 1511;

	try {
		int major = std::stoi(clientVersion.substr(0, dotPos));
		int minor = std::stoi(clientVersion.substr(dotPos + 1));
		return static_cast<uint16_t>(major * 100 + minor);
	} catch (...) {
		return 1511;
	}
}

bool WatchPlayer::readHeader(std::ifstream& file) {
	char magic[4];
	file.read(magic, 4);
	if (!file || std::string(magic, 4) != "OXR1") {
		return false;
	}

	uint16_t layoutVersion = 0;
	file.read(reinterpret_cast<char*>(&layoutVersion), sizeof(layoutVersion));

	if (layoutVersion == 1) {
		// Formato antigo: flags + XTEA
		uint8_t flags = 0;
		file.read(reinterpret_cast<char*>(&flags), sizeof(flags));

		uint16_t reserved = 0;
		file.read(reinterpret_cast<char*>(&reserved), sizeof(reserved));

		uint16_t gameProxyPort = 0;
		file.read(reinterpret_cast<char*>(&gameProxyPort), sizeof(gameProxyPort));

		uint16_t versionLen = 0;
		file.read(reinterpret_cast<char*>(&versionLen), sizeof(versionLen));
		if (versionLen > 0 && versionLen < 1024) {
			std::vector<char> buf(versionLen);
			file.read(buf.data(), versionLen);
			m_clientVersion = std::string(buf.begin(), buf.end());
		}

		uint16_t urlLen = 0;
		file.read(reinterpret_cast<char*>(&urlLen), sizeof(urlLen));
		if (urlLen > 0 && urlLen < 2048) {
			std::vector<char> buf(urlLen);
			file.read(buf.data(), urlLen);
		}

		// Pular chaves XTEA (16 bytes)
		file.seekg(16, std::ios::cur);

	} else if (layoutVersion == 2) {
		uint16_t reserved = 0;
		file.read(reinterpret_cast<char*>(&reserved), sizeof(reserved));

		uint16_t gameProxyPort = 0;
		file.read(reinterpret_cast<char*>(&gameProxyPort), sizeof(gameProxyPort));

		uint16_t versionLen = 0;
		file.read(reinterpret_cast<char*>(&versionLen), sizeof(versionLen));
		if (versionLen > 0 && versionLen < 1024) {
			std::vector<char> buf(versionLen);
			file.read(buf.data(), versionLen);
			m_clientVersion = std::string(buf.begin(), buf.end());
		}

		uint16_t urlLen = 0;
		file.read(reinterpret_cast<char*>(&urlLen), sizeof(urlLen));
		if (urlLen > 0 && urlLen < 2048) {
			std::vector<char> buf(urlLen);
			file.read(buf.data(), urlLen);
		}

	} else {
		spdlog::error("[WatchPlayer] Unknown layout version: {}", layoutVersion);
		return false;
	}

	if (!file)
		return false;

	m_protocolVersion = clientVersionToProtocol(m_clientVersion);
	return true;
}

bool WatchPlayer::readFrame(std::ifstream& file, Frame& frame) {
	file.read(reinterpret_cast<char*>(&frame.direction), sizeof(frame.direction));
	if (!file || file.eof())
		return false;

	file.read(reinterpret_cast<char*>(&frame.timestampMs), sizeof(frame.timestampMs));
	if (!file)
		return false;

	uint32_t payloadSize = 0;
	file.read(reinterpret_cast<char*>(&payloadSize), sizeof(payloadSize));
	if (!file)
		return false;

	if (payloadSize == 0 || payloadSize > 65536)
		return false;

	frame.payload.resize(payloadSize);
	file.read(reinterpret_cast<char*>(frame.payload.data()), payloadSize);
	if (!file)
		return false;

	return true;
}

// ============================================================================
// Controle de reproducao
// ============================================================================

std::string WatchPlayer::load(const std::string& oxrPath) {
	stop();
	unload();

	std::ifstream file(oxrPath, std::ios::binary);
	if (!file) {
		return "Falha ao abrir arquivo: " + oxrPath;
	}

	if (!readHeader(file)) {
		return "Cabecalho .oxr invalido: " + oxrPath;
	}

	Frame frame;
	while (readFrame(file, frame)) {
		m_frames.push_back(std::move(frame));
		frame = Frame{};
	}

	if (m_frames.empty()) {
		return "Nenhum frame encontrado no arquivo: " + oxrPath;
	}

	m_totalDurationMs = m_frames.back().timestampMs;
	m_loaded = true;
	m_currentFrame = 0;

	spdlog::info("[WatchPlayer] Carregado: {} frames, duracao {}ms, versao {}, protocolo {}", m_frames.size(),
	             m_totalDurationMs, m_clientVersion, m_protocolVersion);

	notifyStatus();
	return "";
}

void WatchPlayer::unload() {
	m_frames.clear();
	m_frames.shrink_to_fit();
	m_clientVersion.clear();
	m_protocolVersion = 0;
	m_totalDurationMs = 0;
	m_loaded = false;
	m_currentFrame = 0;
	m_speed = 1.0;
}

void WatchPlayer::play() {
	if (!m_loaded)
		return;

	if (m_paused) {
		// Retomar de pause
		m_paused = false;
		m_pauseCv.notify_one();
		notifyStatus();
		return;
	}

	if (m_playing.exchange(true))
		return;  // Atomicamente checa e seta para evitar race condition

	// Se ja terminou, voltar ao inicio
	if (m_currentFrame >= m_frames.size()) {
		m_currentFrame = 0;
	}

	m_stopRequested = false;
	m_paused = false;

	// Esperar thread anterior terminar se houver
	if (m_playbackThread.joinable()) {
		m_playbackThread.join();
	}

	m_playbackThread = std::thread(&WatchPlayer::playbackLoop, this);
}

void WatchPlayer::pause() {
	if (!m_playing || m_paused)
		return;
	m_paused = true;
	notifyStatus();
}

void WatchPlayer::stop() {
	if (!m_playing && !m_paused)
		return;

	m_stopRequested = true;
	m_paused = false;
	m_pauseCv.notify_one();

	if (m_playbackThread.joinable()) {
		m_playbackThread.join();
	}

	m_playing = false;
	m_stopRequested = false;
	m_currentFrame = 0;
	notifyStatus();
}

void WatchPlayer::setSpeed(double speed) {
	if (speed < 0.25)
		speed = 0.25;
	if (speed > 16.0)
		speed = 16.0;
	m_speed = speed;
	notifyStatus();
}

void WatchPlayer::seek(size_t frameIndex) {
	if (!m_loaded)
		return;
	if (frameIndex >= m_frames.size()) {
		frameIndex = m_frames.size() > 0 ? m_frames.size() - 1 : 0;
	}
	m_currentFrame = frameIndex;
	notifyStatus();
}

WatchPlayer::Status WatchPlayer::getStatus() const {
	Status s;
	s.loaded = m_loaded;
	s.playing = m_playing;
	s.paused = m_paused;
	s.speed = m_speed;
	s.currentFrame = m_currentFrame;
	s.totalFrames = m_frames.size();
	s.totalDurationMs = m_totalDurationMs;
	s.clientVersion = m_clientVersion;
	s.protocolVersion = m_protocolVersion;

	size_t cf = m_currentFrame;
	if (cf < m_frames.size()) {
		s.currentTimestampMs = m_frames[cf].timestampMs;
	} else if (!m_frames.empty()) {
		s.currentTimestampMs = m_frames.back().timestampMs;
	}

	return s;
}

void WatchPlayer::setStatusCallback(StatusCallback cb) {
	std::lock_guard lock(m_statusCallbackMutex);
	m_statusCallback = std::move(cb);
}

void WatchPlayer::notifyStatus() {
	std::lock_guard lock(m_statusCallbackMutex);
	if (m_statusCallback) {
		m_statusCallback(getStatus());
	}
}

// ============================================================================
// Loop de reproducao
// ============================================================================

void WatchPlayer::playbackLoop() {
	spdlog::info("[WatchPlayer] Playback iniciado no frame {}", m_currentFrame.load());
	notifyStatus();

	size_t lastStatusFrame = 0;

	while (m_currentFrame < m_frames.size() && !m_stopRequested) {
		// Verificar pause
		if (m_paused) {
			std::unique_lock lock(m_pauseMutex);
			m_pauseCv.wait(lock, [this] { return !m_paused || m_stopRequested; });
			if (m_stopRequested)
				break;
			continue;
		}

		size_t frameIdx = m_currentFrame;
		const auto& frame = m_frames[frameIdx];

		// Calcular delay baseado no timestamp
		if (frameIdx > 0) {
			uint64_t delta = frame.timestampMs - m_frames[frameIdx - 1].timestampMs;
			double speed = m_speed;
			uint64_t sleepMs = (speed > 0.0) ? static_cast<uint64_t>(static_cast<double>(delta) / speed) : 0;

			// Dormir em intervalos de 50ms para responder a stop/pause rapidamente
			while (sleepMs > 0 && !m_stopRequested && !m_paused) {
				uint64_t chunk = std::min(sleepMs, static_cast<uint64_t>(50));
				std::this_thread::sleep_for(std::chrono::milliseconds(chunk));
				sleepMs -= chunk;
			}

			if (m_stopRequested)
				break;
			if (m_paused)
				continue;
		}

		// Parsear o pacote atraves dos parsers de protocolo
		try {
			std::span<const uint8_t> packetSpan(frame.payload.data(), frame.payload.size());

			if (frame.direction == 1) {
				// Servidor -> Cliente
				ttrace::protocol::parsers::ServerPacketParser::parseDecryptedServerPacket(m_protocolVersion, packetSpan);
			} else {
				// Cliente -> Servidor
				ttrace::protocol::parsers::ClientPacketParser::parseDecryptedClientPacket(m_protocolVersion, packetSpan);
			}
		} catch (const std::exception& e) {
			spdlog::debug("[WatchPlayer] Erro ao parsear frame {}: {}", frameIdx, e.what());
		}

		m_currentFrame = frameIdx + 1;

		// Broadcast status periodicamente (a cada 100 frames)
		if (frameIdx - lastStatusFrame >= 100) {
			notifyStatus();
			lastStatusFrame = frameIdx;
		}
	}

	m_playing = false;
	m_paused = false;

	spdlog::info("[WatchPlayer] Playback finalizado no frame {}/{}", m_currentFrame.load(), m_frames.size());
	notifyStatus();
}

}  // namespace ttrace::web
