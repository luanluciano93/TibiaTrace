#include "ProtoExtractor.hpp"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <sstream>

#include <google/protobuf/io/coded_stream.h>
#include <spdlog/spdlog.h>

namespace ttrace::extractor::proto {

bool ProtoExtractor::extractFromExecutable(const std::string& executablePath,
										   const std::string& outputDir) {
	spdlog::info("[ProtoExtractor] Lendo executavel: {}", executablePath);

	// Ler executavel em memoria
	auto data = readBinaryFile(executablePath);
	if (data.empty()) {
		spdlog::error("[ProtoExtractor] Falha ao ler executavel ou arquivo vazio");
		return false;
	}

	spdlog::info("[ProtoExtractor] Executavel carregado: {} bytes ({:.2f} MB)",
				 data.size(), data.size() / (1024.0 * 1024.0));

	// Criar diretorio de saida
	std::error_code ec;
	std::filesystem::create_directories(outputDir, ec);
	if (ec) {
		spdlog::error("[ProtoExtractor] Falha ao criar diretorio '{}': {}", outputDir, ec.message());
		return false;
	}

	// Procurar FileDescriptorProto no executavel
	spdlog::info("[ProtoExtractor] Procurando FileDescriptorProto no executavel...");
	auto descriptors = findFileDescriptors(data);

	if (descriptors.empty()) {
		spdlog::error("[ProtoExtractor] Nenhum FileDescriptorProto encontrado no executavel");
		return false;
	}

	spdlog::info("[ProtoExtractor] Encontrados {} FileDescriptorProto", descriptors.size());

	// Gerar arquivos .proto
	int successCount = 0;
	for (const auto& descriptor : descriptors) {
		std::string protoFileName = extractProtoFileName(descriptor);
		std::filesystem::path protoPath = std::filesystem::path(outputDir) / protoFileName;

		std::string protoContent = generateProtoFromDescriptor(descriptor);

		std::ofstream outFile(protoPath);
		if (!outFile) {
			spdlog::error("[ProtoExtractor] Falha ao criar arquivo: {}", protoPath.string());
			continue;
		}

		outFile << protoContent;
		outFile.close();

		spdlog::info("[ProtoExtractor] Gerado: {}", protoPath.filename().string());
		successCount++;
	}

	spdlog::info("[ProtoExtractor] {} arquivos .proto gerados com sucesso", successCount);
	return successCount > 0;
}

std::vector<uint8_t> ProtoExtractor::readBinaryFile(const std::string& filePath) {
	std::ifstream file(filePath, std::ios::binary | std::ios::ate);
	if (!file) {
		spdlog::error("[ProtoExtractor] Nao foi possivel abrir: {}", filePath);
		return {};
	}

	std::streamsize size = file.tellg();
	file.seekg(0, std::ios::beg);

	std::vector<uint8_t> buffer(size);
	if (!file.read(reinterpret_cast<char*>(buffer.data()), size)) {
		spdlog::error("[ProtoExtractor] Falha ao ler arquivo: {}", filePath);
		return {};
	}

	return buffer;
}

std::vector<google::protobuf::FileDescriptorProto> ProtoExtractor::findFileDescriptors(
	const std::vector<uint8_t>& data) {

	std::vector<google::protobuf::FileDescriptorProto> descriptors;
	m_foundDescriptors.clear();

	// Procurar por strings que terminam em ".proto" no binario
	// Depois, tentar parsear como FileDescriptorProto a partir de varios offsets
	const char* pattern = ".proto";
	size_t patternLen = strlen(pattern);

	std::vector<size_t> protoStringPositions;

	// Encontrar todas as ocorrencias de ".proto"
	for (size_t i = 0; i + patternLen < data.size(); i++) {
		if (std::memcmp(data.data() + i, pattern, patternLen) == 0) {
			protoStringPositions.push_back(i);
		}
	}

	spdlog::info("[ProtoExtractor] Encontradas {} ocorrencias de '.proto' no binario",
				 protoStringPositions.size());

	// Para cada ocorrencia de ".proto", tentar encontrar o inicio do nome do arquivo
	// e depois o inicio do FileDescriptorProto
	std::set<size_t> testedOffsets;

	for (size_t protoPos : protoStringPositions) {
		// Voltar para encontrar o inicio do nome do arquivo
		// O nome e precedido por: tag (0x0A) + tamanho (varint)
		// Exemplo: 0x0A 0x12 "appearances.proto"

		for (size_t backOffset = 8; backOffset < 300 && backOffset <= protoPos; backOffset++) {
			size_t potentialStart = protoPos - backOffset;

			// Pular se ja testamos este offset
			if (testedOffsets.count(potentialStart) > 0) {
				continue;
			}

			// Verificar se comeca com tag valido para field 1 (name)
			// Field 1, wire type 2 (length-delimited) = 0x0A
			if (data[potentialStart] != 0x0A) {
				continue;
			}

			// Ler o tamanho (varint)
			size_t pos = potentialStart + 1;
			uint64_t nameLen = 0;
			int shift = 0;
			bool validVarint = true;

			while (pos < data.size() && shift < 35) {
				uint8_t byte = data[pos++];
				nameLen |= static_cast<uint64_t>(byte & 0x7F) << shift;
				if ((byte & 0x80) == 0) break;
				shift += 7;
				if (pos >= data.size()) {
					validVarint = false;
					break;
				}
			}

			if (!validVarint || nameLen == 0 || nameLen > 250) {
				continue;
			}

			// Verificar se o nome termina com ".proto"
			if (pos + nameLen > data.size()) {
				continue;
			}

			std::string potentialName(
				reinterpret_cast<const char*>(data.data() + pos),
				static_cast<size_t>(nameLen));

			if (potentialName.size() < 7 ||
				potentialName.substr(potentialName.size() - 6) != ".proto") {
				continue;
			}

			// Verificar se o nome parece valido (caracteres permitidos)
			bool validName = true;
			for (char c : potentialName) {
				if (!std::isalnum(c) && c != '_' && c != '.' && c != '/' && c != '-') {
					validName = false;
					break;
				}
			}

			if (!validName) {
				continue;
			}

			testedOffsets.insert(potentialStart);

			spdlog::debug("[ProtoExtractor] Testando candidato em offset {}: '{}'",
						 potentialStart, potentialName);

			// Tentar parsear como FileDescriptorProto
			google::protobuf::FileDescriptorProto descriptor;
			size_t bytesConsumed = 0;

			// Tentar varios tamanhos, comecando pequeno
			bool found = false;
			for (size_t tryLen = 50; tryLen <= 100000 && potentialStart + tryLen <= data.size(); tryLen += 50) {
				if (tryParseFileDescriptor(data.data() + potentialStart, tryLen, descriptor, bytesConsumed)) {
					// Verificar se e valido
					if (isValidTibiaDescriptor(descriptor)) {
						std::string key = descriptor.name();
						if (m_foundDescriptors.find(key) == m_foundDescriptors.end()) {
							m_foundDescriptors.insert(key);
							descriptors.push_back(descriptor);
							spdlog::info("[ProtoExtractor] Descriptor encontrado: {} ({} msgs, {} enums)",
										descriptor.name(),
										descriptor.message_type_size(),
										descriptor.enum_type_size());
							found = true;
						}
					}
					break;
				}
			}

			if (found) {
				break;  // Encontrou para esta posicao de ".proto", ir para proxima
			}
		}
	}

	return descriptors;
}

bool ProtoExtractor::tryParseFileDescriptor(const uint8_t* data, size_t maxLen,
											google::protobuf::FileDescriptorProto& outDescriptor,
											size_t& bytesConsumed) {
	// Tentar parsear como FileDescriptorProto usando CodedInputStream
	// Isso permite parsing parcial sem exigir que todo buffer seja consumido
	google::protobuf::FileDescriptorProto tempDescriptor;

	google::protobuf::io::CodedInputStream input(data, static_cast<int>(maxLen));
	input.SetRecursionLimit(100);

	// Tentar parsear
	if (!tempDescriptor.ParseFromCodedStream(&input)) {
		return false;
	}

	// Verificar se parece valido
	if (!tempDescriptor.has_name() || tempDescriptor.name().empty()) {
		return false;
	}

	// Verificar se o nome termina com .proto
	const std::string& name = tempDescriptor.name();
	if (name.size() < 6 || name.substr(name.size() - 6) != ".proto") {
		return false;
	}

	// Verificar se tem pelo menos uma mensagem ou enum
	if (tempDescriptor.message_type_size() == 0 && tempDescriptor.enum_type_size() == 0) {
		return false;
	}

	outDescriptor = tempDescriptor;
	bytesConsumed = input.CurrentPosition();
	return true;
}

bool ProtoExtractor::isValidTibiaDescriptor(const google::protobuf::FileDescriptorProto& descriptor) {
	// Verificar se parece um descriptor do Tibia
	const std::string& name = descriptor.name();

	// Deve ter nome valido
	if (name.empty()) {
		return false;
	}

	// Filtrar descriptors do google.protobuf (sao internos do protobuf)
	if (name.find("google/protobuf/") == 0) {
		return false;
	}

	// Deve ter pelo menos uma mensagem ou enum
	if (descriptor.message_type_size() == 0 && descriptor.enum_type_size() == 0) {
		return false;
	}

	// Verificar se os nomes de mensagem parecem validos
	for (int i = 0; i < descriptor.message_type_size(); i++) {
		const auto& msg = descriptor.message_type(i);
		if (msg.name().empty()) {
			return false;
		}
		// Nome deve conter apenas caracteres validos
		for (char c : msg.name()) {
			if (!std::isalnum(c) && c != '_') {
				return false;
			}
		}
	}

	return true;
}

std::string ProtoExtractor::extractProtoFileName(
	const google::protobuf::FileDescriptorProto& descriptor) {

	std::string name = descriptor.name();

	// Se ja termina com .proto, usar como esta
	if (name.size() >= 6 && name.substr(name.size() - 6) == ".proto") {
		// Remover caminho, manter apenas o nome do arquivo
		size_t lastSlash = name.find_last_of('/');
		if (lastSlash != std::string::npos) {
			name = name.substr(lastSlash + 1);
		}
		return name;
	}

	// Caso contrario, adicionar .proto
	return name + ".proto";
}

std::string ProtoExtractor::generateProtoFromDescriptor(
	const google::protobuf::FileDescriptorProto& descriptor) {

	std::ostringstream ss;

	// Cabecalho
	ss << "// Extracted from Tibia client by TibiaTrace ProtoExtractor\n";
	ss << "// Original file: " << descriptor.name() << "\n\n";

	// Sintaxe
	if (descriptor.has_syntax() && descriptor.syntax() == "proto3") {
		ss << "syntax = \"proto3\";\n\n";
	} else {
		ss << "syntax = \"proto2\";\n\n";
	}

	// Pacote
	if (descriptor.has_package() && !descriptor.package().empty()) {
		ss << "package " << descriptor.package() << ";\n\n";
	}

	// Importacoes
	for (int i = 0; i < descriptor.dependency_size(); i++) {
		ss << "import \"" << descriptor.dependency(i) << "\";\n";
	}
	if (descriptor.dependency_size() > 0) {
		ss << "\n";
	}

	// Enums de nivel superior
	for (int i = 0; i < descriptor.enum_type_size(); i++) {
		ss << generateEnumDefinition(descriptor.enum_type(i), 0);
		ss << "\n";
	}

	// Mensagens
	for (int i = 0; i < descriptor.message_type_size(); i++) {
		ss << generateMessageDefinition(descriptor.message_type(i), 0);
		ss << "\n";
	}

	return ss.str();
}

std::string ProtoExtractor::generateEnumDefinition(
	const google::protobuf::EnumDescriptorProto& enumDesc, int indent) {

	std::ostringstream ss;
	std::string indentStr(indent * 2, ' ');

	ss << indentStr << "enum " << enumDesc.name() << " {\n";

	for (int i = 0; i < enumDesc.value_size(); i++) {
		const auto& value = enumDesc.value(i);
		ss << indentStr << "  " << value.name() << " = " << value.number() << ";\n";
	}

	ss << indentStr << "}\n";

	return ss.str();
}

std::string ProtoExtractor::generateMessageDefinition(
	const google::protobuf::DescriptorProto& msgDesc, int indent) {

	std::ostringstream ss;
	std::string indentStr(indent * 2, ' ');

	ss << indentStr << "message " << msgDesc.name() << " {\n";

	// Enumeracoes aninhadas
	for (int i = 0; i < msgDesc.enum_type_size(); i++) {
		ss << generateEnumDefinition(msgDesc.enum_type(i), indent + 1);
	}

	// Mensagens aninhadas
	for (int i = 0; i < msgDesc.nested_type_size(); i++) {
		ss << generateMessageDefinition(msgDesc.nested_type(i), indent + 1);
	}

	// Campos (excluindo os que pertencem a um oneof)
	for (int i = 0; i < msgDesc.field_size(); i++) {
		const auto& field = msgDesc.field(i);

		// Pula campos que pertencem a um oneof - serao escritos dentro do bloco oneof
		if (field.has_oneof_index()) {
			continue;
		}

		ss << indentStr << "  ";
		ss << fieldLabelToString(field.label()) << " ";
		ss << fieldTypeToString(field) << " ";
		ss << field.name() << " = " << field.number();

		// Opcoes (como valor padrao, packed, etc)
		if (field.has_default_value()) {
			ss << " [default = ";
			switch (field.type()) {
				case google::protobuf::FieldDescriptorProto::TYPE_STRING:
					ss << "\"" << field.default_value() << "\"";
					break;
				case google::protobuf::FieldDescriptorProto::TYPE_BOOL:
					ss << (field.default_value() == "true" ? "true" : "false");
					break;
				default:
					ss << field.default_value();
					break;
			}
			ss << "]";
		}

		ss << ";\n";
	}

	// Campos oneof
	for (int i = 0; i < msgDesc.oneof_decl_size(); i++) {
		const auto& oneof = msgDesc.oneof_decl(i);
		ss << indentStr << "  oneof " << oneof.name() << " {\n";

		// Encontrar campos que pertencem a este oneof
		for (int j = 0; j < msgDesc.field_size(); j++) {
			const auto& field = msgDesc.field(j);
			if (field.has_oneof_index() && field.oneof_index() == i) {
				ss << indentStr << "	";
				ss << fieldTypeToString(field) << " ";
				ss << field.name() << " = " << field.number() << ";\n";
			}
		}

		ss << indentStr << "  }\n";
	}

	ss << indentStr << "}\n";

	return ss.str();
}

std::string ProtoExtractor::fieldTypeToString(
	const google::protobuf::FieldDescriptorProto& field) {

	switch (field.type()) {
		case google::protobuf::FieldDescriptorProto::TYPE_DOUBLE:
			return "double";
		case google::protobuf::FieldDescriptorProto::TYPE_FLOAT:
			return "float";
		case google::protobuf::FieldDescriptorProto::TYPE_INT64:
			return "int64";
		case google::protobuf::FieldDescriptorProto::TYPE_UINT64:
			return "uint64";
		case google::protobuf::FieldDescriptorProto::TYPE_INT32:
			return "int32";
		case google::protobuf::FieldDescriptorProto::TYPE_FIXED64:
			return "fixed64";
		case google::protobuf::FieldDescriptorProto::TYPE_FIXED32:
			return "fixed32";
		case google::protobuf::FieldDescriptorProto::TYPE_BOOL:
			return "bool";
		case google::protobuf::FieldDescriptorProto::TYPE_STRING:
			return "string";
		case google::protobuf::FieldDescriptorProto::TYPE_GROUP:
			return "group";
		case google::protobuf::FieldDescriptorProto::TYPE_MESSAGE:
		case google::protobuf::FieldDescriptorProto::TYPE_ENUM:
			// Usa o nome do tipo (pode ser qualificado com pacote)
			if (field.has_type_name()) {
				std::string typeName = field.type_name();
				// Remover ponto inicial se existir
				if (!typeName.empty() && typeName[0] == '.') {
					typeName = typeName.substr(1);
				}
				return typeName;
			}
			return "unknown";
		case google::protobuf::FieldDescriptorProto::TYPE_BYTES:
			return "bytes";
		case google::protobuf::FieldDescriptorProto::TYPE_UINT32:
			return "uint32";
		case google::protobuf::FieldDescriptorProto::TYPE_SFIXED32:
			return "sfixed32";
		case google::protobuf::FieldDescriptorProto::TYPE_SFIXED64:
			return "sfixed64";
		case google::protobuf::FieldDescriptorProto::TYPE_SINT32:
			return "sint32";
		case google::protobuf::FieldDescriptorProto::TYPE_SINT64:
			return "sint64";
		default:
			return "unknown";
	}
}

std::string ProtoExtractor::fieldLabelToString(
	google::protobuf::FieldDescriptorProto::Label label) {

	switch (label) {
		case google::protobuf::FieldDescriptorProto::LABEL_OPTIONAL:
			return "optional";
		case google::protobuf::FieldDescriptorProto::LABEL_REQUIRED:
			return "required";
		case google::protobuf::FieldDescriptorProto::LABEL_REPEATED:
			return "repeated";
		default:
			return "optional";
	}
}

bool ProtoExtractor::inferProtoFromDatFile(const std::string& datFilePath,
										   const std::string& outputDir,
										   const std::string& protoName) {
	spdlog::info("[ProtoExtractor] Analisando arquivo: {}", datFilePath);

	// Ler arquivo
	auto data = readBinaryFile(datFilePath);
	if (data.empty()) {
		spdlog::error("[ProtoExtractor] Falha ao ler arquivo ou arquivo vazio");
		return false;
	}

	spdlog::info("[ProtoExtractor] Arquivo carregado: {} bytes", data.size());

	// Analisar campos
	std::map<int, InferredField> fields;
	analyzeUnknownFields(data.data(), data.size(), fields, 0);

	if (fields.empty()) {
		spdlog::error("[ProtoExtractor] Nenhum campo encontrado no arquivo");
		return false;
	}

	spdlog::info("[ProtoExtractor] Encontrados {} campos de nivel superior", fields.size());

	// Gerar .proto
	std::string protoContent = generateProtoFromInferred(protoName, fields, 0);

	// Criar diretorio de saida
	std::error_code ec;
	std::filesystem::create_directories(outputDir, ec);

	// Salvar arquivo
	std::string outputPath = outputDir + "/" + protoName + ".proto";
	std::ofstream outFile(outputPath);
	if (!outFile) {
		spdlog::error("[ProtoExtractor] Falha ao criar arquivo: {}", outputPath);
		return false;
	}

	outFile << protoContent;
	outFile.close();

	spdlog::info("[ProtoExtractor] Gerado: {}.proto ({} campos inferidos)",
				 protoName, fields.size());
	return true;
}

void ProtoExtractor::analyzeUnknownFields(const uint8_t* data, size_t len,
										  std::map<int, InferredField>& fields, int depth) {
	if (depth > 10 || len == 0) return;  // Limita profundidade de recursao

	size_t pos = 0;
	while (pos < len) {
		// Ler tag (varint)
		uint64_t tag = 0;
		int shift = 0;
		while (pos < len && shift < 64) {
			uint8_t byte = data[pos++];
			tag |= static_cast<uint64_t>(byte & 0x7F) << shift;
			if ((byte & 0x80) == 0) break;
			shift += 7;
		}

		if (pos > len) break;

		int fieldNumber = static_cast<int>(tag >> 3);
		int wireType = static_cast<int>(tag & 0x07);

		if (fieldNumber <= 0 || fieldNumber > 536870911) break;  // Numero de campo invalido, para o parsing

		// Verificar se o campo ja foi visto antes (para detectar repeated)
		bool fieldAlreadyExists = fields.count(fieldNumber) > 0;

		// Criar ou atualizar campo
		auto& field = fields[fieldNumber];
		field.fieldNumber = fieldNumber;
		field.wireType = wireType;

		// Processar valor baseado no wire type
		switch (wireType) {
			case 0: {  // Varint (inteiro de tamanho variavel)
				uint64_t value = 0;
				shift = 0;
				while (pos < len && shift < 64) {
					uint8_t byte = data[pos++];
					value |= static_cast<uint64_t>(byte & 0x7F) << shift;
					if ((byte & 0x80) == 0) break;
					shift += 7;
				}
				// Tentar determinar se e bool, int32, uint32, int64, uint64
				if (value <= 1) {
					field.inferredType = "bool";
				} else if (value <= 0xFFFFFFFF) {
					field.inferredType = "uint32";
				} else {
					field.inferredType = "uint64";
				}
				break;
			}
			case 1: {  // 64-bit (fixed64, sfixed64, double)
				if (pos + 8 > len) { pos = len; break; }
				pos += 8;
				field.inferredType = "fixed64";
				break;
			}
			case 2: {  // Delimitado por comprimento (string, bytes, mensagem embutida, repeated packed)
				uint64_t length = 0;
				shift = 0;
				while (pos < len && shift < 64) {
					uint8_t byte = data[pos++];
					length |= static_cast<uint64_t>(byte & 0x7F) << shift;
					if ((byte & 0x80) == 0) break;
					shift += 7;
				}

				if (pos + length > len) { pos = len; break; }

				const uint8_t* fieldData = data + pos;
				size_t fieldLen = static_cast<size_t>(length);

				// Tenta determinar se e string, bytes ou mensagem
				bool hasControlChars = false;
				for (size_t i = 0; i < fieldLen && i < 100; i++) {
					uint8_t c = fieldData[i];
					if (c < 0x20 && c != '\t' && c != '\n' && c != '\r') {
						hasControlChars = true;
					}
				}

				// Tenta parsear como mensagem aninhada
				std::map<int, InferredField> nestedFields;
				if (fieldLen > 0 && hasControlChars) {
					analyzeUnknownFields(fieldData, fieldLen, nestedFields, depth + 1);
				}

				if (!nestedFields.empty() && nestedFields.size() >= 1) {
					// Aparenta ser uma mensagem aninhada
					field.isMessage = true;
					field.inferredType = "Message_" + std::to_string(fieldNumber);
					// Mescla campos aninhados
					for (const auto& [num, nested] : nestedFields) {
						field.nestedFields[num] = nested;
					}
				} else if (!hasControlChars && fieldLen > 0) {
					// Provavelmente string
					field.inferredType = "string";
				} else {
					// Bytes ou mensagem que nao conseguimos parsear
					field.inferredType = "bytes";
				}

				pos += fieldLen;
				break;
			}
			case 5: {  // 32-bit (fixed32, sfixed32, float)
				if (pos + 4 > len) { pos = len; break; }
				pos += 4;
				field.inferredType = "fixed32";
				break;
			}
			default:
				// Tipo de wire desconhecido, para o parsing
				pos = len;
				break;
		}

		// Se vimos o mesmo campo mais de uma vez, eh repeated
		if (fieldAlreadyExists) {
			field.isRepeated = true;
		}
	}
}

std::string ProtoExtractor::generateProtoFromInferred(const std::string& messageName,
													  const std::map<int, InferredField>& fields,
													  int indent) {
	std::ostringstream ss;
	std::string indentStr(indent * 2, ' ');

	if (indent == 0) {
		// Cabecalho do arquivo
		ss << "// Auto-generated by TibiaTrace ProtoExtractor\n";
		ss << "// Inferred from binary .dat file - field names are placeholders\n\n";
		ss << "syntax = \"proto2\";\n\n";
		ss << "package tibia.protobuf." << messageName << ";\n\n";
	}

	// Primeiro, gerar mensagens aninhadas
	for (const auto& [fieldNum, field] : fields) {
		if (field.isMessage && !field.nestedFields.empty()) {
			ss << generateProtoFromInferred("Message_" + std::to_string(fieldNum),
											field.nestedFields, indent);
			ss << "\n";
		}
	}

	// Gerar mensagem principal
	std::string msgName = (indent == 0) ? "Root" : messageName;
	ss << indentStr << "message " << msgName << " {\n";

	for (const auto& [fieldNum, field] : fields) {
		ss << indentStr << "  ";
		if (field.isRepeated) {
			ss << "repeated ";
		} else {
			ss << "optional ";
		}

		if (field.isMessage && !field.nestedFields.empty()) {
			ss << "Message_" << fieldNum;
		} else {
			ss << field.inferredType;
		}

		ss << " field_" << fieldNum << " = " << fieldNum << ";\n";
	}

	ss << indentStr << "}\n";

	return ss.str();
}

} // namespace ttrace::extractor::proto
