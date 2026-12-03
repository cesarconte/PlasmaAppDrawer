#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

STRICT=0
if [[ "${1:-}" == "--strict" ]]; then
    STRICT=1
elif [[ $# -gt 0 ]]; then
    echo "Uso: $0 [--strict]" >&2
    exit 2
fi

echo "==> Configurando y compilando en build-dev/"
cmake -B build-dev -G Ninja -DCMAKE_INSTALL_PREFIX=/usr -DBUILD_TESTING=ON
cmake --build build-dev

echo "==> Ejecutando suite de tests (ctest)"
ctest --test-dir build-dev --output-on-failure

if [[ "$STRICT" -eq 1 ]]; then
    echo "==> Ejecutando qmllint"
    /usr/lib/qt6/bin/qmllint -I build-dev -I /usr/lib/qt6/qml contents/ui/*.qml

    echo "==> Ejecutando clang-tidy"
    mkdir -p build-dev/.tidy
    sed 's/-mno-direct-extern-access//g' build-dev/compile_commands.json > build-dev/.tidy/compile_commands.json
    clang-tidy -p build-dev/.tidy src/*.cpp

    echo "==> Verificando ausencia de patrones prohibidos"
    if grep -rnE "(CachyOS\.UI|macos-dock|Plasma5Support|bash -c|\bi18n[c]?\()" src/ contents/; then
        echo "ERROR: Se encontraron referencias prohibidas en src/ o contents/" >&2
        exit 1
    fi
    echo "OK: Verificación estricta completada sin errores"
fi
