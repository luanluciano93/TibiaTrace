#pragma once

// Cabecalhos da Biblioteca Padrao (mais usados no projeto)
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <exception>
#include <filesystem>
#include <format>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <regex>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

// Cabecalhos de bibliotecas de terceiros (frequentemente usados)
#include <asio.hpp>
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>

// Configurar o range do magic_enum para opcodes do Tibia (0x00 - 0xFF) ANTES de incluir magic_enum.hpp
// Isto DEVE ser definido antes da primeira inclusao do magic_enum.hpp
// O range padrao eh -128 a 127, mas os opcodes do Tibia vao ate 255
#ifndef MAGIC_ENUM_RANGE_MIN
#define MAGIC_ENUM_RANGE_MIN 0
#endif
#ifndef MAGIC_ENUM_RANGE_MAX
#define MAGIC_ENUM_RANGE_MAX 255
#endif

#include <magic_enum/magic_enum.hpp>

// Cabecalhos OpenSSL
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/rsa.h>

// Cabecalhos do Windows (se necessario)
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <winsock2.h>

#include <ws2tcpip.h>
#endif
