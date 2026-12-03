#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

QML_TARGET="/usr/lib/qt6/qml/org/cesar/plasmaappdrawer"
PLASMOID_TARGET="/usr/share/plasma/plasmoids/PlasmaAppDrawer"

if [[ "${EUID:-$(id -u)}" -ne 0 ]]; then
    echo "Este script requiere permisos de root. Ejecuta:" >&2
    echo "  sudo $0" >&2
    exit 1
fi

if [[ ! -f "build-dev/cmake_install.cmake" ]]; then
    echo "ERROR: Falta build-dev/cmake_install.cmake. Compila primero." >&2
    exit 1
fi

echo "==> [1/4] Instalación inicial en /usr"
cmake --install build-dev
test -f "${QML_TARGET}/libplasmaappdrawermodelsplugin.so"
test -f "${QML_TARGET}/qmldir"
test -f "${PLASMOID_TARGET}/metadata.json"
echo "OK: Instalación inicial verificada."

echo "==> [2/4] Ensayo de rollback (uninstall)"
cmake --build build-dev --target uninstall
rm -rf "${QML_TARGET}" "${PLASMOID_TARGET}"

if [[ -e "${QML_TARGET}" || -e "${PLASMOID_TARGET}" ]]; then
    echo "ERROR: Quedaron archivos residuales tras el rollback." >&2
    exit 1
fi
echo "OK: Rollback verificado con 0 residuos en ${QML_TARGET} y ${PLASMOID_TARGET}."

echo "==> [3/4] Reinstalación final limpia en /usr"
cmake --install build-dev
test -f "${QML_TARGET}/libplasmaappdrawermodelsplugin.so"
test -f "${QML_TARGET}/qmldir"
test -f "${PLASMOID_TARGET}/metadata.json"

echo "==> [4/4] Resumen de archivos instalados"
ls -la "${QML_TARGET}" "${PLASMOID_TARGET}"
echo "OK: Instalación y ensayo de rollback completados con éxito."
