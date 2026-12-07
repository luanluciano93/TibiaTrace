#!/usr/bin/env python3
"""
Confere se a versao do projeto e a mesma em todos os arquivos que a citam.

A referencia e o CMakeLists.txt; os outros arquivos precisam bater com ele:
  - vcpkg.json                 "version"
  - README.md / README.en.md   titulo e rodape
  - resources/tibiatrace.rc    FILEVERSION, PRODUCTVERSION e as strings
  - frontend/index.html        selo do topo e tela de configuracao do dashboard

Com --tag, confere tambem se a tag (vX.Y.Z) bate com a versao do codigo.

Uso:
    python3 scripts/check_version.py [--tag vX.Y.Z]

Sai com codigo 1 se alguma versao divergir ou nao for encontrada.
"""

import argparse
import json
import os
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# (arquivo, descricao, regex com um grupo por parte da versao)
CHECKS = [
    ("README.md", "titulo", r"^# TibiaTrace (\d+)\.(\d+)\.(\d+)\s*$"),
    ("README.md", "rodape", r"^\*\*Versão:\*\* (\d+)\.(\d+)\.(\d+)\s*$"),
    ("README.en.md", "titulo", r"^# TibiaTrace (\d+)\.(\d+)\.(\d+)\s*$"),
    ("README.en.md", "rodape", r"^\*\*Version:\*\* (\d+)\.(\d+)\.(\d+)\s*$"),
    ("resources/tibiatrace.rc", "FILEVERSION", r"^\s*FILEVERSION\s+(\d+),(\d+),(\d+),0\s*$"),
    ("resources/tibiatrace.rc", "PRODUCTVERSION", r"^\s*PRODUCTVERSION\s+(\d+),(\d+),(\d+),0\s*$"),
    ("resources/tibiatrace.rc", "FileVersion", r'"FileVersion",\s*"(\d+)\.(\d+)\.(\d+)\.0"'),
    ("resources/tibiatrace.rc", "ProductVersion", r'"ProductVersion",\s*"(\d+)\.(\d+)\.(\d+)\.0"'),
    ("frontend/index.html", "selo do topo", r'<span class="version-badge">v(\d+)\.(\d+)\.(\d+)</span>'),
    ("frontend/index.html", "tela de configuracao", r'<div class="setup-version">TibiaTrace v(\d+)\.(\d+)\.(\d+)</div>'),
]


def read(rel: str) -> str:
    # utf-8-sig ignora o BOM que alguns editores do Windows gravam no inicio do arquivo
    return (ROOT / rel).read_text(encoding="utf-8-sig")


def error(msg: str) -> None:
    # No GitHub Actions vira uma anotacao de erro no resumo do job
    prefix = "::error::" if os.environ.get("GITHUB_ACTIONS") else "ERRO: "
    print(f"{prefix}{msg}")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[1])
    parser.add_argument("--tag", help="tag da release, ex.: v1.2.3")
    args = parser.parse_args()

    match = re.search(r"project\(TibiaTrace VERSION (\d+\.\d+\.\d+)", read("CMakeLists.txt"))
    if not match:
        error("CMakeLists.txt: nao encontrei 'project(TibiaTrace VERSION X.Y.Z'")
        return 1
    expected = match.group(1)
    print(f"Versao de referencia (CMakeLists.txt): {expected}")

    found = [("vcpkg.json", '"version"', json.loads(read("vcpkg.json")).get("version"))]
    for rel, what, pattern in CHECKS:
        matches = re.findall(pattern, read(rel), flags=re.MULTILINE)
        if len(matches) != 1:
            found.append((rel, what, None if not matches else "varias ocorrencias"))
        else:
            found.append((rel, what, ".".join(matches[0])))

    ok = True
    for rel, what, version in found:
        status = "ok" if version == expected else "DIVERGE"
        print(f"  {status:8} {rel} ({what}): {version or 'nao encontrada'}")
        if version != expected:
            ok = False
            error(f"{rel} ({what}): esperado {expected}, encontrado {version or 'nada'}")

    if args.tag is not None and args.tag != f"v{expected}":
        ok = False
        error(f"a tag {args.tag} nao bate com a versao do codigo (v{expected})")

    if ok:
        print("Todas as versoes batem.")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
