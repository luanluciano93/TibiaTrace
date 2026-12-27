#!/usr/bin/env python3
"""
Patch do binario do cliente CipSoft (Real Tibia) para uso com TibiaTrace.

Substitui in-place (preservando o tamanho do arquivo):
  1. URL do loginWebService -> http://127.0.0.1:8888/login.php (HttpLoginProxy)
  2. Modulo RSA publico embutido: CipSoft -> OpenTibiaServer (Crystal Server/OTServ)

A chave publica RSA e armazenada como string ASCII hex uppercase de 256 chars
(128 bytes), compativel com o que o TibiaTrace re-criptografa apos extrair a
chave XTEA via primos p,q (Constants.hpp:CRYSTAL_RSA_P/Q).

Uso:
    python3 scripts/patch_cipsoft_client.py [<caminho-do-binario-client>]

Sem argumento, usa o caminho padrao do instalador Linux:
    ~/.local/share/CipSoft GmbH/Tibia/packages/Tibia/bin/client

Cria backup em <client>.preTrace antes do primeiro patch. Idempotente:
detecta binario ja patchado e nao reaplica.

Atencao: o launcher CipSoft sobrescreve o binario quando atualiza o cliente.
Reaplique este patch apos cada atualizacao.
"""
import os
import sys
import shutil

DEFAULT_CLIENT = os.path.expanduser(
    "~/.local/share/CipSoft GmbH/Tibia/packages/Tibia/bin/client"
)

# Strings constantes - devem bater com src/utils/Constants.hpp
CIPSOFT_HEX = (
    "BC27F992A96B8E2A43F4DFBE1CEF8FD51CF43D2803EE34FBBD8634D8B4FA32F7"
    "D9D9E159978DD29156D62F4153E9C5914263FC4986797E12245C1A6C4531EFE4"
    "8A6F7C2EFFFFF18F2C9E1C504031F3E4A2C788EE96618FFFCEC2C3E5BFAFAF74"
    "3B3FC7A872EE60A52C29AA688BDAF8692305312882F1F66EE9D8AEB7F84B1949"
)
OPENTIBIA_HEX = (
    "9B646903B45B07AC956568D87353BD7165139DD7940703B03E6DD079399661B4"
    "A837AA60561D7CCB9452FA0080594909882AB5BCA58A1A1B35F8B1059B72B1212"
    "611C6152AD3DBB3CFBEE7ADC142A75D3D75971509C321C5C24A5BD51FD460F01B"
    "4E15BEB0DE1930528A5D3F15C1E3CBF5C401D6777E10ACAAB33DBE8D5B7FF5"
)

URL_OLD = b"https://www.tibia.com/clientservices/loginservice.php"
URL_NEW = b"http://127.0.0.1:8888/login.php"


def main() -> int:
    client = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_CLIENT
    if not os.path.isfile(client):
        print(f"erro: nao encontrado: {client}", file=sys.stderr)
        return 1

    cip = CIPSOFT_HEX.upper().encode()
    ot = OPENTIBIA_HEX.upper().encode()
    if len(cip) != 256 or len(ot) != 256:
        print("erro: hex esperado em 256 chars (128 bytes)", file=sys.stderr)
        return 1

    if len(URL_NEW) > len(URL_OLD):
        print("erro: URL_NEW maior que URL_OLD", file=sys.stderr)
        return 1
    url_new_padded = URL_NEW + b"\x00" * (len(URL_OLD) - len(URL_NEW))

    with open(client, "rb") as f:
        data = f.read()
    original_size = len(data)

    already_url = data.count(url_new_padded)
    already_rsa = data.count(ot)
    if already_url and already_rsa:
        print(f"ja patchado (url={already_url}, rsa={already_rsa}); nada a fazer")
        return 0

    backup = client + ".preTrace"
    if not os.path.exists(backup):
        shutil.copy2(client, backup)
        print(f"backup: {backup}")

    rsa_count = data.count(cip)
    url_count = data.count(URL_OLD)
    if rsa_count == 0:
        print("erro: modulo RSA CipSoft nao encontrado no binario", file=sys.stderr)
        return 2
    if url_count == 0:
        print("erro: URL loginWebService nao encontrada no binario", file=sys.stderr)
        return 3

    data = data.replace(cip, ot).replace(URL_OLD, url_new_padded)
    if len(data) != original_size:
        print("erro: tamanho do binario mudou", file=sys.stderr)
        return 4

    with open(client, "wb") as f:
        f.write(data)
    print(f"OK: rsa={rsa_count} url={url_count}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
