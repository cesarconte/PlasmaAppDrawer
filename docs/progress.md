# Progress · PlasmaAppDrawer

## Estado actual
- **Fase 0 · Descubrimiento (`docs/intent.md`)**: Aprobada (2026-12-03).
- **Fase 1 · Especificación (`docs/spec.md`)**: Aprobada (2026-12-03).
- **Fase 2 · Arquitectura y ADRs (`docs/architecture.md` + `docs/adr/0001..0005`)**: Aprobada y ADRs `Aceptado` (2026-12-03).
- **Fase 3 · Plan (`docs/plan.md`)**: Aprobada (2026-12-03).
- **Fase 4 · Implementación (`T-01`–`T-08`)**: **Completada**.
- **Fase 5 · Verificación y revisión (`T-09`)**: **Aprobada** (2026-12-03, commit `6765a37`).
- **Fase 6 · Entrega y operación (`T-10`)**: En curso (instalación y rollback verificados por el usuario; corregido fallo en vivo donde el clic/Meta abría el popup compacto por defecto de Plasma en lugar de `MenuRepresentation`, pendiente reinstalación y confirmación en vivo para cerrar Fase 6).
- **Fase 7 · Retrospectiva (`T-10`)**: Pendiente tras verificar la corrección en vivo en Plasma.

## Registro de sesiones
- **2026-12-03**:
  - Fase 5 aprobada por el usuario.
  - Compilado `build-dev` en `RelWithDebInfo` (`9/9` tests en `0.39 s`) y verificado target `uninstall`.
  - Creados `docs/runbook.md` y `scripts/install-and-verify-rollback.sh` para ejecutar instalación, ensayo de rollback y reinstalación limpia con contraseña interactiva de `sudo`.
  - Corregido el comportamiento de apertura en panel (`preferredRepresentation: fullRepresentation`, `activationTogglesExpanded: false`, posicionamiento previo al mostrado y antirrebote Wayland en [main.qml](contents/ui/main.qml), [CompactRepresentation.qml](contents/ui/CompactRepresentation.qml) y [MenuRepresentation.qml](contents/ui/MenuRepresentation.qml)) con nuevo test TDD [test_qml_contracts.cpp](tests/test_qml_contracts.cpp) (`10/10` tests en verde, `./scripts/check.sh --strict` en verde y smoke test limpio en `plasmawindowed`).
