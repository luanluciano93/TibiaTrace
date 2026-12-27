# TibiaTrace - Arquitetura

> **Este arquivo descreve a arquitetura técnica do TibiaTrace com diagramas visuais.**

### Documentação relacionada
- [README.md](../README.md) - Documentação pública e uso
- [LOGIN_SEQUENCE.md](LOGIN_SEQUENCE.md) - Sequência de pacotes de login

### Quando atualizar este arquivo
- Ao adicionar/remover módulos ou dependências entre módulos
- Ao mudar o fluxo de dados (ex.: novo canal de saída, novo tipo de proxy)
- Ao mudar o modelo de concorrência ou de threads
- Ao adicionar uma nova tecnologia ou substituir uma existente
- **Sempre revise este arquivo após alterações estruturais!**

---

## Visão geral do sistema

```
┌─────────────┐     ┌──────────────────────────────────────────────────┐     ┌──────────────┐
│             │     │                  TibiaTrace                      │     │              │
│   Cliente   │────>│  HttpLoginProxy:8888  ──>  GameEndpointStore    │────>│   Servidor   │
│Tibia/CipSoft│<────│  TcpProxy:dinâmica    <──  SessionState         │<────│   do jogo    │
│             │     │                                                  │     │              │
└─────────────┘     │  ┌─────────────┐  ┌───────────┐  ┌───────────┐ │     └──────────────┘
                    │  │ WebServer   │  │ Recorder  │  │ Extractor │ │     (CipSoft/Crystal/TFS)
                    │  │ REST + SSE  │  │ arq. .oxr │  │ Saída     │ │
                    │  └──────┬──────┘  └───────────┘  └───────────┘ │
                    └─────────┼────────────────────────────────────────┘
                              │
                    ┌─────────┴──────────┐
                    │  WebView2 / Browser │
                    │  Dashboard (SPA)    │
                    └────────────────────┘
```

## Grafo de dependências dos módulos

```
main.cpp
  ├── web/WebServer          (API REST + streaming SSE)
  │     └── web/WebViewWindow  (GUI do Windows, abre o dashboard)
  ├── network/proxy/HttpLoginProxy
  │     ├── crypto/Rsa         (descriptografa o login do cliente, recriptografa para o servidor)
  │     └── network/store/GameEndpointStore  (guarda a chave XTEA + IP:porta do servidor)
  ├── network/proxy/TcpProxy
  │     ├── crypto/Xtea        (criptografia simétrica dos pacotes do jogo)
  │     ├── crypto/Compression (inflate/deflate com zlib)
  │     ├── protocol/codec/SessionState  (estado da criptografia, números de sequência)
  │     ├── protocol/parsers/ServerPacketParser
  │     │     └── protocol/parsers/ServerPackets.hpp  (~10 mil linhas)
  │     ├── protocol/parsers/ClientPacketParser
  │     │     └── protocol/parsers/ClientPackets.hpp  (~4,5 mil linhas)
  │     ├── recorder/Recorder  (gravação de sessão em .oxr)
  │     └── web/PacketNotifier (envia para o stream SSE)
  ├── extractor/Extractor      (processamento offline de .oxr)
  │     ├── extractor/extractors/*  (itens, monstros, NPCs, quests)
  │     ├── extractor/otbm/OTBMWriter  (exportação de mapa)
  │     ├── extractor/assets/AssetDataProvider  (leitura dos arquivos do cliente)
  │     └── extractor/proto/ProtoExtractor  (extrai .proto do binário)
  └── protocol/items/ItemDatabase + AppearancesLoader
```

## Camadas do fluxo de dados

### Camada 1: Interceptação de rede

```
Cliente ──HTTP POST──> HttpLoginProxy ──cURL──> Servidor real
  │                        │
  │                   RSA: descriptografa/recriptografa
  │                   Extrai a chave XTEA
  │                   Armazena o endpoint do jogo
  │
Cliente ──TCP──> TcpProxy ──TCP──> Servidor do jogo
                     │
               XTEA: descriptografa nos dois sentidos
               Descomprime se necessário
               Parseia os opcodes dos pacotes
```

### Camada 2: Parsing do protocolo

```
Bytes brutos ──> NetworkMessage (leitor binário)
                       │
                 ┌─────┴─────┐
                 │            │
       ServerPacketParser  ClientPacketParser
                 │            │
       ServerPackets.hpp  ClientPackets.hpp
       (120+ opcodes)     (100+ opcodes)
                 │            │
                 └─────┬──────┘
                       │
          Dados do pacote parseado (JSON)
```

### Camada 3: Saída de dados

```
Pacotes parseados ──> WebServer ──SSE──> Dashboard (tempo real)
       │
       ├──> Recorder ──> arquivo .oxr (registro da sessão)
       │
       └──> Extractor (offline) ──> XML de itens
                                 ──> Lua de monstros
                                 ──> Lua de NPCs
                                 ──> Mapa OTBM
                                 ──> XML de quests
```

## Modelo de concorrência

- **Thread principal**: loop de mensagens do WebView2 (Windows) ou espera por sinal (Linux)
- **ASIO io_context**: contexto único compartilhado por HttpLoginProxy, TcpProxy e WebServer
- **ASIO strands**: um strand por conexão no TcpProxy, para tratar pacotes de forma thread-safe
- **Threads de trabalho**: pool de `std::thread` executa o io_context (normalmente hardware_concurrency)
- **Proteção por mutex**: GameEndpointStore, buffer de pacotes do WebServer, FileLogger
- **Sem criação direta de threads para rede** - tudo assíncrono via ASIO

## Pipeline de criptografia

```
                    Fase de login
                    =============
Cliente ──> RSA(1024-bit, chave privada OT) ──> Descriptografa ──> chave XTEA extraída
                                                                            │
Recriptografa ──> RSA(1024-bit, chave pública do servidor) ──> Servidor     │
                                                                            │
                    Fase de jogo                                            │
                    ============                                            │
Cliente  ──> XTEA(chave) ──> Descriptografa ──> Descomprime ──> Parseia     │
Servidor ──> XTEA(chave) ──> Descriptografa ──> Descomprime ──> Parseia     │
                  │                                                         │
                  └─ chave ─────────────────────────────────────────────────┘
```

## Arquitetura da gravação de sessão

```
TcpProxy (ao vivo) ──pacotes descriptografados──> SessionRecorder
                                                       │
                                             Arquivo binário .oxr
                                           (cabeçalho OXR1 + frames)
                                                       │
                                                  ┌────┴────┐
                                                  │         │
                                         Extractor      WatchPlayer
                                  (mineração de dados)  (replay/assistir)
```

## Arquitetura do frontend

Aplicação de página única (`frontend/index.html`):

```
┌───────────────────────────────────────────────┐
│  Barra lateral: seleção de ferramenta         │
│  ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌───────┐    │
│  │Sniff│ │Extr │ │Asset│ │Proto│ │PktSend│    │
│  └──┬──┘ └──┬──┘ └──┬──┘ └──┬──┘ └───┬───┘    │
├─────┼───────┼───────┼───────┼────────┼────────┤
│     └───────┴───────┴───────┴────────┘        │
│  Área de conteúdo principal:                  │
│  ┌──────────────────┐  ┌────────────────────┐ │
│  │ Lista de pacotes │  │ Detalhe do pacote  │ │
│  │ (SSE ao vivo)    │  │ (hex dump +        │ │
│  │ filtro/busca     │  │  campos parseados) │ │
│  └──────────────────┘  └────────────────────┘ │
│  ┌──────────────────────────────────────────┐ │
│  │ Log do sistema (qtd. de avisos/erros)    │ │
│  └──────────────────────────────────────────┘ │
└───────────────────────────────────────────────┘

Comunicação: API REST (configuração, ferramentas) + SSE (pacotes em tempo real)
```

## Referência de tamanho dos arquivos

Estes arquivos são excepcionalmente grandes - procure pelo opcode ou nome da função em vez de ler o arquivo inteiro:

| Arquivo | Linhas | Motivo |
|---------|--------|--------|
| `ServerPackets.hpp` | ~10.000 | Cada tipo de pacote do servidor tem sua própria função de parse |
| `ClientPackets.hpp` | ~4.500 | Cada tipo de pacote do cliente tem sua própria função de parse |
| `data/items/items.xml` | ~86.000 | Banco de dados completo de itens do Tibia |
| `frontend/index.html` | ~3.000+ | SPA inteira em um único arquivo (HTML + CSS + JS) |
| `PacketParser.cpp` | ~1.500 | Switch-case de tratamento de pacotes do lado da extração |
| `WebServer.cpp` | ~1.200 | Todas as rotas HTTP + gerenciamento de SSE |

## Escolhas de tecnologia e motivos

| Escolha | Motivo |
|---------|--------|
| C++23 | Recursos modernos (std::format, ranges, concepts), desempenho para parsing em tempo real |
| ASIO (standalone) | I/O assíncrono sem depender do Boost, biblioteca de rede consolidada |
| WebView2 | GUI nativa no Windows sem o peso de Qt/wxWidgets |
| SSE em vez de WebSocket | Implementação mais simples no servidor; streaming unidirecional é suficiente |
| `index.html` único | Frontend sem etapa de build, fácil de embutir |
| Formato binário .oxr | Compacto, I/O rápido, estrutura simples para escrita em streaming |
| magic_enum | Reflexão de enums sem custo para converter opcode em string nos logs/dashboard |
| PCH | Obrigatório - headers complexos (ServerPackets.hpp) tornariam os builds insuportáveis |

---

## Próximos passos arquiteturais

Mudanças arquiteturais planejadas:
- Modo headless (CLI sem WebView2)
- Sistema de plugins para extractors
- Arquivo de configuração externo
