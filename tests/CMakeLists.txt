find_package(Catch2 3 CONFIG REQUIRED)

# Os parsers de pacotes consultam os dados de itens e criaturas, que dependem dos
# protobufs. As regras que geram esses fontes não atravessam diretórios no CMake.
protobuf_generate_cpp(TEST_PROTO_SRCS TEST_PROTO_HDRS ${PROTO_FILES})
if(MSVC)
  set_property(SOURCE ${TEST_PROTO_SRCS} APPEND PROPERTY COMPILE_OPTIONS "/wd4100" "/wd26495")
endif()

# Os testes compilam diretamente os fontes das unidades testadas, sem depender
# do executável principal. Como esses fontes contam com o PCH do projeto,
# o alvo de testes usa o mesmo src/pch.hpp.
add_executable(TibiaTraceTests
  test_xtea.cpp
  test_compression.cpp
  test_rsa.cpp
  test_network_message.cpp
  test_packet_layouts.cpp
  ${CMAKE_SOURCE_DIR}/src/crypto/Xtea.cpp
  ${CMAKE_SOURCE_DIR}/src/crypto/Compression.cpp
  ${CMAKE_SOURCE_DIR}/src/crypto/Rsa.cpp
  ${CMAKE_SOURCE_DIR}/src/extractor/assets/AssetDataProvider.cpp
  ${CMAKE_SOURCE_DIR}/src/protocol/codec/SessionState.cpp
  ${CMAKE_SOURCE_DIR}/src/protocol/items/AppearancesLoader.cpp
  ${CMAKE_SOURCE_DIR}/src/protocol/items/ItemDatabase.cpp
  ${CMAKE_SOURCE_DIR}/src/protocol/parsers/ClientPacketParser.cpp
  ${CMAKE_SOURCE_DIR}/src/protocol/parsers/NetworkMessage.cpp
  ${CMAKE_SOURCE_DIR}/src/protocol/parsers/ServerPacketParser.cpp
  ${CMAKE_SOURCE_DIR}/src/recorder/Recorder.cpp
  ${TEST_PROTO_SRCS}
  ${TEST_PROTO_HDRS}
)

target_include_directories(TibiaTraceTests
  PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

target_include_directories(TibiaTraceTests
  SYSTEM PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR}
)

target_precompile_headers(TibiaTraceTests
  PRIVATE
    ${CMAKE_SOURCE_DIR}/src/pch.hpp
)

target_link_libraries(TibiaTraceTests
  PRIVATE
    Catch2::Catch2WithMain
    asio::asio
    spdlog::spdlog
    OpenSSL::Crypto
    ZLIB::ZLIB
    nlohmann_json::nlohmann_json
    Threads::Threads
    absl::log_internal_message
    absl::log_internal_check_op
    absl::strings
    protobuf::libprotobuf
    magic_enum::magic_enum
)

if(WIN32)
  target_compile_definitions(TibiaTraceTests
    PRIVATE
      WINVER=0x0601
      _WIN32_WINNT=0x0601
  )
  target_link_libraries(TibiaTraceTests PRIVATE ws2_32 crypt32)
endif()

if(MSVC)
  # Mesma runtime estática do executável principal
  set_property(TARGET TibiaTraceTests
    PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

  target_compile_options(TibiaTraceTests PRIVATE
    /permissive-
    /Zc:__cplusplus
    /Zc:preprocessor
    /utf-8
    /bigobj
  )
endif()

add_test(NAME TibiaTraceTests COMMAND TibiaTraceTests)
