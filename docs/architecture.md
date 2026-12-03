# Arquitectura · PlasmaAppDrawer

## 1. Visión general y estilo arquitectónico
**PlasmaAppDrawer** adopta una arquitectura de **monolito modular** en dos capas nativas para KDE Plasma 6.8+ (Wayland/X11, Qt 6, KF6):
1. **Capa de presentación (Plasmoid QML)**: interfaz declarativa basada exclusivamente en componentes nativos de Plasma 6 (`org.kde.plasma.components 3.0`, `org.kde.plasma.extras`, `org.kde.kirigami`, `org.kde.plasma.plasmoid`, `org.kde.taskmanager`), sin dependencias externas (`CachyOS.UI`) ni puentes heredados (`Plasma5Support`).
2. **Capa de dominio y adaptadores (Plugin QML C++20 `org.cesar.plasmaappdrawer`)**: núcleo de lógica pura desacoplado de frameworks externos (ordenación/deduplicación del catálogo, clasificación/normalización de lanzadores, validación de rutas y generación segura de scripts JSON) junto a adaptadores finos hacia `KService`/`KSycoca`, `KIO`, `KRunner` y `QDBusInterface`.

---

## 2. Comparativa de arquitecturas candidatas

### Opción A (Recomendada): Monolito modular C++20/KF6 + QML nativo Plasma 6
- **Descripción**: Extender el plugin QML C++20 existente (`org.cesar.plasmaappdrawer`) incorporando `SystemActions` y `PanelPinController` junto a `AppModel`/`AppsModel` y `RunnersModel`, y migrar toda la UI QML a `PlasmaComponents 3` + `PlasmaExtras` + `Kirigami.Theme`.
- **Ventajas**:
  - Cero invocaciones a `bash -c` y eliminación completa de `Plasma5Support.DataSource` (`RNF-02`, `RNF-03`).
  - Acceso nativo tipado a `KService::actions()`, `KService::showInCurrentDesktop()`, `KIO::highlightInFileManager()` y `QDBusInterface` para `icontasks` (`RF-04`, `RF-09`, `RF-10`, `RF-11`).
  - Carga de catálogo bajo caché reactiva (`KSycoca::databaseChanged`) sin recargas al abrir el Drawer (`RNF-01`).
  - Lógica pura C++ aislada y testeable en `ctest` (`Qt6::Test`) con cobertura de ramas medible vía `gcov` (`RNF-05`).
- **Costes**:
  - Requiere compilar e instalar el módulo QML C++ (`.so` + `qmldir`) en `/usr/lib/qt6/qml/org/cesar/plasmaappdrawer/` (`sudo` explícito en instalación/desinstalación).

### Opción B (Descartada): Plasmoid QML puro con `org.kde.plasma.private.kicker` + `Plasma5Support`
- **Descripción**: Reemplazar la lógica C++ por tipos privados de `org.kde.plasma.private.kicker` (`ContainmentInterface`) y mantener `Plasma5Support.DataSource` para ejecutar `dolphin`, `kmenuedit` y lecturas de configuración.
- **Ventajas**:
  - Evita compilar o instalar un plugin C++ binario.
- **Motivos de descarte**:
  - Verificado en `/usr/lib/qt6/qml/org/kde/plasma/private/kicker/kickerplugin.qmltypes`: `ContainmentInterface` expone `hasLauncher(..., KService::Ptr)` y `addLauncher(...)`, pero **no ofrece `removeLauncher`** y `KService::Ptr` no es construible desde QML, incumpliendo `RF-09`.
  - Mantener `Plasma5Support.DataSource` para comandos viola `RNF-02` (subprocesos/motores heredados) y `RNF-03` (riesgo de shell/concatenación).
  - Deja la lógica de negocio sin tests unitarios C++ ni cobertura de ramas verificable (`RNF-05`).

| Criterio | Opción A (C++20/KF6 + QML nativo) | Opción B (QML privado kicker + Plasma5Support) |
|---|---|---|
| Fijar y desfijar en `icontasks` (`RF-09`) | Completo (D-Bus JSON bidireccional) | Incompleto (sin `removeLauncher`) |
| Seguridad sin `bash -c` (`RNF-03`) | Nativo (KIO + `QProcess` sin shell + D-Bus) | Requiere comandos externos |
| Latencia y recursos (`RNF-01`, `RNF-02`) | Caché reactiva, 0 procesos idle | Sobrecarga de engine `executable` |
| Testabilidad y cobertura ≥ 80 % (`RNF-05`) | Alta (`Qt6::Test` + `gcov`) | Baja (solo QML acoplado a Plasma) |
| Despliegue (`RNF-07`) | CMake en `/usr` con `install_manifest.txt` | Copia local en `~/.local` |

---

## 3. Diagramas C4 (Niveles 1 y 2)

### C4 Nivel 1 · Contexto del sistema
```mermaid
flowchart LR
    U["Usuario KDE Plasma 6.8 (es_ES)"] -->|"Clic panel / Meta / Teclado"| PAD["PlasmaAppDrawer (Plasmoid + Plugin QML)"]
    PAD -->|"Lee catálogo .desktop y Jump Lists"| KS["KSycoca / KService (KF6)"]
    PAD -->|"Consultas y acciones de búsqueda"| KR["KRunner Plugins y D-Bus Runners"]
    PAD -->|"Apps activas y badges"| TM["TaskManager.TasksModel"]
    PAD -->|"Lanzar apps / Resaltar en Dolphin"| KIO["KIO (ApplicationLauncherJob / highlightInFileManager)"]
    PAD -->|"Leer y actualizar launchers"| PS["PlasmaShell D-Bus (icontasks / taskmanager)"]
    PAD -->|"Editar menú de apps"| KM["kmenuedit (desacoplado sin shell)"]
```

### C4 Nivel 2 · Contenedores y componentes internos
```mermaid
flowchart TB
    subgraph PLASMOID["Contenedor 1: Plasmoid QML (contents/)"]
        MAIN["main.qml (PlasmoidItem, atajo Meta/activate, estado global)"]
        COMP["CompactRepresentation.qml (Icono panel applications-all-symbolic)"]
        DLG["MenuRepresentation.qml (PlasmaCore.Dialog, posicionamiento, Esc, menú inline)"]
        MV["MainView.qml (SearchBar + contenido)"]
        AC["AppsCategorized.qml + CategoryCard.qml + AppGridViewDelegate.qml"]
        SL["SearchBar.qml + SearchList.qml (debounce 60ms, acciones fila)"]
        AM["ActionMenu.qml + tools.js (menú contextual inline adaptado)"]
        CFG["ConfigGeneral.qml + main.xml (configuración es_ES)"]
    end

    subgraph PLUGIN["Contenedor 2: Plugin QML C++20 (org.cesar.plasmaappdrawer)"]
        subgraph CORE["Núcleo de dominio puro (sin red/shell, testeable Qt6Test)"]
            CLOG["CatalogLogic (orden alfabético, deduplicación, filtro desktop)"]
            AG["ActionGuard (clasificación app/no-app, validación URLs locales)"]
            PSL["PinScriptLogic (generación y parseo JSON para PlasmaShell)"]
        end
        subgraph ADAPTERS["Adaptadores Qt / KF6 / D-Bus"]
            AMOD["AppModel / AppsModel (KSycoca + KService + KServiceAction)"]
            RMOD["RunnersModel (KRunner::ResultsModel + QueryMatch->KService)"]
            SYS["SystemActions (KIO::highlightInFileManager, QProcess kmenuedit)"]
            PIN["PanelPinController (IPlasmaScriptTransport -> QDBusInterface)"]
        end
    end

    MAIN --> COMP
    MAIN --> DLG
    DLG --> MV
    MV --> AC
    MV --> SL
    AC --> AM
    SL --> AM
    MAIN --> AMOD
    SL --> RMOD
    AM --> SYS
    AM --> PIN
    AMOD --> CLOG
    RMOD --> AG
    SYS --> AG
    PIN --> PSL
```

---

## 4. Contratos de interfaz

### 4.1 Contratos QML ↔ C++ (`org.cesar.plasmaappdrawer 1.0`)

1. **`AppModel` (`QAbstractListModel`, `QML_ELEMENT`)**
   - Propiedades: `int count` (`NOTIFY countChanged`).
   - Roles: `display` (`QString`, nombre categoría), `decoration` (`QIcon`).
   - Invocables: `QAbstractItemModel* modelForRow(int row)`, `void refresh()`.
   - Señales: `countChanged()`, `refreshed()`.
   - Regla de ciclo de vida (`RNF-01`): carga inicial en constructor y recarga automática **exclusivamente** ante `KSycoca::databaseChanged` (o `refresh()` manual). **Prohibido** invocar `reload()` en `Dialog.onVisibleChanged`.
   - Regla de catálogo (`RF-04`): aplana subgrupos anidados bajo cada categoría raíz de primer nivel; incluye solo entradas con `isApplication() && !noDisplay() && showInCurrentDesktop()`; deduplica por `desktopEntryName()`/`entryPath()` dentro de cada categoría; ordena apps y categorías con `QString::localeAwareCompare`; sin filtros de texto fijos.

2. **`AppsModel` (`QAbstractListModel`, `QML_ELEMENT`)**
   - Propiedades: `int count` (`NOTIFY countChanged`).
   - Roles: `display`, `decoration`, `name`, `description`, `url` (ruta `.desktop`), `icon`, `appId`, `category`, `hasActionList` (`bool`), `actionList` (`QVariantList` de `{text, icon, actionId}` desde `KService::actions()`).
   - Invocables: `bool trigger(int index, const QString &actionId, const QVariant &argument)` → lanza `KIO::ApplicationLauncherJob(act)` o `KIO::ApplicationLauncherJob(service)` y devuelve `true` si el job se inició correctamente.

3. **`RunnersModel` (`KRunner::ResultsModel`, `QML_ELEMENT`)**
   - Propiedades: `QString query` (`NOTIFY queryChanged`), `int count` (`NOTIFY countChanged`).
   - Roles añadidos/unificados:
     - `description`, `url`, `appId`, `category` (proveniente de `CategoryRole` / runner name).
     - `isApplication` (`bool`): `true` si y solo si `QueryMatch` resuelve mediante `KService::serviceByStorageId` / `KService::serviceByDesktopPath` a un `KService` válido con `isApplication() == true` (`RF-08`).
     - `hasActionList` / `actionList`: acciones secundarias `KRunner::Action` (`{text, icon, actionId}`).
     - `desktopActions` (`QVariantList`): cuando `isApplication == true`, expone además las `KServiceAction` del `.desktop` para el menú contextual (`RF-10`).
   - Invocables:
     - `bool trigger(int index, const QString &actionId = QString(), const QVariant &argument = QVariant())`: si `actionId` coincide con un `KServiceAction` (prefijo `_desktop_action:`), lanza `KIO::ApplicationLauncherJob`; en caso contrario ejecuta `runnerManager()->run(match, selectedAction)`.
   - Señales: `queryChanged()`, `queryFinished()`, `countChanged()`.

4. **`SystemActions` (`QObject`, `QML_ELEMENT`, `QML_SINGLETON`)**
   - Propiedades: `bool canEditApplications` (`CONSTANT`, calculado con `!QStandardPaths::findExecutable("kmenuedit").isEmpty()`).
   - Invocables:
     - `bool showInFileManager(const QString &pathOrUrl)`: valida en `ActionGuard` que sea ruta local existente o URL `file://` local; resuelve `.desktop` vía `KService` si recibe `appId`/`storageId`; ejecuta `KIO::highlightInFileManager({QUrl::fromLocalFile(localPath)})`. Cero shell.
     - `bool openMenuEditor()`: ejecuta `QProcess::startDetached(kmenueditPath, {})`. Cero shell.
     - `bool isLocalFileUrl(const QString &urlOrPath)` (solo lectura para adaptar menú en `RF-08`).

5. **`PanelPinController` (`QObject`, `QML_ELEMENT`)**
   - Inyección de transporte: `IPlasmaScriptTransport` (`executeScript(QString script, std::function<void(bool ok, QString output)> cb)`), implementado en producción por `PlasmaDBusTransport` (`QDBusInterface("org.kde.plasmashell", "/PlasmaShell", "org.kde.PlasmaShell")`, llamada asíncrona `evaluateScript`).
   - Propiedades: `bool available` (`NOTIFY availableChanged`), `QStringList pinnedLaunchers` (`NOTIFY pinnedLaunchersChanged`).
   - Invocables:
     - `void refreshForContext(int screenId, int panelLocation)`
     - `bool isPinned(const QString &appIdOrUrl) const`
     - `void togglePin(const QString &appIdOrUrl, int screenId, int panelLocation)`
   - Contrato JSON con `evaluateScript`:
     - El script JS generado por `PinScriptLogic` **no interpola cadenas arbitrarias** para evitar inyección: el identificador del lanzador (`applications:<id>.desktop`) se serializa como literal JSON validado (`QJsonValue`) y el script devuelve `JSON.stringify({ available, targetPanelId, launchers })`.
     - Selección de instancia (`RF-09`): busca applets `org.kde.plasma.icontasks` o `org.kde.plasma.taskmanager` priorizando el panel con mismo `screen` y `location` que el Drawer; si hay 0 instancias devuelve `available: false`.

### 4.2 Configuración (`contents/config/main.xml`)
Se conservan exclusivamente las claves activas (`RF-12`), con idioma español en etiquetas y `default` de icono `applications-all-symbolic`:
- `icon` (`String`, default `applications-all-symbolic`)
- `useCustomButtonImage` (`Bool`, default `false`)
- `customButtonImage` (`Url`, default `""`)
- `launcherPosition` (`Int`, default `2`: `0=Predeterminado`, `1=Centro horizontal`, `2=Centro de la pantalla`)
- `floating` (`Bool`, default `false`)
- `offsetX` (`Int`, default `0`), `offsetY` (`Int`, default `0`)
- `appsIconSize` (`Enum`, default `3`: `0=Pequeño`, `1=Mediano`, `2=Grande`, `3=Enorme`)
- `numberColumns` (`Int`, default `5`, rango `4..8`)
- `numberOfRows` (`Int`, default `4`, rango `4..8`)

---

## 5. Modelo de datos y máquinas de estado

### 5.1 Estructuras C++ de dominio
- `CatalogLogic::AppEntry`: `{ QString name; QString description; QString desktopPath; QString icon; QString appId; QString category; QList<ServiceActionEntry> actions; }`
- `CatalogLogic::ServiceActionEntry`: `{ QString id; QString text; QString icon; }`
- `CatalogLogic::CategoryEntry`: `{ QString name; QString icon; QList<AppEntry> apps; }`
- `PinScriptLogic::PinState`: `{ bool available; QStringList launchers; }`

### 5.2 Máquina de estados de `Esc` y navegación por teclado
```mermaid
stateDiagram-v2
    [*] --> Cerrado
    Cerrado --> Tarjetas : Clic icono / Meta / Atajo
    Tarjetas --> Expandida : Clic o Enter en mini-carpeta +N
    Expandida --> Tarjetas : Esc / Clic botón Biblioteca
    Tarjetas --> BusquedaDesdeTarjetas : Escribir texto no vacío
    Expandida --> BusquedaDesdeExpandida : Escribir texto no vacío
    BusquedaDesdeTarjetas --> Tarjetas : Esc / Borrar texto
    BusquedaDesdeExpandida --> Expandida : Esc / Borrar texto
    Tarjetas --> MenuContextual : Clic derecho / Menu / Shift+F10
    Expandida --> MenuContextual : Clic derecho / Menu / Shift+F10
    BusquedaDesdeTarjetas --> MenuContextual : Clic derecho / Menu / Shift+F10
    BusquedaDesdeExpandida --> MenuContextual : Clic derecho / Menu / Shift+F10
    MenuContextual --> Cerrado : Acción que cierra Drawer
    MenuContextual --> Tarjetas : Esc / Clic fuera (si vino de Tarjetas)
    MenuContextual --> Expandida : Esc / Clic fuera (si vino de Expandida)
    Tarjetas --> Cerrado : Esc / Clic fuera / Clic icono / Lanzar app
    Expandida --> Cerrado : Clic fuera / Clic icono / Lanzar app
```

- **Ciclo de foco (`RF-04`, `RF-06`, `RF-08`)**:
  - Al abrir el Drawer → foco inmediato en `SearchBar` (`forceActiveFocus`).
  - `Tab` / `Shift+Tab` → alterna foco entre `SearchBar` y la vista activa (`AppsCategorized` tarjetas / `AppsCategorized` botón «Biblioteca» + rejilla expandida / `SearchList`).
  - En tarjetas y rejilla expandida → flechas mueven selección visual (`currentIndex` / slot activo), `Enter`/`Espacio` activan, `Menu`/`Shift+F10` abre `ActionMenu`.
  - En `SearchList` → `Abajo`/`Arriba` recorren resultados (subir desde índice `0` devuelve foco a `SearchBar`), `Enter` ejecuta acción principal, y botones de acciones secundarias de KRunner en la fila seleccionada son alcanzables con `Tab` o clic directo.

---

## 6. Estrategia de pruebas y observabilidad
1. **Pruebas unitarias automatizadas (`Qt6::Test` + `ctest`)**:
   - `test_catalog_logic`: aplanado recursivo de subgrupos, deduplicación intra-categoría vs presencia inter-categoría, filtrado `noDisplay`/`!isApplication`/`!showInCurrentDesktop`, orden alfabético, respaldo de icono y exposición de `KServiceAction`.
   - `test_action_guard`: clasificación `QueryMatch → KService`, validación de rutas locales (espacios, comillas, `file://`, rechazo de traversal/vacío/no-local) y etiquetas de menú adaptado (`Abrir` vs `Ejecutar`).
   - `test_pin_script_logic`: generación segura JSON sin inyección (caracteres especiales/comillas), selección de panel por pantalla/ubicación, caso 0 instancias y >1 instancias, toggle añadir/quitar sin duplicados.
   - `test_appmodel_lifecycle`: verificación determinista de que `refresh()`/apertura simulada no dispara `KSycoca` salvo `databaseChanged` (`RNF-01`).
2. **Cobertura de ramas y calidad estática**:
   - Build de cobertura con `--coverage` y análisis con `gcov -b` sobre el núcleo de dominio y modelos (`>= 80 %` de ramas ejecutadas, `RNF-05`).
   - `/usr/lib/qt6/bin/qmllint` con `0` errores en todo `contents/ui/*.qml`.
   - `clang-tidy` sobre `src/*.cpp` con `0` errores.
3. **Observabilidad estructurada (`RNF-01`, `RNF-02`)**:
   - Categoría `QLoggingCategory("org.cesar.plasmaappdrawer")` (`qCDebug`/`qCWarning`) desactivada en ruido normal y habilitable vía `QT_LOGGING_RULES="org.cesar.plasmaappdrawer.debug=true"`.
   - Instrumentación ligera con `QElapsedTimer` en C++/QML para registrar tiempo de apertura del Drawer y latencia de render de resultados en las 10 mediciones de verificación local de Fase 5. Sin trazas de datos personales ni consultas de usuario en nivel info/warning.
4. **Verificación visual e integración real**:
   - Pruebas aisladas con `/usr/bin/plasmawindowed org.cesar.plasmaappdrawer` (comprobando Brisa claro, Brisa oscuro y caso 0 instancias de `icontasks`).
   - Pruebas integradas en sesión real `plasmashell 6.8.3` Wayland (icono en panel, tecla `Meta`, `icontasks`, Dolphin, `kmenuedit`, multimonitor/bordes y rollback).

---

## 7. Modelado de amenazas ligero (STRIDE)

| Flujo / Activo | Amenaza STRIDE | Riesgo | Mitigación en arquitectura |
|---|---|---|---|
| `PanelPinController` → `org.kde.PlasmaShell.evaluateScript` | **T**ampering / Inyección JS | Un `.desktop` o `appId` malicioso con comillas/saltos de línea inyectaría JS arbitrario en `plasmashell`. | `PinScriptLogic` valida patrón de identificador `.desktop` (`^[A-Za-z0-9._:-]+$`) y serializa parámetros exclusivamente mediante `QJsonValue`/`QJsonDocument` (nunca concatenación cruda). |
| `SystemActions` → `highlightInFileManager` / `kmenuedit` | **E**levation / Command Injection | El código actual usa `bash -c` con interpolación de nombre de archivo; rutas con `;`, `$()`, comillas permiten ejecución arbitraria. | Eliminación total de `Plasma5Support.DataSource` y `bash -c`. Uso exclusivo de `KIO::highlightInFileManager(QUrl::fromLocalFile(...))` y `QProcess::startDetached` con lista de argumentos vacía y binario verificado en `PATH`. |
| Entradas `.desktop` y Jump Lists | **S**poofing / **T**ampering | Entradas ocultas o de otro entorno (`NoDisplay`, `OnlyShowIn`) o URLs no locales manipuladas. | Filtrado estricto en `AppModel` (`isApplication && !noDisplay && showInCurrentDesktop`), validación `QFileInfo::exists()`/`QUrl::isLocalFile()` en `ActionGuard`. |
| `RunnersModel` y búsqueda KRunner | **D**enial of Service | Tecleo rápido o consultas de espacios en blanco disparan ráfagas de consultas concurrentes en KRunner. | Ignorar cadenas vacías tras `trim()`, debounce de `60 ms` en QML y cancelación implícita al cambiar consulta; `0` actividad con Drawer cerrado. |
| Logs de diagnóstico y D-Bus | **I**nformation Disclosure | Registrar consultas del buscador (pueden incluir nombres de archivos personales o cálculos) en logs permanentes. | `QLoggingCategory` nunca registra el texto de búsqueda ni rutas personales en niveles por defecto (`warning` solo registra código de error/estado). |
