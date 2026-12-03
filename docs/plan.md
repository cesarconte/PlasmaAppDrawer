# Plan de Implementación · PlasmaAppDrawer

## 1. Estrategia de ejecución y flujo de trabajo
- **Rama y commits**: Trabajar en la rama dedicada `feat/plasma6-native-adaptation` mediante *Conventional Commits* atómicos (un commit por tarea cerrada, orientativo `< 300` líneas de código productivo por slice; en tareas de borrado/limpieza de huérfanos o UI el diff neto se mantiene acotado al alcance).
- **Ciclo por tarea (Fase 4)**: Explorar en solo lectura → presentar/confirmar plan corto (`≤ 7` pasos) → TDD en lógica C++ (rojo → verde → refactor) → verificación local (`ctest`, `qmllint`, `clang-tidy`) → commit atómico → actualizar `docs/progress.md`.
- **Reglas de paralelización**:
  - Solo se paralelizan tareas sin archivos compartidos (aisladas por módulo C++/QML o worktree).
  - Las altas/bajas de fuentes en `CMakeLists.txt` se integran de forma ordenada en el orquestador tras cerrar las tareas paralelas del bloque C++.

---

## 2. Grafo de dependencias y paralelización

```mermaid
flowchart LR
    T01["T-01: Walking Skeleton + CI"] --> T02["T-02: CatalogLogic + AppModel (Paralelo)"]
    T01 --> T03["T-03: ActionGuard + SystemActions + Runners (Paralelo)"]
    T01 --> T04["T-04: PinScriptLogic + PanelPinController (Paralelo)"]
    T01 --> T05["T-05: Limpieza huerfanos + Config es_ES (Paralelo)"]
    T02 --> T06["T-06: Shell Plasmoid + Icono + Menu + Esc"]
    T03 --> T06
    T04 --> T06
    T05 --> T06
    T06 --> T07["T-07: Biblioteca Categorias + Teclado (Paralelo)"]
    T06 --> T08["T-08: Buscador KRunner + Acciones fila (Paralelo)"]
    T07 --> T09["T-09: Fase 5 Verificacion + Revisor + plasmawindowed"]
    T08 --> T09
    T09 --> T10["T-10: Fases 6 y 7 Instalacion + Rollback + Retro"]
```

---

## 3. Descomposición en tareas verticales (`T-01` a `T-10`)

### T-01 · Walking Skeleton, CI y preparación del entorno
- **Objetivo**: Dejar operativa la base reproducible de compilación, tests `Qt6::Test`, lint estático y CI antes de implementar cambios funcionales.
- **Alcance / Archivos**:
  - Crear rama `feat/plasma6-native-adaptation`.
  - Actualizar estado de `docs/adr/0001..0005` a `Aceptado` y completar comandos en `AGENTS.md` (según ADR-0004 y ADR-0005).
  - Crear `.gitignore` (`build/`, `build-cov/`, artefactos temporales).
  - Habilitar `BUILD_TESTING`, `CMAKE_EXPORT_COMPILE_COMMANDS ON` y `tests/test_smoke.cpp` (`Qt6::Test`) en `CMakeLists.txt`.
  - Añadir `.github/workflows/ci.yml` y `scripts/check.sh` (build + `ctest` + `qmllint` + `clang-tidy` + comprobación de patrones prohibidos).
- **Dependencias**: Ninguna (primera tarea tras aprobar Fase 3).
- **Paralelizable**: No.
- **RF / RNF cubiertos**: `RNF-03`, `RNF-05`, `RNF-07`.
- **Criterio de hecho**: `cmake -B build -G Ninja -DBUILD_TESTING=ON && cmake --build build` compila limpio, `ctest --test-dir build --output-on-failure` pasa `test_smoke` en verde, y `ci.yml` + `scripts/check.sh` validan el flujo completo.

### T-02 · Núcleo de catálogo C++ (`CatalogLogic`) + `AppModel`/`AppsModel` + Jump Lists (TDD)
- **Objetivo**: Extraer la lógica pura de catálogo, corregir el filtrado/aplanado de `KServiceGroup`, exponer Jump Lists reales y eliminar `FavoritesModel` y recargas redundantes.
- **Alcance / Archivos**: `src/cataloglogic.{h,cpp}`, `src/appmodel.{h,cpp}`, `tests/test_catalog_logic.cpp`, `tests/test_appmodel_lifecycle.cpp`, registro en `CMakeLists.txt`.
- **Dependencias**: `T-01`.
- **Paralelizable**: Sí (con `T-03`, `T-04` y `T-05`, integrando `CMakeLists.txt` de forma secuencial).
- **RF / RNF cubiertos**: `RF-04`, `RF-05`, `RF-10`, `RF-13` (C++), `RNF-01`, `RNF-02`, `RNF-05`.
- **Criterio de hecho**: Tests escritos antes que el código (`test_catalog_logic`, `test_appmodel_lifecycle`) en verde; aplanado recursivo, deduplicación intra-categoría, `showInCurrentDesktop()`, `HasActionListRole`/`ActionListRole` con `KServiceAction`, `0` referencias a `FavoritesModel`, `clang-tidy` limpio y cobertura de ramas en `CatalogLogic` `>= 80 %` con `gcov -b`.

### T-03 · `ActionGuard`, `SystemActions` y `RunnersModel` adaptado (TDD)
- **Objetivo**: Eliminar la ejecución de comandos por shell, clasificar resultados KRunner (`isApplication`), soportar acciones `.desktop` y KRunner en búsqueda y abrir archivos/editor de menú nativamente.
- **Alcance / Archivos**: `src/actionguard.{h,cpp}`, `src/systemactions.{h,cpp}`, `src/runnersmodel.{h,cpp}`, `tests/test_action_guard.cpp`, `tests/test_system_actions.cpp`, registro en `CMakeLists.txt`.
- **Dependencias**: `T-01`.
- **Paralelizable**: Sí (con `T-02`, `T-04` y `T-05`).
- **RF / RNF cubiertos**: `RF-06`, `RF-07`, `RF-08`, `RF-10`, `RF-11`, `RNF-02`, `RNF-03`, `RNF-05`.
- **Criterio de hecho**: Tests primero (`test_action_guard`, `test_system_actions`) en verde; clasificación `QueryMatch -> KService`, `showInFileManager` vía `KIO::highlightInFileManager`, `openMenuEditor` vía `QProcess::startDetached` (`kmenuedit`), `0` `bash -c`, `clang-tidy` limpio y cobertura de ramas en `ActionGuard` `>= 80 %`.

### T-04 · `PinScriptLogic` y `PanelPinController` D-Bus `icontasks`/`taskmanager` (TDD)
- **Objetivo**: Reemplazar `macos-dock-pin` por integración nativa en tiempo real con `org.kde.plasma.icontasks` y `org.kde.plasma.taskmanager` vía D-Bus `evaluateScript`.
- **Alcance / Archivos**: `src/pinscriptlogic.{h,cpp}`, `src/panelpincontroller.{h,cpp}`, `tests/test_pin_script_logic.cpp`, `tests/test_panel_pin_controller.cpp`, registro en `CMakeLists.txt`.
- **Dependencias**: `T-01`.
- **Paralelizable**: Sí (con `T-02`, `T-03` y `T-05`).
- **RF / RNF cubiertos**: `RF-09`, `RNF-02`, `RNF-03`, `RNF-05`.
- **Criterio de hecho**: Tests primero (`test_pin_script_logic`, `test_panel_pin_controller` con transporte en memoria simulando 0, 1 y >1 paneles + entradas maliciosas) en verde; `0` concatenación cruda de IDs (JSON estricto + lista blanca), `clang-tidy` limpio y cobertura de ramas en `PinScriptLogic` `>= 80 %`.

### T-05 · Limpieza de huérfanos, metadatos `es_ES` y configuración nativa (`ConfigGeneral.qml` + `main.xml`)
- **Objetivo**: Eliminar todo código, UI, SVG e i18n sobrantes y migrar los metadatos y el diálogo de configuración a Plasma 6 nativo en español de España.
- **Alcance / Archivos**:
  - Borrar `AllAppsList.qml`, `AppCategorySwitcher.qml`, `CategoryPill.qml`, `AppGridView.qml`, `AppListView.qml`, `AppListViewDelegate.qml`, `Highlight.qml`, `Scrollbar.qml`, `MenuButton.qml`, `contents/ui/js/colorType.js`, `contents/ui/icons/` no referenciados, `src/plugin.*`, `translate/`, `contents/locale/`.
  - Actualizar `metadata.json` (`es_ES`, icono `applications-all-symbolic`, `X-Plasma-Provides`) y retirar `KF6::I18n` de `CMakeLists.txt`.
  - Reescribir `contents/config/main.xml` y `contents/ui/ConfigGeneral.qml` (sin `CachyOS.UI`, sin `KeySequenceItem` duplicado, sin claves muertas).
- **Dependencias**: `T-01`.
- **Paralelizable**: Sí (con `T-02`, `T-03` y `T-04`, integrando `CMakeLists.txt` de forma secuencial).
- **RF / RNF cubiertos**: `RF-01`, `RF-03`, `RF-12`, `RF-13`, `RNF-04`, `RNF-05`, `RNF-06`.
- **Criterio de hecho**: `0` archivos huérfanos ni claves de traducción ajenas a `es_ES`; `/usr/lib/qt6/bin/qmllint contents/ui/ConfigGeneral.qml` con `0` errores; `cmake --build build` + `ctest` en verde.

### T-06 · Shell del plasmoid, icono en panel, menú contextual inline y máquina de estados `Esc`
- **Objetivo**: Integrar el ciclo de vida del applet, hacer visible y clicable el icono del panel (`applications-all-symbolic`), habilitar activación `Meta`, eliminar `Plasma5Support`/`macos-dock-pin` y construir el menú contextual inline en Plasma 6 nativo.
- **Alcance / Archivos**: `contents/ui/main.qml`, `contents/ui/CompactRepresentation.qml`, `contents/ui/MenuRepresentation.qml`, `contents/ui/ActionMenu.qml`, `contents/code/tools.js`.
- **Dependencias**: `T-02`, `T-03`, `T-04`, `T-05`.
- **Paralelizable**: No.
- **RF / RNF cubiertos**: `RF-01`, `RF-02`, `RF-03`, `RF-05`, `RF-08`, `RF-09`, `RF-10`, `RF-11`, `RNF-01`, `RNF-02`, `RNF-03`, `RNF-04`, `RNF-06`.
- **Criterio de hecho**: `0` referencias a `CachyOS.UI`, `Plasma5Support`, `macos-dock-pin`, `bash -c`, `i18n(` ni `"F4"` forzado; `CompactRepresentation` visible con `ToolTip`/`Accessible.name`; precedencia exacta de `Esc` y menú contextual inline adaptado con navegación teclado; `qmllint` con `0` errores sobre estos QML.

### T-07 · Biblioteca por categorías nativa y navegación completa por teclado
- **Objetivo**: Migrar la vista de tarjetas de categorías y vista expandida a `Kirigami.Theme` / `PlasmaComponents 3`, corregir bugs heredados de delegados y completar navegación por teclado.
- **Alcance / Archivos**: `contents/ui/MainView.qml`, `contents/ui/AppsCategorized.qml`, `contents/ui/CategoryCard.qml`, `contents/ui/AppGridViewDelegate.qml`.
- **Dependencias**: `T-06`.
- **Paralelizable**: Sí (con `T-08`, salvo coordinación mínima de propiedades expuestas por `MainView.qml`).
- **RF / RNF cubiertos**: `RF-01`, `RF-04`, `RF-05`, `RF-08`, `RF-10`, `RNF-04`, `RNF-05`, `RNF-06`.
- **Criterio de hecho**: Cuadrícula fluida 2 columnas (mín. 160 px), tarjetas 2×2 + mini-carpeta `+N`, vista expandida con botón «Biblioteca», precedencia de badges (`SmartLauncherCount > !`), `0` referencias a `"Inicio y apagado"` ni `Cachy*`, navegación `Tab`/flechas/`Enter`/`Menu`/`Shift+F10` funcional y `qmllint` limpio.

### T-08 · Buscador KRunner nativo con debounce y acciones rápidas en fila
- **Objetivo**: Migrar la barra y lista de resultados de búsqueda a `PlasmaExtras.SearchField` y `Kirigami.Theme`, con debounce `60 ms`, acciones secundarias KRunner visibles en fila y menú contextual adaptado.
- **Alcance / Archivos**: `contents/ui/SearchBar.qml`, `contents/ui/SearchList.qml`.
- **Dependencias**: `T-06`.
- **Paralelizable**: Sí (con `T-07`).
- **RF / RNF cubiertos**: `RF-01`, `RF-06`, `RF-07`, `RF-08`, `RNF-01`, `RNF-02`, `RNF-04`, `RNF-05`, `RNF-06`.
- **Criterio de hecho**: Debounce `60 ms` sin timers activos en reposo, hasta 3 botones accesibles de `KRunner::Action` en fila (con `ToolTip` + `Accessible.name`), estado vacío «Sin resultados para esta búsqueda», retorno a la vista previa al limpiar/`Esc`, `qmllint` limpio y `ctest` en verde.

### T-09 · Fase 5: Verificación integral, cobertura, revisión independiente y `plasmawindowed`
- **Objetivo**: Ejecutar todas las puertas automáticas y de revisión independiente previas a la instalación en `/usr`.
- **Alcance / Archivos**: Sin cambios funcionales (solo correcciones si la revisión detecta hallazgos); generación de informe de verificación.
- **Dependencias**: `T-07`, `T-08`.
- **Paralelizable**: No.
- **RF / RNF cubiertos**: `RF-01..RF-13`, `RNF-01..RNF-06`.
- **Criterio de hecho**:
  - `ctest` al 100 % en verde (`< 5 s`), cobertura de ramas C++ `>= 80 %` con `gcov -b`.
  - `/usr/lib/qt6/bin/qmllint contents/ui/*.qml` y `clang-tidy -p build src/*.cpp` con `0` errores.
  - Búsqueda de `0` coincidencias prohibidas (`CachyOS.UI`, `macos-dock`, `Plasma5Support`, `bash -c`, `i18n(`).
  - Subagente revisor independiente (solo diff + `docs/spec.md`) sin hallazgos bloqueantes/importantes abiertos.
  - Prueba aislada en `/usr/bin/plasmawindowed` verificando Brisa claro/oscuro, teclado y ocultación de fijar con `0` instancias de `icontasks`.

### T-10 · Fases 6 y 7: Instalación en `/usr`, verificación en `plasmashell`, rollback, runbook y retrospectiva
- **Objetivo**: Instalar el producto en el sistema tras confirmación explícita del usuario, validar en sesión real `plasmashell 6.8.3` (incluyendo latencias y `Meta`/`icontasks`), ensayar *rollback*, entregar runbook y cerrar retrospectiva.
- **Alcance / Archivos**: Instalación en `/usr` (requiere confirmación para `sudo`), creación de `docs/runbook.md` y `docs/retrospective.md`, actualización final de `docs/progress.md` y poda final de `AGENTS.md`.
- **Dependencias**: `T-09`.
- **Paralelizable**: No.
- **RF / RNF cubiertos**: `RNF-01`, `RNF-07`, validación E2E de `RF-01..RF-13`.
- **Criterio de hecho**:
  - Instalación limpia (`sudo cmake --install build`) tras aprobación del usuario.
  - Medición de 10 aperturas y búsquedas en sesión local (`QElapsedTimer`) verificando apertura `p95 <= 120 ms` y render `<= 50 ms`, más pruebas de icono, `Meta`, `icontasks`, Dolphin y `kmenuedit`.
  - *Rollback* ensayado (`sudo cmake --build build --target uninstall` → `0` residuos en `/usr/lib/qt6/qml/org/cesar/plasmaappdrawer` y `/usr/share/plasma/plasmoids/PlasmaAppDrawer`) y reinstalación final operativa.
  - `docs/runbook.md` y `docs/retrospective.md` completados y aprobados.

---

## 4. Matriz de trazabilidad completa (`spec.md` → `plan.md`)

| Requisito | Tareas que lo implementan / verifican |
|---|---|
| `RF-01` (Sin `CachyOS.UI`, tema nativo Plasma 6) | `T-05`, `T-06`, `T-07`, `T-08`, `T-09`, `T-10` |
| `RF-02` (Icono visible, posición, clic/fuera/`Esc`) | `T-06`, `T-09`, `T-10` |
| `RF-03` (Tecla `Meta` sin forzar `F4`) | `T-05`, `T-06`, `T-09`, `T-10` |
| `RF-04` (Categorías, aplanado, 2×2 + `+N`, teclado) | `T-02`, `T-07`, `T-09`, `T-10` |
| `RF-05` (Lanzamiento KIO, `KSycoca`, indicadores/badges) | `T-02`, `T-06`, `T-07`, `T-09`, `T-10` |
| `RF-06` (Buscador KRunner, teclado, estado vacío) | `T-03`, `T-08`, `T-09`, `T-10` |
| `RF-07` (Acciones secundarias KRunner en fila y menú) | `T-03`, `T-08`, `T-09`, `T-10` |
| `RF-08` (Menú contextual inline adaptado por tipo) | `T-03`, `T-06`, `T-07`, `T-08`, `T-09`, `T-10` |
| `RF-09` (Fijar/desfijar nativo en `icontasks`/`taskmanager`) | `T-04`, `T-06`, `T-09`, `T-10` |
| `RF-10` (Jump Lists `.desktop`) | `T-02`, `T-03`, `T-06`, `T-07`, `T-10` |
| `RF-11` (Mostrar en gestor de archivos multi-origen seguro) | `T-03`, `T-06`, `T-09`, `T-10` |
| `RF-12` (Configuración limpia `es_ES`) | `T-05`, `T-09`, `T-10` |
| `RF-13` (Eliminación huérfanos e i18n sobrante) | `T-02`, `T-05`, `T-09` |
| `RNF-01` (Latencia `p95 <= 120 ms`, debounce `50-80 ms`) | `T-02`, `T-06`, `T-08`, `T-09`, `T-10` |
| `RNF-02` (Economía recursos, 0 timers/subprocesos idle) | `T-02`, `T-03`, `T-04`, `T-06`, `T-08`, `T-09` |
| `RNF-03` (Seguridad, 0 `bash -c`, validación JSON/rutas) | `T-01`, `T-03`, `T-04`, `T-06`, `T-09` |
| `RNF-04` (WCAG 2.2 AA Brisa claro/oscuro, teclado, a11y) | `T-05`, `T-06`, `T-07`, `T-08`, `T-09`, `T-10` |
| `RNF-05` (C++20, `qmllint`, `clang-tidy`, `ctest`, `>= 80%`) | `T-01`, `T-02`, `T-03`, `T-04`, `T-05`, `T-07`, `T-08`, `T-09` |
| `RNF-06` (100 % español de España `es_ES`) | `T-05`, `T-06`, `T-07`, `T-08`, `T-09` |
| `RNF-07` (Instalación `/usr` reproducible y rollback) | `T-01`, `T-10` |
