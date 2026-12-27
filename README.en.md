# TibiaTrace 1.0.9

[![Build](https://github.com/luanluciano93/TibiaTrace/actions/workflows/build.yml/badge.svg)](https://github.com/luanluciano93/TibiaTrace/actions/workflows/build.yml)
[![Release](https://img.shields.io/github/v/release/luanluciano93/TibiaTrace?sort=semver)](https://github.com/luanluciano93/TibiaTrace/releases/latest)
[![License: GPL v3](https://img.shields.io/badge/license-GPLv3-blue.svg)](LICENSE)
[![C++23](https://img.shields.io/badge/C%2B%2B-23-00599C.svg)](https://en.cppreference.com/w/cpp/23)
[![Downloads](https://img.shields.io/github/downloads/luanluciano93/TibiaTrace/total)](https://github.com/luanluciano93/TibiaTrace/releases)

[Português](README.md) | **English**

Tibia protocol analysis tool written in C++23. It works as a transparent proxy between the Tibia client (CipSoft Real Tibia or OTClient) and the server, intercepting and decrypting all communication in real time.

> **Full project documentation (in Portuguese):**
> - [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) - Technical architecture with diagrams
> - [docs/LOGIN_SEQUENCE.md](docs/LOGIN_SEQUENCE.md) - Login packet sequence

---

## Download

Get the prebuilt version from the [Releases page](https://github.com/luanluciano93/TibiaTrace/releases/latest):

- **Windows x64**: `TibiaTrace-vX.Y.Z-windows-x64.zip` - extract it and run `TibiaTrace.exe`. Requires the WebView2 Runtime (included in Windows 11).
- **Linux x64**: `TibiaTrace-vX.Y.Z-linux-x64.tar.gz` - built on Ubuntu 24.04 (requires glibc 2.39 or newer). Extract it, run `./TibiaTrace` and open `http://127.0.0.1:8090` in your browser.

To build from source, see [Building](#building).

## How It Works

```
Tibia client ──HTTP──> TibiaTrace:8888 ──HTTP──> Real server
                        │
                   RSA decrypt → extract XTEA key → RSA re-encrypt
                        │
Tibia client ──TCP──> TibiaTrace:proxy ──TCP──> Game server
                        │
                   XTEA decrypt ↔ zlib decompress ↔ parse opcodes
                        │
                   ┌────┴────────────────┐
                   │                     │
              Dashboard (SSE)      .oxr recording
              Real time            Offline analysis
```

1. **Login**: `HttpLoginProxy` intercepts the HTTP login, decrypts the RSA block to extract the XTEA key, re-encrypts it and forwards it to the real server
2. **Game**: `TcpProxy` sets up a bidirectional TCP tunnel with real-time XTEA decryption
3. **Dashboard**: parsed packets are sent to the browser over SSE
4. **Recording**: the session is saved automatically to `.oxr` for later analysis

## Features

| Category | Description |
|----------|-------------|
| **Proxy** | HTTP login + bidirectional TCP, 1024-bit RSA, 32-round XTEA, zlib |
| **Parsing** | Server and client packets parsed field by field, full binary parsing |
| **Dashboard** | Native GUI (WebView2), SSE streaming, filters, hex dump, system log |
| **Packet Sender** | Custom packet injection with a visual field builder |
| **Recording** | Binary `.oxr` format with session replay |
| **Extraction** | Items, monsters, NPCs, OTBM map, quests, sounds, protobuf definitions |
| **Assets** | Parsing of `appearances.dat`, `staticdata.dat`, `sounds.dat`, `map.dat` |
| **Compatibility** | Client 14.05 or newer, with packet layouts up to 15.30; parsing modes for [Crystal Server](https://github.com/zimbadev/crystalserver) and TFS; CipSoft (Real Tibia) and custom RSA keys supported for decryption |

## Tools

### 1. Sniffer (Main Tool)

Captures and analyzes packets in real time through the web dashboard:

- Settings: Login URL, client packages folder, RSA key type
- Packet streaming with filters (direction, opcode, hex search)
- Details panel with hex dump and parsed fields
- System log with warning/error counters
- Automatic recording: `YYYYMMDD_HHMMSS_characterName_worldName.oxr`

### 2. Packet Sender

Sends custom packets during an active session:

- Direction: Client → Server or Server → Client
- Opcode selector with every protocol type
- Field builder: U8, U16, U32, U64, STRING, DOUBLE, RAW BYTES
- FOR loops for repeated structures
- Hex preview with size calculation
- XTEA and sequence applied automatically

### 3. Extractor

Processes `.oxr` files and exports data to OpenTibia server formats:

| Data | Output Format |
|------|---------------|
| Items | XML (names, IDs, properties) |
| Monsters | Lua (position, loot, sounds) |
| NPCs | Lua (position, trades, dialogues) |
| Map | OTBM (RME compatible) |
| Quests | XML (definitions, objectives) |

### 4. Assets Info

Extracts information from the Tibia client files:

- `appearances.dat` - Visual definitions (Protobuf)
- `staticdata.dat` - Creature/NPC data
- `sounds.dat` - Sound effects
- `map.dat` - Map areas, NPCs, resources
- `package.json` - Client version

### 5. Proto Extractor

Analyzes the Tibia client executable to extract the embedded `.proto` definitions.

## REST API

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/` | GET | Dashboard (SPA) |
| `/api/status` | GET | Sniffer status (JSON) |
| `/api/packets?limit=N&offset=M` | GET | Packet history |
| `/api/events` | GET | Real-time SSE stream |
| `/api/start` | POST | Start the sniffer (loginUrl, packagesDir, rsaKeyType) |
| `/api/send_packet` | POST | Inject a packet (direction + hexPayload) |
| `/api/tool/{name}/run` | POST | Run an extraction tool |
| `/api/tool/status` | GET | Tool status |
| `/api/shutdown` | POST | Shuts TibiaTrace down (sends SIGTERM) |

## Building

### Requirements

- **Compiler**: C++23 (MSVC 2022+, GCC 13+, Clang 16+)
- **Build**: CMake 3.28+
- **Packages**: vcpkg

### Dependencies

| Library | Purpose |
|---------|---------|
| asio | Asynchronous I/O (proxy, web server) |
| spdlog | Structured logging |
| curl | HTTP client (login proxy) |
| openssl | RSA/EVP cryptography |
| zlib | Packet decompression |
| nlohmann-json | JSON serialization |
| protobuf | Protocol Buffers |
| tinyxml2 | XML parsing |
| magic-enum | Enum reflection (opcode names in logs and the dashboard) |
| catch2 | Unit tests |
| abseil | Google utilities |
| webview2-sdk | Embedded GUI (Windows only) |
| wil | Windows Implementation Library (Windows only) |

> On Linux, `webview2-sdk` and `wil` are not installed (declared as `"platform": "windows"` in `vcpkg.json`). The dashboard is opened in a local browser at `http://127.0.0.1:8090`.

### Quick Build

#### Windows
```bash
# 1. Set up vcpkg
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg && bootstrap-vcpkg.bat
cd ..
set VCPKG_ROOT=%cd%\vcpkg

# 2. Build
cmake --preset x64-release
cmake --build --preset x64-release

# Executable: out/build/x64-release/TibiaTrace.exe
```

#### Linux (Ubuntu 24.04+ / Debian)
```bash
# 1. System dependencies
sudo apt update
sudo apt install -y cmake ninja-build build-essential pkg-config \
    curl zip unzip tar autoconf automake libtool python3 linux-libc-dev

# 2. vcpkg
git clone https://github.com/microsoft/vcpkg.git ~/vcpkg
~/vcpkg/bootstrap-vcpkg.sh
export VCPKG_ROOT=~/vcpkg

# 3. Build
cmake --preset linux-release
cmake --build --preset linux-release

# Executable: build/linux-release/TibiaTrace
```

### Available Presets

| Preset | Platform | Config |
|--------|----------|--------|
| `x64-debug` | Windows (Ninja) | Debug |
| `x64-release` | Windows (Ninja) | Release |
| `vs2026-x64-release` | Windows (VS 2026) | Release |
| `vs2026-x64-debug` | Windows (VS 2026) | Debug |
| `vs2026-x64-relwithdebinfo` | Windows (VS 2026) | RelWithDebInfo |
| `vs2026-arm64-release` | Windows ARM64 (VS 2026) | Release |
| `vs2026-arm64-debug` | Windows ARM64 (VS 2026) | Debug |
| `windows-release` | Windows (Ninja) | Release |
| `windows-debug` | Windows (Ninja) | Debug |
| `linux-release` | Linux (Ninja) | Release |
| `linux-debug` | Linux (Ninja) | Debug |

### Tests

The unit tests use Catch2 and are built together with the project. After building, run:

```bash
ctest --preset linux-release      # Linux
ctest --preset x64-release        # Windows
```

They currently cover `crypto/` (XTEA, RSA, compression) and the `NetworkMessage` binary reader.
To build without the tests, configure with `-DTIBIATRACE_BUILD_TESTS=OFF`.

### Formatting

The code follows the `.clang-format` at the repository root, and CI rejects code that doesn't match it.
Use the same clang-format version as CI (the one pinned in `.github/workflows/build.yml`) before opening a PR:

```bash
git ls-files 'src/*.cpp' 'src/*.hpp' 'tests/*.cpp' | xargs clang-format -i
```

## Usage

### 1. Set Up the Client

The client must send its HTTP login to `127.0.0.1:8888` (the `HttpLoginProxy` port).

**CipSoft client (Real Tibia)** — used by default. The client connects to a fixed
endpoint on `tibia.com`. To redirect it to the local proxy, use one of these methods:
- An `/etc/hosts` entry pointing the login domain to `127.0.0.1`
- An iptables rule / MITM proxy
- **Patching the client binary (recommended)** — see below

#### Patching the CipSoft client binary

The client embeds (1) the `loginWebService` URL and (2) the modulus of CipSoft's
public RSA key. To use it with TibiaTrace + OT, both must be replaced in the
binary:

| Item | Original (CipSoft) | New (OT/TibiaTrace) |
|------|--------------------|---------------------|
| URL  | `https://www.tibia.com/clientservices/loginservice.php` | `http://127.0.0.1:8888/login.php` |
| RSA pub modulus | `BC27F992A96B8E2A43F4DFBE1CEF8FD5...` (256 uppercase ASCII hex chars) | `9B646903B45B07AC956568D87353BD71...` |

The RSA key is stored as a 256-char uppercase ASCII hex string (128 bytes /
1024 bits). The URL is null-terminated; a shorter new URL can be padded with `\x00`
up to the original length (this keeps the binary size and avoids moving relocations).

Use the helper script (idempotent, with automatic backup):

```bash
python3 scripts/patch_cipsoft_client.py
# or for a client in another location:
python3 scripts/patch_cipsoft_client.py /path/to/Tibia/bin/client
```

Default path on Linux: `~/.local/share/CipSoft GmbH/Tibia/packages/Tibia/bin/client`.
The script creates `client.preTrace` before the first patch.

**Important:** the CipSoft launcher overwrites the binary after a client update
— apply the patch again after every update. **Don't start it from the launcher** while
using TibiaTrace; run the `client` binary directly.

**OTClient** (alternative) — no patch needed. Use HTTP login pointing to
TibiaTrace on port 8888, either from the login screen (host `127.0.0.1`, port `8888`,
HTTP login checked) or from `Servers_init` in `init.lua` (OTClient Redemption):
```lua
["http://127.0.0.1/login.php"] = {
    port = 8888,
    protocol = 1524, -- your client version (14.05 or newer)
    httpLogin = true,
    useAuthenticator = false
},
```
With `httpLogin = true`, OTClient tries HTTPS and, if that fails, falls back to HTTP, which
is what the proxy serves. Only HTTP login is supported: servers that only use the old
TCP login (port 7171) don't work with TibiaTrace.

### 2. Run

```bash
./TibiaTrace
```

- **Windows**: the dashboard opens automatically in an embedded WebView2 window.
- **Linux**: open `http://127.0.0.1:8090` in your browser (WebView2 doesn't exist on Linux).

### 3. Configure the Dashboard

1. **Login URL**: pick a preset (`OTServ local`, `CipSoft Real Tibia`) or `Outro...` (Other) to type it in
2. **Packages Directory**: pick the CipSoft client preset or `Outro...` (Other) to point to another path
3. **Server Type**: `TFS` or `CRYSTAL` ([Crystal Server](https://github.com/zimbadev/crystalserver)) (affects packet parsing)
4. **RSA Public Key**: `OpenTibiaServer (Crystal Server/OTServ)`, `CipSoft (Real Tibia)` or `Custom` (hex modulus)
5. Click **Start Sniffer**
6. Log in with the client - packets show up in real time

## OXR Format

Binary format for session recordings.

### Header (v2)

| Field | Size | Description |
|-------|------|-------------|
| Signature | 4 bytes | `OXR1` |
| Layout | 2 bytes | `0x0002` (v2: decrypted packets) |
| Reserved | 2 bytes | Future use |
| Proxy port | 2 bytes | uint16 |
| Client version | 2+N bytes | uint16 length + UTF-8 string |
| Login URL | 2+N bytes | uint16 length + UTF-8 string |

### Frames

| Field | Size | Description |
|-------|------|-------------|
| Direction | 1 byte | 0 = client→server, 1 = server→client |
| Timestamp | 8 bytes | Relative milliseconds (uint64) |
| Size | 4 bytes | Payload size (uint32) |
| Data | N bytes | Decrypted payload |

## Project Structure

```
src/
├── main.cpp                    # Entry point, orchestration
├── pch.hpp/cpp                 # Precompiled headers
├── client/                     # Reserved (planned for future features)
├── crypto/                     # 1024-bit RSA, 32-round XTEA, zlib
├── network/
│   ├── proxy/                  # HttpLoginProxy (port 8888), TcpProxy (TCP tunnel)
│   └── store/                  # GameEndpointStore (server IP:port)
├── protocol/
│   ├── codec/                  # SessionState (XTEA, sequence, compression)
│   ├── enums/                  # ServerOpcodes, ClientOpcodes, ProtocolDefinitions
│   ├── items/                  # ItemDatabase, AppearancesLoader (Protobuf)
│   └── parsers/                # NetworkMessage, Client/ServerPacketParser
├── recorder/                   # Session recorder (.oxr)
├── extractor/                  # Data extraction
│   ├── assets/                 # AssetDataProvider (appearances, staticdata, map, sounds)
│   ├── combat/                 # CombatTypes, CombatUtils, SpellBuilder
│   ├── creatures/              # Creature, CreatureStorage
│   ├── extractors/             # Items, Monsters, NPCs, Quests, CreatureSound
│   ├── filters/                # ItemFilters (ignore/replace XML)
│   ├── otbm/                   # OTBMWriter (OTBM v4 format)
│   ├── proto/                  # ProtoExtractor (.proto reverse engineering)
│   └── worldmap/               # Field, WorldMapStorage (map tiles)
├── web/                        # WebServer, WebView2, SSE, TrackerData
├── utils/                      # Constants, Common, StringUtils
└── protobuf/                   # 6 .proto files (appearances, staticdata, map, sounds, shared)
frontend/                       # Web dashboard (SPA - index.html)
data/
├── filters/                    # ItemsIgnore.xml, ItemsReplace.xml
└── items/                      # items.xml (~86K lines)
docs/                           # ARCHITECTURE.md, LOGIN_SEQUENCE.md
scripts/                        # patch_cipsoft_client.py
tests/                          # Unit tests (Catch2)
```

## Configuration

### Constants (src/utils/Constants.hpp)

| Constant | Value | Description |
|----------|-------|-------------|
| `LOGIN_PROXY_LISTEN_PORT` | 8888 | Login proxy port |
| `RSA_BLOCK_SIZE` | 128 | RSA block size (bytes) |
| `MAP_WIDTH` / `MAP_HEIGHT` | 18 / 14 | Map dimensions (tiles) |
| `MAP_MAX_LAYERS` | 16 | Floors (0-15) |
| `MAP_INIT_SURFACE_LAYER` | 7 | Surface level |

### Extraction Filters

- `data/filters/ItemsIgnore.xml` - Item IDs to skip during extraction
- `data/filters/ItemsReplace.xml` - ID replacement mapping

## Legal Notice

This tool is intended **exclusively for educational and research purposes**.

- **DO NOT** use it to cheat on official servers
- **DO NOT** use it for attacks, exploits or malicious activity
- **DO NOT** distribute data extracted from official servers
- Use it only on your own servers or on OpenTibia servers with permission

Misuse may result in permanent bans or legal consequences.

TibiaTrace is an independent project, not affiliated with, sponsored or endorsed by CipSoft GmbH. Tibia is a registered trademark of CipSoft GmbH; the name is used here only to identify the game the tool is compatible with.

## License

Distributed under the [GNU GPL v3.0](LICENSE) license.

**Version:** 1.0.9
