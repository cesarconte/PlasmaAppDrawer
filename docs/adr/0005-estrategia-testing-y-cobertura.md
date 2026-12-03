# ADR-0005 · Estrategia de testing TDD, cobertura de ramas y verificación en Plasma

- **Estado**: Aceptado (2026-12-03)
- **Fecha**: 2026-12-03

## Contexto
La especificación exige TDD («rojo → verde → refactor»), suite `ctest` determinista en `< 5 s`, cobertura de ramas en lógica de negocio C++ `>= 80 %`, `0` errores de `/usr/lib/qt6/bin/qmllint` y `clang-tidy`, además de verificación de latencia (`RNF-01`) y UX en Brisa claro/oscuro (`RNF-04`, `RNF-05`). Verificado en el sistema que están disponibles `Qt6Test`, `ctest`, `gcov`, `/usr/lib/qt6/bin/qmllint` y `clang-tidy` (no están instalados `lcov` ni `gcovr`).

## Opciones consideradas
1. **Tests unitarios con `Qt6::Test` (`ctest`) sobre núcleo puro + adaptadores con dobles + cobertura con `gcov -b` + lint nativo + verificación guiada en `plasmawindowed`/`plasmashell`**:
   - Separa las reglas de catálogo (`CatalogLogic`), seguridad/clasificación (`ActionGuard`) y generación JSON (`PinScriptLogic`) en fuentes C++ sin I/O externo, permitiendo probar casos límite (subgrupos anidados, `NoDisplay`, comillas en rutas, 0/>1 paneles) de forma determinista y sin depender de un servidor gráfico ni de `plasmashell` en ejecución.
   - Usa un build separado de cobertura (`build-cov` con `-DCMAKE_CXX_FLAGS="--coverage -O0"`) y cálculo directo con `gcov -b` para verificar el umbral `>= 80 %` de ramas sin instalar herramientas externas no presentes.
   - Complementa con `qmllint`, `clang-tidy` y protocolo manual/instrumentado (`QElapsedTimer`) en `plasmawindowed` y `plasmashell`.
2. **Solo pruebas manuales en `plasmashell` o añadir dependencias externas (Catch2/GoogleTest/gcovr)**:
   - Contras: las pruebas solo manuales incumplen TDD y cobertura (`RNF-05`), mientras añadir frameworks externos cuando `Qt6::Test` y `gcov` ya están en el sistema introduce dependencias innecesarias (YAGNI).

## Decisión
Adoptar la **Opción 1**: suite `Qt6::Test` integrada en CMake/CTest bajo `BUILD_TESTING=ON`, núcleo de dominio puro + transporte inyectado (`IPlasmaScriptTransport`), verificación de cobertura de ramas `>= 80 %` con `gcov -b` en directorio `build-cov` dedicado, lint con `/usr/lib/qt6/bin/qmllint` y `clang-tidy`, y validación E2E local en `plasmawindowed` + `plasmashell`.

## Consecuencias
- **Positivas**: cero dependencias nuevas, ejecución de `ctest` en milisegundos/pocos segundos, cobertura de ramas objetiva y reproducible, y detección temprana de regresiones antes de instalar en `/usr`.
- **Negativas / Trade-offs**: los tests visuales de posicionamiento Wayland y activación real por tecla `Meta` requieren ejecución en sesión gráfica (`plasmawindowed` / `plasmashell`) en Fase 5/6.
