# ADR-0001 · Arquitectura monolito modular C++20/KF6 + QML nativo Plasma 6

- **Estado**: Aceptado (2026-12-03)
- **Fecha**: 2026-12-03

## Contexto
`PlasmaAppDrawer` requiere cargar categorías `.desktop`, exponer Jump Lists (`KServiceAction`), lanzar aplicaciones y resaltarlos en Dolphin multi-origen, consultar `KRunner`, sincronizarse con `org.kde.plasma.icontasks` y eliminar `Plasma5Support.DataSource` (`bash -c` y `macos-dock-pin`), manteniendo alta velocidad de apertura (`p95 <= 120 ms`) y `>= 80 %` de cobertura de ramas en lógica de negocio.

## Opciones consideradas
1. **Monolito modular con plugin QML C++20 (`org.cesar.plasmaappdrawer`) + núcleo puro testeable + QML nativo Plasma 6**:
   - Extiende el plugin C++ existente (`AppModel`, `RunnersModel`) añadiendo `SystemActions`, `PanelPinController` y clases puras (`CatalogLogic`, `ActionGuard`, `PinScriptLogic`).
   - Pros: acceso directo a APIs KF6 (`KService`, `KIO::highlightInFileManager`, `KRunner`) y `QDBusInterface`; cero `bash -c`; lógica pura testeable con `Qt6::Test`.
   - Contras: requiere compilación CMake e instalación del `.so` del módulo QML en ruta reconocida por Qt6.
2. **Plasmoid QML puro con `org.kde.plasma.private.kicker` + `Plasma5Support.DataSource`**:
   - Evita compilar código nativo.
   - Contras: verificado en `/usr/lib/qt6/qml/org/kde/plasma/private/kicker/kickerplugin.qmltypes` que `ContainmentInterface` no tiene método para desfijar (`removeLauncher`) y `hasLauncher` exige `KService::Ptr`; además `Plasma5Support.DataSource` perpetúa ejecución de shell y bloquea cobertura unitaria C++.

## Decisión
Adoptar la **Opción 1**: monolito modular con plugin QML C++20/KF6 (`org.cesar.plasmaappdrawer`) separado en núcleo de dominio puro y adaptadores Qt/KF6/D-Bus, consumido por un plasmoid QML 100 % nativo de Plasma 6.8+. Se elimina `src/plugin.*` heredado no compilado, `FavoritesModel` y `KF6::I18n` si no queda en uso.

## Consecuencias
- **Positivas**: cumplimiento completo de `RF-01..RF-13` y `RNF-01..RNF-07`, cero dependencias privadas de `kicker` o `Plasma5Support`, y base limpia para tests rápidos en `ctest`.
- **Negativas / Trade-offs**: obliga a instalar el plugin compilado donde `plasmashell` resuelve imports QML (tratado en [ADR-0004](0004-instalacion-sistema-y-rollback.md)).
