# Runbook de Operación y Entrega · PlasmaAppDrawer (`v0.2`)

## 1. Requisitos del sistema
- **SO / Entorno**: CachyOS / Arch Linux con KDE Plasma 6.8+ (Wayland o X11).
- **Dependencias de compilación y ejecución**: `cmake`, `ninja`, `extra-cmake-modules`, `qt6-base`, `qt6-declarative`, `kconfig`, `kcoreaddons`, `kio`, `kservice`, `krunner`, `kirigami`.
- **Opcional en sistema**: `dolphin` (mostrar en el gestor de archivos) y `kmenuedit` (editar aplicaciones).

## 2. Compilación y verificación local reproducible
```bash
./scripts/check.sh --strict
```
Para compilar la versión optimizada con símbolos de depuración lista para instalar en `/usr`:
```bash
cmake -B build-dev -G Ninja -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_BUILD_TYPE=RelWithDebInfo -DBUILD_TESTING=ON
cmake --build build-dev
ctest --test-dir build-dev --output-on-failure
```

## 3. Instalación en `/usr` y ensayo de rollback
La instalación escribe únicamente en dos directorios del sistema (verificado en `build-dev/cmake_install.cmake`):
- Módulo QML C++: `/usr/lib/qt6/qml/org/cesar/plasmaappdrawer/` (`libplasmaappdrawermodelsplugin.so`, `qmldir`, `plasmaappdrawermodelsplugin.qmltypes`)
- Paquete Plasmoid: `/usr/share/plasma/plasmoids/PlasmaAppDrawer/` (`metadata.json` y `contents/`)

Para ejecutar en un paso la **instalación → ensayo de rollback completo (0 residuos) → reinstalación limpia**:
```bash
cd /home/cesar/Proyectos/PlasmaAppDrawer && sudo ./scripts/install-and-verify-rollback.sh
```

## 4. Añadir el widget al panel inferior y activar la tecla `Meta`
1. Haz clic derecho sobre el panel inferior de Plasma → **Mostrar configuración del panel**.
2. Pulsa **Añadir elementos gráficos…** y busca **App Drawer**.
3. Arrástralo al panel inferior (por ejemplo junto a `org.kde.plasma.icontasks`).
4. **Tecla `Meta`**: Plasma asigna `Meta` al lanzador principal (`org.kde.plasma.launchermenu`). Para que `Meta` abra **App Drawer**, retira el lanzador previo (`org.kde.plasma.kicker`) del panel (o configura un atajo adicional en clic derecho sobre App Drawer → **Configurar App Drawer…** → **Atajos de teclado**).

## 5. Verificación operativa y observabilidad (`RNF-01`)
- **Prueba aislada ya instalado**:
  ```bash
  QT_LOGGING_RULES="org.cesar.plasmaappdrawer.debug=true" /usr/bin/plasmawindowed PlasmaAppDrawer
  ```
- **Medición de latencia en sesión `plasmashell` (10 aperturas/búsquedas)**:
  1. Abrir consola y observar logs de diagnóstico:
     ```bash
     QT_LOGGING_RULES="org.cesar.plasmaappdrawer.debug=true" journalctl --user -u plasma-plasmashell -f | grep "org.cesar.plasmaappdrawer"
     ```
  2. Abrir/cerrar el Drawer 10 veces y realizar búsquedas; verificar `Métrica drawer_open : <= 120 ms` y `Métrica search_render : <= 50 ms`.

## 6. Desinstalación / Rollback de emergencia
```bash
sudo cmake --build /home/cesar/Proyectos/PlasmaAppDrawer/build-dev --target uninstall
```
Y comprobar que no quedan residuos:
```bash
ls -la /usr/lib/qt6/qml/org/cesar/plasmaappdrawer /usr/share/plasma/plasmoids/PlasmaAppDrawer 2>&1 || true
```

## 7. Checklist de release (`v0.2`)
- [x] Suite completa (`ctest` 10/10, incluido `test_qml_contracts`) y checks estáticos (`./scripts/check.sh --strict`) en verde.
- [x] Cobertura de ramas `>= 80 %` en los 3 módulos de dominio (`gcov -b`).
- [x] Revisión independiente (`81bda791`) superada y hallazgos corregidos (`6765a37`).
- [x] Versión `0.2` alineada en `CMakeLists.txt` y `metadata.json`.
- [x] Ejecución interactiva de `sudo ./scripts/install-and-verify-rollback.sh`, reinstalación con `47ca5be` y validación en vivo en `plasmashell` confirmada por el usuario.
