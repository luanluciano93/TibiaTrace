#pragma once

#include <cstdint>
#include <filesystem>
#include <google/protobuf/descriptor.pb.h>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace ttrace::extractor::proto {

// Estrutura para representar um campo inferido
struct InferredField {
	int fieldNumber = 0;
	int wireType = 0;  // 0=varint, 1=64bit, 2=length-delimited, 5=32bit
	std::string inferredType;
	bool isRepeated = false;
	bool isMessage = false;
	std::map<int, InferredField> nestedFields;  // Para mensagens aninhadas
};

// Estrutura para representar uma mensagem inferida
struct InferredMessage {
	std::string name;
	std::map<int, InferredField> fields;
};

/**
 * @brief Extrator de definicoes .proto a partir do executavel do Tibia
 *
 * Esta classe extrai os FileDescriptorProto embutidos no executavel do cliente
 * Tibia e gera arquivos .proto com nomes e tipos corretos.
 */
class ProtoExtractor {
public:
	ProtoExtractor() = default;
	~ProtoExtractor() = default;

	/**
	 * @brief Extrai definicoes .proto do executavel do Tibia
	 * @param executablePath Caminho para o executavel do Tibia (client.exe ou Tibia)
	 * @param outputDir Diretorio de saida para os arquivos .proto gerados
	 * @return true se a extracao foi bem sucedida
	 */
	bool extractFromExecutable(const std::string& executablePath, const std::string& outputDir);

	/**
	 * @brief Infere estrutura .proto a partir de um arquivo .dat serializado
	 * @param datFilePath Caminho para o arquivo .dat (ex: staticdata-*.dat)
	 * @param outputDir Diretorio de saida para o arquivo .proto gerado
	 * @param protoName Nome do arquivo .proto a ser gerado (ex: "staticdata")
	 * @return true se a inferencia foi bem sucedida
	 */
	bool inferProtoFromDatFile(const std::string& datFilePath, const std::string& outputDir,
	                           const std::string& protoName);

private:
	/**
	 * @brief Le o arquivo executavel em memoria
	 */
	std::vector<uint8_t> readBinaryFile(const std::string& filePath);

	/**
	 * @brief Procura por FileDescriptorProto no buffer binario
	 */
	std::vector<google::protobuf::FileDescriptorProto> findFileDescriptors(const std::vector<uint8_t>& data);

	/**
	 * @brief Tenta deserializar um FileDescriptorProto a partir de uma posicao
	 */
	bool tryParseFileDescriptor(const uint8_t* data, size_t maxLen, google::protobuf::FileDescriptorProto& outDescriptor,
	                            size_t& bytesConsumed);

	/**
	 * @brief Gera conteudo .proto a partir de um FileDescriptorProto
	 */
	std::string generateProtoFromDescriptor(const google::protobuf::FileDescriptorProto& descriptor);

	/**
	 * @brief Gera definicao de enum
	 */
	std::string generateEnumDefinition(const google::protobuf::EnumDescriptorProto& enumDesc, int indent);

	/**
	 * @brief Gera definicao de mensagem
	 */
	std::string generateMessageDefinition(const google::protobuf::DescriptorProto& msgDesc, int indent);

	/**
	 * @brief Converte tipo de campo para string
	 */
	std::string fieldTypeToString(const google::protobuf::FieldDescriptorProto& field);

	/**
	 * @brief Converte label de campo para string
	 */
	std::string fieldLabelToString(google::protobuf::FieldDescriptorProto::Label label);

	/**
	 * @brief Valida se um FileDescriptorProto parece valido para Tibia
	 */
	bool isValidTibiaDescriptor(const google::protobuf::FileDescriptorProto& descriptor);

	/**
	 * @brief Extrai nome do arquivo .proto a partir do nome do pacote/arquivo
	 */
	std::string extractProtoFileName(const google::protobuf::FileDescriptorProto& descriptor);

	/**
	 * @brief Analisa campos desconhecidos de um buffer protobuf
	 */
	void analyzeUnknownFields(const uint8_t* data, size_t len, std::map<int, InferredField>& fields, int depth = 0);

	/**
	 * @brief Gera .proto a partir de campos inferidos
	 */
	std::string generateProtoFromInferred(const std::string& messageName, const std::map<int, InferredField>& fields,
	                                      int indent = 0);

	// Cache de descriptors encontrados para evitar duplicatas
	std::set<std::string> m_foundDescriptors;
};

}  // namespace ttrace::extractor::proto
