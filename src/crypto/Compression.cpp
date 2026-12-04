#include "crypto/Compression.hpp"

#include <zlib.h>

using namespace ttrace::crypto;

CompressionStream::CompressionStream() = default;

CompressionStream::~CompressionStream() {
	finalize();
}

CompressionStream::CompressionStream(CompressionStream&& other) noexcept
    : inflateStream_(other.inflateStream_), deflateStream_(other.deflateStream_), initialized_(other.initialized_) {
	other.inflateStream_ = nullptr;
	other.deflateStream_ = nullptr;
	other.initialized_ = false;
}

CompressionStream& CompressionStream::operator=(CompressionStream&& other) noexcept {
	if (this != &other) {
		finalize();

		inflateStream_ = other.inflateStream_;
		deflateStream_ = other.deflateStream_;
		initialized_ = other.initialized_;

		other.inflateStream_ = nullptr;
		other.deflateStream_ = nullptr;
		other.initialized_ = false;
	}
	return *this;
}

bool CompressionStream::initialize() {
	finalize();  // Limpa qualquer estado anterior

	inflateStream_ = new z_stream{};
	deflateStream_ = new z_stream{};

	// Inicializa stream de descompressão (inflate) - raw deflate (-15)
	if (inflateInit2(inflateStream_, -15) != Z_OK) {
		spdlog::error("Failed to initialize inflate stream");
		delete inflateStream_;
		delete deflateStream_;
		inflateStream_ = nullptr;
		deflateStream_ = nullptr;
		return false;
	}

	// Inicializa stream de compressão (deflate) - raw deflate (-15)
	if (deflateInit2(deflateStream_, Z_DEFAULT_COMPRESSION, Z_DEFLATED, -15, 8, Z_DEFAULT_STRATEGY) != Z_OK) {
		spdlog::error("Failed to initialize deflate stream");
		inflateEnd(inflateStream_);
		delete inflateStream_;
		delete deflateStream_;
		inflateStream_ = nullptr;
		deflateStream_ = nullptr;
		return false;
	}

	initialized_ = true;
	spdlog::debug("Compression streams initialized");
	return true;
}

void CompressionStream::finalize() {
	if (inflateStream_) {
		inflateEnd(inflateStream_);
		delete inflateStream_;
		inflateStream_ = nullptr;
	}
	if (deflateStream_) {
		deflateEnd(deflateStream_);
		delete deflateStream_;
		deflateStream_ = nullptr;
	}
	initialized_ = false;
}

bool CompressionStream::decompress(const uint8_t* input, size_t inputSize, std::vector<uint8_t>& output,
                                   CompressionMode mode) {
	if (!initialized_ || !inflateStream_) {
		spdlog::error("Compression stream not initialized");
		return false;
	}

	if (mode != CompressionMode::PerPacket && mode != CompressionMode::Stream) {
		spdlog::error("decompress called with mode=Unknown — caller deve resolver o modo antes");
		return false;
	}

	// Para Stream mode, o servidor usa Z_SYNC_FLUSH por pacote e omite o marcador
	// final de 4 bytes (00 00 FF FF). Re-anexamos antes do inflate (igual ao
	// otclient: Protocol::addCompressionFooter).
	std::vector<uint8_t> inputWithFooter;
	const uint8_t* effectiveInput = input;
	size_t effectiveInputSize = inputSize;
	if (mode == CompressionMode::Stream) {
		inputWithFooter.reserve(inputSize + 4);
		inputWithFooter.assign(input, input + inputSize);
		inputWithFooter.push_back(0x00);
		inputWithFooter.push_back(0x00);
		inputWithFooter.push_back(0xFF);
		inputWithFooter.push_back(0xFF);
		effectiveInput = inputWithFooter.data();
		effectiveInputSize = inputWithFooter.size();
	}

	const int flushFlag = (mode == CompressionMode::PerPacket) ? Z_FINISH : Z_SYNC_FLUSH;

	constexpr size_t chunkSize = 65536;
	output.clear();
	output.reserve(inputSize * 2);

	inflateStream_->avail_in = static_cast<uInt>(effectiveInputSize);
	inflateStream_->next_in = const_cast<Bytef*>(effectiveInput);

	std::vector<uint8_t> tempBuffer(chunkSize);

	int ret;
	do {
		inflateStream_->avail_out = chunkSize;
		inflateStream_->next_out = tempBuffer.data();

		ret = inflate(inflateStream_, flushFlag);

		if (ret != Z_OK && ret != Z_STREAM_END && ret != Z_BUF_ERROR) {
			spdlog::error("Decompression failed with error code: {} (mode={})", ret,
			              mode == CompressionMode::PerPacket ? "PerPacket" : "Stream");
			// Em PerPacket sempre podemos resetar — cada pacote e independente.
			// Em Stream, resetar destruiria o sliding window necessario para os
			// proximos pacotes. Resetamos mesmo assim porque a falha aqui significa
			// que a sessao ja perdeu sincronia: ou estamos no fallback de auto-deteccao
			// (caller vai tentar o outro modo a partir de um stream limpo), ou a
			// sessao esta corrompida e melhor reiniciar do que continuar gerando lixo.
			inflateReset(inflateStream_);
			return false;
		}

		size_t produced = chunkSize - inflateStream_->avail_out;
		output.insert(output.end(), tempBuffer.begin(), tempBuffer.begin() + produced);

	} while (ret != Z_STREAM_END && (inflateStream_->avail_in > 0 || inflateStream_->avail_out == 0));

	if (mode == CompressionMode::PerPacket) {
		// PerPacket exige que o pacote seja um deflate completo. Se inflate(Z_FINISH)
		// nao chegou a Z_STREAM_END, o pacote NAO terminou — provavelmente e Stream
		// (terminado por Z_SYNC_FLUSH, sem marcador de fim). Tratar como falha para
		// que o caller possa cair no fallback Stream durante a auto-deteccao.
		// Sem este check, dados Stream geram saida parcial valida e a deteccao
		// trava em PerPacket erradamente.
		const bool reachedStreamEnd = (ret == Z_STREAM_END);
		inflateReset(inflateStream_);
		if (!reachedStreamEnd) {
			return false;
		}
	}
	// Para Stream: NAO resetar — o estado (incluindo sliding window) precisa
	// persistir entre pacotes para que back-references funcionem.

	return true;
}

bool CompressionStream::compress(const uint8_t* input, size_t inputSize, std::vector<uint8_t>& output) {
	if (!initialized_ || !deflateStream_) {
		spdlog::error("Compression stream not initialized");
		return false;
	}

	// Buffer temporário para compressão
	constexpr size_t chunkSize = 65536;
	output.clear();
	output.reserve(inputSize);  // Dados comprimidos geralmente são menores

	deflateStream_->avail_in = static_cast<uInt>(inputSize);
	deflateStream_->next_in = const_cast<Bytef*>(input);

	std::vector<uint8_t> tempBuffer(chunkSize);

	int ret;
	do {
		deflateStream_->avail_out = chunkSize;
		deflateStream_->next_out = tempBuffer.data();

		ret = deflate(deflateStream_, Z_FINISH);

		if (ret != Z_OK && ret != Z_STREAM_END && ret != Z_BUF_ERROR) {
			spdlog::error("Compression failed with error code: {}", ret);
			deflateReset(deflateStream_);
			return false;
		}

		size_t produced = chunkSize - deflateStream_->avail_out;
		output.insert(output.end(), tempBuffer.begin(), tempBuffer.begin() + produced);

	} while (ret != Z_STREAM_END);

	// Reset stream para próxima compressão
	deflateReset(deflateStream_);

	return true;
}
