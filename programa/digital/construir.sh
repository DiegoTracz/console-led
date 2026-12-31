#!/usr/bin/env bash
# Refaz regras.js depois de mudar um jogo. Pede clang, lld e wasi-libc; quem tem Docker pode usar:
#   docker run --rm -v "$PWD:/p" alpine sh -c 'apk add -q bash clang lld wasi-libc wasi-compiler-rt wasi-libcxx && bash /p/programa/digital/construir.sh'
set -euo pipefail
cd "$(dirname "$0")"
SAIDA="$(mktemp -d)"
trap 'rm -rf "$SAIDA"' EXIT
"${CLANG:-clang++}" --target=wasm32-wasip1 --sysroot="${WASI:-/usr/share/wasi-sysroot}" -mexec-model=reactor -std=c++17 -Os \
    -fno-exceptions -fno-rtti -Wl,--strip-all -o "$SAIDA/regras.wasm" regras.cpp
{ printf '// Gerado por construir.sh a partir de regras.cpp: não editar.\nconst REGRAS="'; base64 "$SAIDA/regras.wasm" | tr -d '\n'; printf '";\n'; } > regras.js
wc -c regras.js
