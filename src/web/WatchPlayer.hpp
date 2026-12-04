#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <fstream>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace ttrace::web {

class WatchPlayer {
public:
	struct Frame {
		uint8_t direction = 0;     // 0 = Client->Server, 1 = Server->Client
		uint64_t timestampMs = 0;  // Relativo ao inicio da gravacao
		std::vector<uint8_t> payload;
	};

	struct Status {
		bool loaded = false;
		bool playing = false;
		bool paused = false;
		double speed = 1.0;
		size_t currentFrame = 0;
		size_t totalFrames = 0;
		uint64_t currentTimestampMs = 0;
		uint64_t totalDurationMs = 0;
		std::string clientVersion;
		uint16_t protocolVersion = 0;
	};

	using StatusCallback = std::function<void(const Status&)>;

	WatchPlayer() = default;
	~WatchPlayer();

	/// Carrega um arquivo .oxr em memoria
	/// Retorna string vazia em caso de sucesso ou mensagem de erro
	std::string load(const std::string& oxrPath);

	/// Descarrega o arquivo e limpa o estado
	void unload();

	/// Inicia ou retoma a reproducao
	void play();

	/// Pausa a reproducao
	void pause();

	/// Para a reproducao e reseta a posicao
	void stop();

	/// Define a velocidade de reproducao (0.25 a 16.0)
	void setSpeed(double speed);

	/// Pula para um frame especifico
	void seek(size_t frameIndex);

	/// Retorna o status atual
	Status getStatus() const;

	/// Define callback de notificacao de mudanca de status
	void setStatusCallback(StatusCallback cb);

private:
	/// Loop principal de reproducao (roda em thread separada)
	void playbackLoop();

	/// Notifica mudanca de status via callback
	void notifyStatus();

	/// Leitura do cabecalho .oxr
	bool readHeader(std::ifstream& file);

	/// Leitura de um frame .oxr
	bool readFrame(std::ifstream& file, Frame& frame);

	/// Converte versao do cliente para versao do protocolo
	static uint16_t clientVersionToProtocol(const std::string& clientVersion);

	// Dados carregados
	std::vector<Frame> m_frames;
	std::string m_clientVersion;
	uint16_t m_protocolVersion = 0;
	uint64_t m_totalDurationMs = 0;

	// Estado de reproducao
	std::atomic<bool> m_loaded{false};
	std::atomic<bool> m_playing{false};
	std::atomic<bool> m_paused{false};
	std::atomic<bool> m_stopRequested{false};
	std::atomic<size_t> m_currentFrame{0};
	std::atomic<double> m_speed{1.0};

	// Controle de thread
	std::thread m_playbackThread;
	std::mutex m_pauseMutex;
	std::condition_variable m_pauseCv;

	// Callback de status
	StatusCallback m_statusCallback;
	std::mutex m_statusCallbackMutex;
};

}  // namespace ttrace::web
