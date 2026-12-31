#!/usr/bin/env bash
# Compila e roda os testes das regras. Pede um compilador C++17 (g++ ou clang++).
set -euo pipefail
cd "$(dirname "$0")"
SAIDA="$(mktemp -d)"
trap 'rm -rf "$SAIDA"' EXIT
"${CXX:-g++}" -std=c++17 -O1 -g -Wall -Wextra ${SANITIZAR:+-fsanitize=$SANITIZAR} -o "$SAIDA/testes" testes.cpp
"$SAIDA/testes"
