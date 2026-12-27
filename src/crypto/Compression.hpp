#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

// Forward declaration para evitar incluir zlib no header
struct z_stream_s;
typedef struct z_stream_s z_stream;

namespace ttrace::crypto {

/**
 * Modo de compressao do canal (auto-detectado por sessao/direcao).
 * - PerPacket: cada pacote e um deflate independente, terminado com Z_FINISH.
 *   Usado por Crystal Server/OTServ.
 * - Stream: deflate continuo entre pacotes. Servidor usa Z_SYNC_FLUSH e
 *   omite o marcador final de 4 bytes (00 00 FF FF), que precisa ser
 *   re-anexado pelo receptor antes do inflate. Usado por CipSoft Real
 *   Tibia (15.x). Stream NAO pode ser resetado entre pacotes — o sliding
 *   window precisa permanecer para resolver back-references.
 * - Unknown: ainda nao decidido. O parser tenta PerPacket primeiro e cai
 *   para Stream se falhar.
 */
enum class CompressionMode { Unknown, PerPacket, Stream };

/**
 * Contexto de compressão/descompressão para uma direção de comunicação
 * (Cliente->Servidor ou Servidor->Cliente)
 */
class CompressionStream {
public:
	CompressionStream();
	~CompressionStream();

	// Não permitir cópia (z_stream não deve ser copiado)
	CompressionStream(const CompressionStream&) = delete;
	CompressionStream& operator=(const CompressionStream&) = delete;

	// Permitir movimentação
	CompressionStream(CompressionStream&&) noexcept;
	CompressionStream& operator=(CompressionStream&&) noexcept;

	/**
	 * Inicializa streams de compressão e descompressão
	 * @return true se sucesso
	 */
	bool initialize();

	/**
	 * Finaliza e libera recursos dos streams
	 */
	void finalize();

	/**
	 * Descomprime dados
	 * @param input Dados comprimidos
	 * @param inputSize Tamanho dos dados comprimidos
	 * @param output Buffer de saída (será redimensionado conforme necessário)
	 * @return true se sucesso
	 */
	bool decompress(const uint8_t* input, size_t inputSize, std::vector<uint8_t>& output, CompressionMode mode);

	/**
	 * Comprime dados
	 * @param input Dados não comprimidos
	 * @param inputSize Tamanho dos dados não comprimidos
	 * @param output Buffer de saída (será redimensionado conforme necessário)
	 * @return true se sucesso
	 */
	bool compress(const uint8_t* input, size_t inputSize, std::vector<uint8_t>& output);

	bool isInitialized() const { return initialized_; }

private:
	z_stream* inflateStream_ = nullptr;  // Stream de descompressão
	z_stream* deflateStream_ = nullptr;  // Stream de compressão
	bool initialized_ = false;
};

}  // namespace ttrace::crypto
