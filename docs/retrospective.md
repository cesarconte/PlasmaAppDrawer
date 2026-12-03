# Retrospectiva · PlasmaAppDrawer (`v0.2`)

## 1. Resumen de entrega
- **Objetivo**: Adaptar y validar **PlasmaAppDrawer** de forma nativa para **KDE Plasma 6.8.3** (CachyOS Linux, Wayland, solo `es_ES`), eliminando todas las dependencias huérfanas (`CachyOS.UI`, `macos-dock-pin`, `Plasma5Support`, `KF6::I18n`), manteniendo el cajón categorizado (`2×2` + cuadrícula expandida) y la búsqueda KRunner, añadiendo anclaje nativo en panel (`org.kde.plasma.icontasks` / `taskmanager`), Jump Lists y apertura desde icono de panel y tecla `Meta`.
- **Rama**: `feat/plasma6-native-adaptation` (`14` commits técnicos y documentales previos al cierre de Fase 7).
- **Limpieza**: `39` archivos huérfanos eliminados (`translate/`, `contents/locale/`, `src/plugin.*`, componentes QML/SVG sin uso); `102` archivos modificados respecto a `master` (`813a5fa`).

## 2. Métricas verificadas
- **Suite de pruebas (`ctest`)**: `10/10` tests en verde (`~0.41 s` en `RelWithDebInfo`; `0.42 s` vía `./scripts/check.sh --strict`), incluyendo `appstreamtest`, `test_smoke`, `test_catalog_logic`, `test_appmodel_lifecycle`, `test_action_guard`, `test_system_actions`, `test_pin_script_logic`, `test_panel_pin_controller`, `test_runners_model` y `test_qml_contracts`.
- **Cobertura de ramas (`gcov -b` en Fase 5)**:
  - `src/cataloglogic.cpp`: `86.36 %`
  - `src/actionguard.cpp`: `83.78 %`
  - `src/pinscriptlogic.cpp`: `82.76 %`
- **Análisis estático (`./scripts/check.sh --strict`)**: código de salida `0` (`qmllint` limpio sobre `contents/ui/*.qml`, `clang-tidy` sin errores/advertencias en fuentes propias, `0` patrones prohibidos).
- **Revisión independiente (subagentes)**:
  - Fase 1 (`d56257c3`): `12` ajustes de especificación incorporados antes de diseñar/programar.
  - Fase 5 (`81bda791`): `0` bloqueantes, `5` importantes y `3` menores — todos corregidos y verificados en el commit `6765a37`.
- **Entrega en sistema**: instalación limpia en `/usr`, ensayo de rollback sin residuos (`scripts/install-and-verify-rollback.sh`) y validación interactiva real en `plasmashell 6.8.3` Wayland tras la corrección `47ca5be`.

## 3. Qué funcionó bien
1. **Separación núcleo puro / adaptadores (`CatalogLogic`, `ActionGuard`, `PinScriptLogic`)**: permitió cubrir la lógica de negocio con tests unitarios rápidos y deterministas sin depender de un servidor D-Bus ni de una sesión gráfica viva.
2. **Verificación previa frente a `.qmltypes` y cabeceras del sistema (`/usr/include/Plasma*`, `/usr/lib/qt6/qml/**/*.qmltypes`)**: evitó suposiciones erróneas sobre APIs cambiadas entre Plasma 5 y Plasma 6.8.
3. **Flujo por fases con puertas humanas y subagente revisor**: la revisión independiente de Fase 5 detectó riesgos reales (reinicio seguro de `expandedCategoryModel`, sincronía de `tasksRevision` y contraste WCAG) antes de instalar.
4. **Disciplina TDD ante el bug en panel**: reproducir primero el contrato en rojo en `tests/test_qml_contracts.cpp` garantizó que la corrección de `PlasmoidItem` quede protegida frente a futuras regresiones.

## 4. Incidencias encontradas y causas raíz
| Incidencia | Causa raíz | Solución aplicada |
| --- | --- | --- |
| Roles/propiedades QML inexistentes en Plasma 6.8 (`SmartLauncherCount`, `Kirigami.Theme.separatorColor`) | Cambios de API entre versiones de Plasma/Kirigami no reflejados en el código heredado | Sustitución por `IsDemandingAttention` / `ChildCount > 1` y `Kirigami.ColorUtils.linearInterpolation` con `frameContrast`; actualización de `docs/spec.md` (`RF-05`) |
| `panel.location` devolvía cadenas (`"bottom"`, `"top"`) en `evaluateScript` | El entorno PlasmaShell 6.8 expone `panel.location` como nombre de ubicación y no como enum numérico | Mapeo bidireccional entero/cadena en `PinScriptLogic` (`0dcf29c`) + tests unitarios |
| `clang-tidy` fallaba con `-mno-direct-extern-access` | Flag inyectado por el toolchain GCC 16 / Qt6 en `compile_commands.json` | Saneado automático a `build-dev/.tidy/compile_commands.json` dentro de `scripts/check.sh` (`a334e70`) |
| Al hacer clic en el panel o pulsar `Meta`, Plasma mostraba otro icono compacto en un popup (`AppletPopup`) | `contents/ui/main.qml` fijaba `compactRepresentation: null` y `fullRepresentation: compactRepComponent` sin `preferredRepresentation: fullRepresentation` ni `activationTogglesExpanded: false` | Declaración explícita de `preferredRepresentation: fullRepresentation`, `activationTogglesExpanded: false`, `onWindowDeactivated` + antirrebote Wayland y posicionamiento previo al mostrado (`47ca5be`) |
| `sudo` sin TTY no permitía automatizar la instalación desde el agente | Política de autenticación interactiva del sistema | Creación de `scripts/install-and-verify-rollback.sh` auditable y ejecución asistida por el humano |

## 5. Mejoras incorporadas al sistema de trabajo
- Añadida la sección `# LECCIONES PLASMA 6.8` en [AGENTS.md](../AGENTS.md) para obligar a verificar `.qmltypes`/cabeceras, configurar `preferredRepresentation` + `activationTogglesExpanded: false` en plasmoides con `PlasmaCore.Dialog` propio, tratar `panel.location` como cadena en `evaluateScript` y exigir prueba real en panel de `plasmashell`.
- Incorporado [test_qml_contracts.cpp](../tests/test_qml_contracts.cpp) en `ctest` y `./scripts/check.sh --strict`.

## 6. Pendientes fuera de alcance (`docs/backlog.md`)
- **BL-01**: Decisión del usuario sobre conservar o eliminar el script raíz `/home/cesar/Proyectos/PlasmaAppDrawer/kpac`.
- **BL-02**: Decisión del usuario sobre limpiar o retirar del seguimiento de Git el directorio heredado `build/`.
- **Cierre de rama**: Fusión (`merge`) de `feat/plasma6-native-adaptation` en `master` cuando el usuario lo apruebe.
