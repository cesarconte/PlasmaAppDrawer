# ADR-0003 · Fijado y desfijado en `org.kde.plasma.icontasks` vía PlasmaShell D-Bus

- **Estado**: Aceptado (2026-12-03)
- **Fecha**: 2026-12-03

## Contexto
El widget original invocaba un binario inexistente (`macos-dock-pin`). El usuario utiliza `org.kde.plasma.icontasks` en su panel inferior y requiere poder fijar y desfijar aplicaciones desde el menú contextual de `PlasmaAppDrawer` (`RF-09`), ocultando la acción cuando no exista ningún gestor de tareas compatible activo (`0` instancias) y sin usar `bash -c` ni editar ficheros de configuración a mano (`RNF-03`).

## Opciones consideradas
1. **D-Bus `org.kde.plasmashell` (`/PlasmaShell`, `org.kde.PlasmaShell.evaluateScript`) encapsulado en `PanelPinController` + `PinScriptLogic` con JSON tipado**:
   - Verificado en vivo en esta sesión: `evaluateScript` lee y actualiza en caliente `ws[j].writeConfig("launchers", ...)` sobre widgets `org.kde.plasma.icontasks` y `org.kde.plasma.taskmanager` del panel correspondiente, reflejando el cambio inmediatamente en `plasmashell`.
   - Pros: funciona en tiempo real sin reiniciar `plasmashell`, soporta añadir y quitar lanzadores, distingue panel/pantalla actual y detecta `0` instancias devolviendo `{available: false}`.
   - Contras: usa la API de scripting interna de `plasmashell` (disponible en Plasma 6.8.3, pero requiere validación/serialización JSON estricta para evitar inyección).
2. **Edición directa de `~/.config/plasma-org.kde.plasma.desktop-appletsrc` con `KConfig`**:
   - Contras: `plasmashell` mantiene su estado de configuración en memoria y no recarga cambios externos en el archivo, pudiendo sobrescribirlos o provocar desincronización.
3. **Uso de `org.kde.plasma.private.kicker` (`ContainmentInterface`)**:
   - Contras: verificado en `kickerplugin.qmltypes` que solo permite añadir lanzadores y exige `KService::Ptr`; no permite consultar ni desfijar desde QML.

## Decisión
Adoptar la **Opción 1**: `PanelPinController` en C++ con inyección de interfaz `IPlasmaScriptTransport` y transporte de producción `QDBusInterface` hacia `org.kde.PlasmaShell.evaluateScript`. Todo parámetro enviado al script (`applications:<id>.desktop`, `screenId`, `panelLocation`) se valida con lista blanca (`^[A-Za-z0-9._:-]+$`) y se serializa mediante `QJsonValue`/`QJsonDocument`; la respuesta se parsea como JSON estricto.

## Consecuencias
- **Positivas**: sincronización bidireccional en vivo con `org.kde.plasma.icontasks` (y `taskmanager`), ocultamiento limpio de la acción en `plasmawindowed` (`available == false`), y 100 % testeable en `ctest` mediante transporte simulado en memoria.
- **Negativas / Trade-offs**: acoplado a la interfaz D-Bus `org.kde.PlasmaShell.evaluateScript` de KDE Plasma 6.
