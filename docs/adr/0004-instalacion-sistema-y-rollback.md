# ADR-0004 · Instalación en `/usr` vía CMake y protocolo de rollback

- **Estado**: Aceptado (2026-12-03)
- **Fecha**: 2026-12-03

## Contexto
`PlasmaAppDrawer` consta de dos artefactos inseparables: el paquete QML del plasmoid (`metadata.json` + `contents/`) y un módulo QML compilado en C++ (`org.cesar.plasmaappdrawer` con `libplasmaappdrawermodelsplugin.so`, `qmldir` y `.qmltypes`). El usuario pidió elegir la ubicación más adecuada entre `/usr` y `~/.local` y documentar un procedimiento de *rollback* probado (`RNF-07`).

## Opciones consideradas
1. **Instalación unificada en `/usr` con CMake (`-DCMAKE_INSTALL_PREFIX=/usr`)**:
   - Verificado en el entorno: `qmake6 -query QT_INSTALL_QML` devuelve `/usr/lib/qt6/qml` y ni la sesión gráfica ni `systemd --user` definen `QML_IMPORT_PATH` apuntando a `~/.local/lib/qt6/qml`.
   - [CMakeLists.txt](../../CMakeLists.txt#L39-L43) ya instala el módulo QML en `${KDE_INSTALL_QMLDIR}/org/cesar/plasmaappdrawer` (`/usr/lib/qt6/qml/org/cesar/plasmaappdrawer`) y el plasmoid en `${KDE_INSTALL_DATADIR}/plasma/plasmoids/PlasmaAppDrawer` (`/usr/share/plasma/plasmoids/PlasmaAppDrawer`), generando `build/install_manifest.txt` y el target `uninstall` de ECM (`ecm_uninstall.cmake`).
   - Pros: funciona de inmediato tanto en `plasmashell` (iniciado por `systemd --user`) como en `plasmawindowed` sin modificar variables de entorno de sesión ni reiniciar servicios para captar `QML_IMPORT_PATH`; *rollback* exacto y determinista mediante `sudo cmake --build build --target uninstall` (o eliminación exacta de las rutas listadas en `build/install_manifest.txt`).
   - Contras: requiere confirmación explícita del usuario y elevación con `sudo` al instalar o desinstalar en `/usr`.
2. **Instalación en `~/.local` (`CMAKE_INSTALL_PREFIX=~/.local`)**:
   - Contras: aunque `kpackagetool6` instala el plasmoid en `~/.local/share/plasma/plasmoids/`, Qt6/Plasma **no** incluye `~/.local/lib/qt6/qml` en la ruta de búsqueda QML por defecto (`env` y `systemctl --user show-environment` verificados sin `QML_IMPORT_PATH`). Obligaría a inyectar archivos en `~/.config/environment.d/` y reiniciar la sesión de Plasma para que `plasmashell` encuentre `org.cesar.plasmaappdrawer`.

## Decisión
Adoptar la **Opción 1**: instalación unificada en `/usr` mediante CMake (`cmake -B build -G Ninja -DCMAKE_INSTALL_PREFIX=/usr -DBUILD_TESTING=ON`) ejecutada únicamente tras aprobación explícita del usuario (`sudo cmake --install build`). El *rollback* oficial se realiza con `sudo cmake --build build --target uninstall` (respaldado por `build/install_manifest.txt`), verificando posteriormente que no queden archivos residuales en `/usr/lib/qt6/qml/org/cesar/plasmaappdrawer` ni `/usr/share/plasma/plasmoids/PlasmaAppDrawer`.

## Consecuencias
- **Positivas**: cero modificación del entorno de sesión del usuario (`environment.d`), resolución inmediata del módulo QML en `plasmashell` y `plasmawindowed`, y desinstalación atómica basada en manifiesto.
- **Negativas / Trade-offs**: exige `sudo` en la puerta de instalación/rollback (Fase 6), siempre bajo confirmación humana previa.
