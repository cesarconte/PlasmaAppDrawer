# Progress · PlasmaAppDrawer

## Estado actual
- **Fase 0 · Descubrimiento (`docs/intent.md`)**: Aprobada (2026-12-03).
- **Fase 1 · Especificación (`docs/spec.md`)**: Aprobada (2026-12-03).
- **Fase 2 · Arquitectura y ADRs (`docs/architecture.md` + `docs/adr/0001..0005`)**: Aprobada y ADRs `Aceptado` (2026-12-03).
- **Fase 3 · Plan (`docs/plan.md`)**: Aprobada (2026-12-03).
- **Fase 4 · Implementación (`T-01`–`T-08`)**: **Completada**.
- **Fase 5 · Verificación y revisión (`T-09`)**: **Aprobada** (2026-12-03, commit `6765a37`).
- **Fase 6 · Entrega y operación (`T-10`)**: **Completada** (instalación en `/usr`, ensayo de rollback sin residuos, corrección `47ca5be` de apertura en panel y confirmación en vivo del usuario en `plasmashell 6.8.3`).
- **Fase 7 · Retrospectiva (`T-10`)**: **Completada** (2026-12-03: creada [retrospective.md](retrospective.md), actualizadas lecciones en [AGENTS.md](../AGENTS.md) y cerrado checklist en [runbook.md](runbook.md)).

## Registro de sesiones
- **2026-12-03**:
  - Fase 5 aprobada por el usuario.
  - Compilado `build-dev` en `RelWithDebInfo` (`9/9` tests en `0.39 s`) y verificado target `uninstall`.
  - Creados `docs/runbook.md` y `scripts/install-and-verify-rollback.sh` para ejecutar instalación, ensayo de rollback y reinstalación limpia con contraseña interactiva de `sudo`.
  - Corregido el comportamiento de apertura en panel (`preferredRepresentation: fullRepresentation`, `activationTogglesExpanded: false`, posicionamiento previo al mostrado y antirrebote Wayland en [main.qml](contents/ui/main.qml), [CompactRepresentation.qml](contents/ui/CompactRepresentation.qml) y [MenuRepresentation.qml](contents/ui/MenuRepresentation.qml)) con nuevo test TDD [test_qml_contracts.cpp](tests/test_qml_contracts.cpp) (`10/10` tests en verde, `./scripts/check.sh --strict` en verde y smoke test limpio en `plasmawindowed`).
  - Reinstalación confirmada por el usuario y validación en vivo exitosa («Ahora ya se abre el menú»).
  - Cierre de Fase 6 y Fase 7: redactada `docs/retrospective.md`, incorporadas 4 reglas de aprendizaje Plasma 6.8 en `AGENTS.md` y cerrado el checklist de release `v0.2`.
  - Ejecutados `BL-01` (eliminado `kpac`) y `BL-02` (retirado `build/` del seguimiento de Git y añadido a `.gitignore`). Cierre de rama en pausa (`BL-03`) tras reportar el usuario pérdida de lanzadores e incidencias al fijar iconos en `org.kde.plasma.icontasks` del panel inferior.
  - Corregido `BL-03` en [pinscriptlogic.cpp](src/pinscriptlogic.cpp) con test TDD `QJSEngine` en [test_pin_script_logic.cpp](tests/test_pin_script_logic.cpp): reemplazado `next.join(",")` por array JS + `reloadConfig()` y autorrecuperación de entradas previamente colapsadas. Validado en vivo por el usuario (`BL-03` cerrado).
  - Aplicados 8 ajustes de diseño y contraste en QML (`MenuRepresentation`, `MainView`, `AppsCategorized`, `CategoryCard`, `AppGridViewDelegate`, `CompactRepresentation`, `SearchList`) con contrato TDD en [test_qml_contracts.cpp](tests/test_qml_contracts.cpp). Pendiente reinstalación final de esta mejora visual.
  - Creada la guía permanente de uso del buscador KRunner en [guia-buscador.md](docs/guia-buscador.md) con todos los complementos activos y atajos del cajón.
  - Cierre de rama: fusionada `feat/plasma6-native-adaptation` en `master` mediante fast-forward y eliminada la rama de trabajo local.
- **2026-12-14**:
  - Corregido el sombreado hover del 4.º cuadrante vacío en tarjetas con 1–3 aplicaciones (`slot3Loader` en `contents/ui/CategoryCard.qml:155-163`), devolviendo `emptySlotComponent` cuando `totalCount < 4`, `appSlotComponent` cuando `totalCount === 4` y `miniFolderComponent` cuando `totalCount > 4`.
  - Añadido test de contrato `categoryCardEmptySlotsStayNonInteractive` con `QJSEngine` en `tests/test_qml_contracts.cpp` (rojo antes del cambio, verde tras el parche) y enlazado `Qt6::Qml` en `tests/CMakeLists.txt`.
  - Verificación `./scripts/check.sh --strict` en verde (`10/10` tests, `qmllint`, `clang-tidy` y comprobación de patrones prohibidos). Reinstalado en `/usr`, retirada la copia local obsoleta en `~/.local/share/plasma/plasmoids/PlasmaAppDrawer`, reiniciado `plasmashell` y validado en vivo por el usuario.
