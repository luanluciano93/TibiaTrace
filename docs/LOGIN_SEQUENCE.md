# Sequência de pacotes de login — Servidor -> Cliente

> Documenta a **ordem esperada** dos pacotes do servidor para o cliente durante o
> login do jogador no Tibia (versão 15.24+ / CipSoft). Serve como **mapa de
> recuperação** quando o parser sofre drift: sabendo qual opcode vem em seguida,
> conseguimos identificar em qual pacote falhamos e quantos bytes precisam ser
> pulados até o próximo conhecido.
>
> Atualize este documento sempre que descobrir novos pacotes na sequência, novos
> campos em pacotes existentes, ou quando um pacote conhecido for modificado
> em uma versão futura.

## Como este documento foi construído

Captura em sessão real (2026-05-12):
- **Servidor**: CipSoft Real Tibia (Zunera, prod-lb-na)
- **Versão do protocolo**: 1524 (relatada pelo cliente `15.24.984a9e7188b6c9e7cfc7de3dd87929efb7175dee`)
- **Compressão**: Stream (formato CipSoft 15.x)
- **Personagem**: Knight nível 117, Free Account, sem casa

Os tamanhos abaixo são do **parser atual** (bytes consumidos do payload do opcode).
Quando há drift, marcamos `PARSER:N | REAL:M`, indicando bytes consumidos vs bytes reais trafegados.

## Estágios do login

```
[1] Login HTTP (HttpLoginProxy)   — fora do escopo deste documento
[2] Handshake TCP + RSA/XTEA      — fora do escopo
[3] Mensagem 0: Login Challenge   — handshake, opcode 0x1F (6 bytes)
[4] Mensagem 1: Login Initial     — dados estáticos do personagem (~9.6KB comprimidos)
[5] Mensagem 2: Game World Init   — mundo, inventário, VIPs, UI (~4.8KB comprimidos)
[6] Em diante: pacotes avulsos (checagem de criaturas, atualização de tiles, etc.)
```

---

## Mensagem 0 — Login Challenge

Enviada pelo servidor imediatamente após o handshake TCP. O cliente responde com
`CLIENT_PENDING_GAME` (0x0A) contendo as chaves XTEA + nome do personagem + eco do challenge.

| # | Opcode | Nome | Tamanho | Status | Notas |
|---|--------|------|---------|--------|-------|
| 1 | 0x1F | `SERVER_LOGIN_CHALLENGE` | 6 | OK | timestamp u32 + random u8 |

---

## Mensagem 1 — Login Initial

Enviada pelo servidor logo após validar o login. Contém dados estáticos do
personagem, prey, recursos, daily rewards, bestiary e forja.

| # | Opcode | Nome | Tamanho | Status | Notas |
|---|--------|------|---------|--------|-------|
| 1 | 0x17 | `SERVER_LOGIN_SUCCESS` | 66 | OK | playerId u32, beat u16, 3x double, 2x u8, storeUrl string, coinPacket u16, exiva u8 |
| 2 | 0x0A | `SERVER_LOGIN_OR_PENDING_STATE` | 1 | OK | só o opcode |
| 3 | 0x5B | `SERVER_TASK_BOARD` | 94 | OK | BOUNTY_TASKS (0), 3 criaturas |
| 4 | 0xEE | `SERVER_RESOURCE_BALANCE` | 6 | OK | type=86 BOUNTY_POINTS u32 |
| 5 | 0xEE | `SERVER_RESOURCE_BALANCE` | 6 | OK | type=87 SOULSEALS_POINTS u32 |
| 6 | 0x5B | `SERVER_TASK_BOARD` | 34 | OK | WEEKLY_TASKS (1), vazio |
| 7 | 0xEE | `SERVER_RESOURCE_BALANCE` | 6 | OK | BOUNTY_POINTS |
| 8 | 0xEE | `SERVER_RESOURCE_BALANCE` | 6 | OK | SOULSEALS_POINTS |
| 9 | 0xE8 | `SERVER_SEND_PREY_DATA` | 193 | OK | slot=0, state=3 (Selection), 9 monstros |
| 10 | 0xE8 | `SERVER_SEND_PREY_DATA` | 9 | OK | slot=1, state=0 (Locked) |
| 11 | 0xE8 | `SERVER_SEND_PREY_DATA` | 9 | OK | slot=2, state=0 (Locked) |
| 12 | 0xE9 | `SERVER_SEND_PREY_REROLL_PRICE` | 7 | OK | versão >=1520 não tem os campos taskHunting |
| 13 | 0xEE | `SERVER_RESOURCE_BALANCE` | 10 | OK | type=0 (BANK) u64 |
| 14 | 0xEE | `SERVER_RESOURCE_BALANCE` | 10 | OK | type=10 (PREY_CARDS) u64 |
| 15 | 0xEE | `SERVER_RESOURCE_BALANCE` | 10 | OK | type=20 (REWARD_COLLECTION) u64 |
| 16 | 0xEE | `SERVER_RESOURCE_BALANCE` | 10 | OK | type=70 (FORGE_DUST) u64 |
| 17 | 0xEE | `SERVER_RESOURCE_BALANCE` | 6 | OK | type=80 (UNKNOWN_80) u32 — em >=1520 |
| 18 | 0xEE | `SERVER_RESOURCE_BALANCE` | 6 | OK | BOUNTY_POINTS (u32) |
| 19 | 0xEE | `SERVER_RESOURCE_BALANCE` | 6 | OK | SOULSEALS_POINTS (u32) |
| 20 | 0xE4 | `SERVER_SEND_DAILY_REWARD` | 5058 | OK | 7 dias x recompensas/bônus (formato CIPSOFT) |
| 21 | 0xB9 | `SERVER_BESTIARY_REFRESH_TRACKER` | 3 | OK | isBoss=false, trackerSize=0 |
| 22 | 0xB9 | `SERVER_BESTIARY_REFRESH_TRACKER` | 3 | OK | isBoss=true,  trackerSize=0 |
| 23 | 0x86 | `SERVER_FORGING_DATA` | 372 | OK | 4 classificações + tiers/multiplicadores |
| 24 | 0x1A | `SERVER_BUG_REPORT` | 2 | OK | bug report: desativado |
| 25 | 0xC6 | `SERVER_CYCLOPEDIA_HOUSES_INFO` | varia | OPCIONAL | só é enviado para personagem com casa; em CRYSTAL/CIPSOFT, `houseClientId2` só é enviado quando `hasOwnedHouseData != 0` |
| 26 | 0x0B | `SERVER_GM_ACTIONS` (UUID da sessão) | 39 | OK | A CipSoft 15.24+ reaproveitou o opcode 0x0B para enviar um UUID via `getString()` (ex.: `xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx`). Nos outros tipos de servidor, o parser legado de GM_ACTIONS continua valendo |

> **Personagem sem casa**: o pacote #25 (`0xC6`) é omitido — fluxo observado nesta captura
> (o personagem não possui casa).

---

## Mensagem 2 — Game World Init

Enviada logo após a Mensagem 1. Contém o mapa visível, inventário, dados do
personagem, VIPs, mensagens de boas-vindas e estado da UI/cyclopedia.

| # | Opcode | Nome | Tamanho | Status | Notas |
|---|--------|------|---------|--------|-------|
| 1 | 0xAC | `SERVER_CHANNEL` | 13 | OK | abre o canal padrão (Help, id=7) |
| 2 | 0x0F | `SERVER_ENTER_GAME` | 1 | OK | só o opcode |
| 3 | 0x64 | `SERVER_MAP_DESCRIPTION` | 2934 | OK | mapa visível inicial, 18x14 tiles, 16 andares |
| 4 | 0x78 | `SERVER_SET_INVENTORY` | 5 | OK | slot=1 helmet |
| 5 | 0x78 | `SERVER_SET_INVENTORY` | 9 | OK | slot=2 amulet |
| 6 | 0x78 | `SERVER_SET_INVENTORY` | 5 | OK | slot=3 backpack |
| 7 | 0x78 | `SERVER_SET_INVENTORY` | 5 | OK | slot=4 armor |
| 8 | 0x78 | `SERVER_SET_INVENTORY` | 4 | OK | slot=5 shield |
| 9 | 0x78 | `SERVER_SET_INVENTORY` | 5 | OK | slot=6 weapon |
| 10 | 0x78 | `SERVER_SET_INVENTORY` | 5 | OK | slot=7 legs |
| 11 | 0x78 | `SERVER_SET_INVENTORY` | 5 | OK | slot=8 boots |
| 12 | 0x78 | `SERVER_SET_INVENTORY` | 4 | OK | slot=9 ring |
| 13 | 0x78 | `SERVER_SET_INVENTORY` | 5 | OK | slot=11 store inbox |
| 14 | 0x78 | `SERVER_SET_INVENTORY` | 9 | OK | slot=3 backpack (reenvio com extras) |
| 15 | 0x78 | `SERVER_SET_INVENTORY` | 13 | OK | slot=3 backpack (reenvio final com todas as flags) |
| 16 | 0xDD | `SERVER_CYCLOPEDIA_MAP_DATA` | 4 | OK | SET_CURRENT_AREA (areaId) |
| 17 | 0xC0 | `SERVER_LOOT_CONTAINERS` | 8 | OK | fallback do quickLoot + lista |
| 18 | 0x9F | `SERVER_PLAYER_DATA_BASIC` | 65 | OK | premium, vocação, prey, lista de spells |
| 19 | 0x9C | `SERVER_BLESSINGS` | 7 | OK | bitfield de blessings + contagem |
| 20 | 0xEE | `SERVER_RESOURCE_BALANCE` | 10 | OK | type=1 INVENTORY_MONEY u64 |
| 21 | 0x5E | `SERVER_PASSIVE_COOLDOWN` | 12 | OK | passiveId, cooldown type/current/max/canDecay |
| 22 | 0xEE | `SERVER_RESOURCE_BALANCE` | 10 | OK | type=50 TASK_HUNTING u64 |
| 23 | 0xA9 | `SERVER_SEND_RESTING_AREA_STATE` | 35 | OK | zona, estado, mensagem |
| 24 | 0xA2 | `SERVER_PLAYER_FLAGS` | 10 | OK | normalFlags u32, specialFlags u32 |
| 25 | 0xD4 | `SERVER_VIP_LOGOUT` | 45 | OK | vipGroups (na verdade, a lista de grupos VIP do personagem) |
| 26..N | 0xD2 | `SERVER_VIP_ADD` | varia | OK | uma entrada por amigo (N=12 no personagem observado) |
| N+1 | 0xBD | `SERVER_BOSSTIARY_COOLDOWN_TIMER` | 3 | OK | bossesCount=0 |
| N+2 | 0x61 | `SERVER_BOSSTIARY_DATA` | 37 | OK | abates por tier (Bane / Archfoe / Nemesis) |
| N+3 | 0xB4 | `SERVER_TEXT_MESSAGE` | 57 | OK | "Your last visit in Tibia: ..." |
| N+4 | 0xB4 | `SERVER_TEXT_MESSAGE` | 37 | OK | "Today's boosted creature: ..." |
| N+5 | 0xB4 | `SERVER_TEXT_MESSAGE` | 35 | OK | "Today's boosted boss: ..." |
| N+6 | 0x5C | `SERVER_WEAPON_PROFICIENCY_EXPERIENCE` | 8 | OK | itemId u16, experience u32, desconhecido u16 |
| N+7 | 0x9E | `SERVER_PREMIUM_TRIGGER` | 7 | OK | lista de triggerType u8 |
| N+8 | 0xA8 | `SERVER_SET_STORE_DEEP_LINK` | 4 | OK | u16 + storeServiceType u8 |
| N+9 | 0xA9 | `SERVER_SEND_RESTING_AREA_STATE` | 35 | OK | reenvio (segunda atualização do estado) |
| N+10 | 0xB8 | `SERVER_PVP_SITUATIONS` | 2 | OK | openSituations=0 |
| N+11 | 0xDE | `SERVER_SEND_DAILY_REWARD_COLLECTION_STATE` | 2 | OK | state |
| N+12 | 0xCA | `SERVER_UPDATE_EXIVA_SETTINGS` | 15 | OK | bools para allCharacters/guild/party + 6 campos |
| N+13 | 0xDD | `SERVER_CYCLOPEDIA_MAP_DATA` | 372 | OK | DISCOVERY_DATA — mainAreas/discovered/discoverable |
| N+14 | 0xDD | `SERVER_CYCLOPEDIA_MAP_DATA` | 6 | OK | SET_DISCOVERY_AREA (areaId, toDiscover, pois) |
| N+15 | 0x19 | `SERVER_STORE_BUTTON_INDICATORS` | 3 | OK | saleBanner u8, newBanner u8 |
| N+16 | 0xDD | `SERVER_CYCLOPEDIA_MAP_DATA` | 242 | OK | DONATIONS — minGold u32 + lista |
| N+17 | 0xF4 | `SERVER_ITEM_INFO` | 64 | OK | itemCount + (itemId, data, name) repetido |
| N+18 | 0x8D | `SERVER_CREATURE_LIGHT` | 7 | OK | creatureId u32, level u8, color u8 |
| N+19 | 0x90 | `SERVER_CREATURE_SKULL` | 6 | OK | creatureId u32, skull u8 |
| N+20 | 0x92 | `SERVER_CREATURE_WALKTHROUGH` | 6 | OK | creatureId u32, walkthrough bool |
| N+21 | 0x92 | `SERVER_CREATURE_WALKTHROUGH` | 6 | OK | (duplicado) |
| N+22 | 0x85 | `SERVER_START_AND_STOP_MUSIC` | 4 | OK | para a música (id=12) |
| N+23 | 0x85 | `SERVER_START_AND_STOP_MUSIC` | 4 | OK | inicia a música |

> **Sem drift!** Mensagem 2 completa em uma sessão real após as correções no parser.
> O drift anterior (offset 2745, opcode inválido 0x01) foi resolvido pela combinação
> de correções em RESOURCE_BALANCE type=80, DAILY_REWARD bundleType=3, envio condicional
> de houseClientId2 em CYCLOPEDIA_HOUSES_INFO e GM_ACTIONS->sessionUuid em CIPSOFT.

### Notas sobre o número de VIPs

A quantidade de `SERVER_VIP_ADD` (0xD2) varia conforme a lista do personagem.
Na captura: 12 entradas. A enumeração usa `N` em vez de índice absoluto justamente para
não precisar reescrever a tabela conforme a lista muda.

### Reenvios de inventário (slot=3 backpack)

O servidor envia a backpack 3 vezes: primeiro como item simples (5 bytes), depois
com extras (9 bytes) e por fim com todas as flags (13 bytes). É o padrão normal —
não é drift; é comportamento intencional do servidor.

---

## Como usar este documento para diagnosticar drift

1. **Identifique a mensagem** pelo primeiro opcode:
   - `0x1F` → Mensagem 0 (Login Challenge)
   - `0x17 SERVER_LOGIN_SUCCESS` → Mensagem 1 (Login Initial)
   - `0xAC SERVER_CHANNEL` → Mensagem 2 (Game World Init)
2. **Conte os pacotes parseados** até o ponto da falha.
3. **Compare com a tabela** — se o pacote N falhou, o pacote N+1 deve ter o opcode listado aqui.
4. **Procure esse opcode** nos bytes após o ponto de falha. A diferença de
   posição = bytes que o pacote N deveria ter consumido a mais (ou a menos).

### Exemplo (drift histórico do type 80)

- O pacote #18 falhou com opcode 0x00 no offset 487.
- A tabela diz que após o #17 vem outro RESOURCE_BALANCE (#18 = BOUNTY u32 = 6 bytes).
- Procurei `EE 56` (opcode + tipo BOUNTY) nos bytes após 487.
- Encontrei no offset 489 → diferença = 2 bytes.
- Mas isso era só o EFEITO. A causa estava no #17, que consumiu 4 bytes a mais (u64 vs u32).
- Correção: type=80 deve ser u32 em >=1520.

---

## Formatos que mudam depois da 15.24

As tabelas acima vêm de uma captura 15.24. Os formatos abaixo vêm do código do
[Crystal Server](https://github.com/zimbadev/crystalserver), comparado com o de outro
servidor aberto testado com o cliente oficial 15.32, e **ainda não foram conferidos com
uma captura real**. O salto da 15.30 para a 15.32 não mudou nenhum formato. Se uma
captura 15.25 desalinhar em um pacote da segunda tabela, o corte de versão é o primeiro
suspeito (`PROTOCOL_VERSION_15_30` em `src/utils/Constants.hpp`).

A partir da **15.25**:

| Opcode | Pacote | Mudança |
|---|---|---|
| 0xA7 | `SERVER_FIGHT_MODES` | sem o byte do modo de luta (idem no 0xA0 do cliente) |
| 0xC1 | `SERVER_MONK_STATUS` | tipo 2: lista de posturas ativas (u8 quantidade, u16 cada) |
| 0xDA | `SERVER_CYCLOPEDIA_CHARACTER_INFO_DATA` | defesa sem os dois bônus de táticas de combate |
| 0x86 / 0x87 | forja | limite de pó em um byte; 0x86 sem os custos fixos |
| 0x96 | fala (cliente) | modo de mira no fim, com a posição nos modos 1 e 2 |

A partir da **15.30**:

| Opcode | Pacote | Mudança |
|---|---|---|
| 0x17 | `SERVER_LOGIN_SUCCESS` | mesmos 3 bytes finais, agora pacote de moedas, campanha e tipo de mundo |
| — | descrição de criatura | um byte extra por ícone e uma segunda lista, de um byte por ícone |
| 0x8B | `SERVER_CREATURE_UPDATE_INFO` | tipo 15 novo: a segunda lista de ícones |
| 0xA3 | `SERVER_CANCEL_ATTACK` | segundo u32 |
| 0xAE | edição da mensagem da guild | opcode reaproveitado |
| 0xB1 | ranking (servidor e cliente) | o tipo de mundo virou uma lista (u8 quantidade, u8 cada) |
| 0xBB | ofertas de Reshape da proficiência | opcode reaproveitado |
| 0xC0 | histórico da forja (cliente) | página em u16 e quantidade por página em u8 |
| 0xC4 | `SERVER_WEAPON_PROFICIENCY_INFO` | lista de perks modificados no fim |
| 0xC5 | gema revelada | opcode reaproveitado (u16) |
| 0xD6 / 0xD7 | bestiário | campos do Echo Warden; dificuldade no 0xD6; 0xD7 sem detalhes quando não há progresso |
| 0xDA | `SERVER_CYCLOPEDIA_CHARACTER_INFO_DATA` | ataque: sétimo valor na chance de crítico |
| 0xDD | `SERVER_CYCLOPEDIA_MAP_DATA` | tipo 5 com um bool a mais; tipo 11 novo |
| 0xEE | `SERVER_RESOURCE_BALANCE` | recurso 0x3C em u32 |
| 0x2F / 0x60 | dificuldade do boss / modificações de magias | pacotes novos |

Dois formatos dependem do tipo de servidor escolhido, porque o Crystal Server não envia
o que o cliente oficial lê:

| Opcode | `CIPSOFT` | `CRYSTAL` |
|---|---|---|
| 0xDA, chance de crítico | 7 valores | 6 valores |
| 0xD7 sem progresso | termina no byte do Echo Warden | ainda traz o byte da dificuldade |

## Pendências / próximos pacotes a documentar

- [ ] Mensagem 3+ (eventos pós-login: clima, luz, jogadores ao redor)
- [ ] Sequência ao trocar de andar
- [ ] Sequência ao entrar/sair de container
- [ ] Sequência ao fazer trade com NPC
- [ ] Sequência de logout
- [ ] Variantes: personagem com casa (deve incluir o #25 da Msg 1)
- [ ] Variantes: personagem com bestiary tracker preenchido (#21/#22 da Msg 1)
- [ ] Variantes: vocações diferentes (Knight vs Paladin vs Druid)

> Sempre que adicionar uma sequência nova, mantenha o formato:
> tabela com `# | Opcode | Nome | Tamanho | Status | Notas`.
