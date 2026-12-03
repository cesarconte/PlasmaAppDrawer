# Especificación · PlasmaAppDrawer

## 1. Contexto y trazabilidad
Esta especificación traduce [docs/intent.md](intent.md) en requisitos funcionales (`RF-01` a `RF-13`) y no funcionales (`RNF-01` a `RNF-07`) verificables para adaptar `PlasmaAppDrawer` a KDE Plasma 6.8.3 nativo en español de España (`es_ES`).

| Objetivo / Restricción en `intent.md` | Cobertura en esta spec |
|---|---|
| Eliminar `CachyOS.UI` y adaptar a tema nativo Plasma 6 | `RF-01`, `RNF-04`, `RNF-05` |
| Icono visible en panel inferior y apertura con clic / `Meta` | `RF-02`, `RF-03`, `RNF-01` |
| Biblioteca por categorías y lanzamiento nativo | `RF-04`, `RF-05`, `RNF-01`, `RNF-02` |
| Buscador KRunner con acciones útiles y rápidas | `RF-06`, `RF-07`, `RF-08`, `RNF-01` |
| Fijar/desfijar en gestor de tareas del panel, Jump Lists y gestor de archivos | `RF-08`, `RF-09`, `RF-10`, `RF-11`, `RNF-03` |
| Configuración limpia, solo `es_ES` y eliminación de huérfanos | `RF-12`, `RF-13`, `RNF-06`, `RNF-07` |

---

## 2. Modelo de dominio y glosario
> *Nota*: Los nombres de componentes, modelos o APIs heredados citados entre paréntesis son orientativos del código actual; los contratos técnicos definitivos se fijarán en `docs/architecture.md` y sus ADRs (Fase 2).

- **Drawer**: Ventana emergente asociada al widget que contiene la barra de búsqueda y el área de contenido (biblioteca por categorías o lista de resultados).
- **Icono lanzador (representación compacta)**: Botón del applet en el panel de Plasma que muestra un icono configurable (por defecto `applications-all-symbolic`) y conmuta la visibilidad del Drawer.
- **Categoría**: Grupo raíz de primer nivel del catálogo de servicios del sistema (`KServiceGroup::root()`) con al menos una aplicación visible, ordenado alfabéticamente y representado por un título y su colección de aplicaciones.
- **Aplicación**: Entrada `.desktop` válida (`isApplication() && !noDisplay() && showInCurrentDesktop()`), identificada de forma normalizada por `appId` (identificador `.desktop` sin ruta), ruta local al archivo `.desktop`, nombre, descripción, icono, categoría y lista de acciones rápidas.
- **Tarjeta de categoría**: Contenedor 2×2 en la vista principal de la biblioteca. Muestra hasta 4 aplicaciones directamente; si la categoría tiene 5 o más aplicaciones, los 3 primeros huecos muestran aplicaciones y el 4.º muestra una mini-carpeta con el contador `+N` (donde `N = total - 3`).
- **Vista expandida**: Rejilla completa y desplazable con todas las aplicaciones de una categoría seleccionada, encabezada por el botón «Biblioteca», el título y el recuento total.
- **Resultado de búsqueda**: Coincidencia devuelta por KRunner (`KRunner::QueryMatch`) para la consulta vigente. Se clasifica como **aplicación** si y solo si resuelve a un `KService` válido con `isApplication() == true`; en caso contrario es un resultado **no-app** (cálculo, conversión, archivo, comando, ajuste de sistema, marcador, etc.).
- **Acción rápida (Jump List)**: Acción secundaria declarada en el archivo `.desktop` de una aplicación (por ejemplo, «Nueva ventana privada»).
- **Acción secundaria de KRunner**: Acción adicional proporcionada por un runner sobre un resultado (por ejemplo, «Copiar al portapapeles» o «Abrir carpeta contenedora»).
- **Lanzador fijado**: Aplicación anclada en un gestor de tareas compatible de Plasma (`org.kde.plasma.icontasks` u `org.kde.plasma.taskmanager`) en el panel del usuario.

---

## 3. Requisitos funcionales

### RF-01 · Eliminación de `CachyOS.UI` y tema nativo Plasma 6
Como usuario de KDE Plasma 6.8.3 estándar, quiero que toda la interfaz funcione sin `CachyOS.UI` y adopte los colores, tipografía, radios y espaciado de Plasma / Kirigami tanto en tema claro como en tema oscuro.

- **Given** el código fuente en `contents/`
  **When** se inspeccionan todos los archivos QML y JS
  **Then** existen `0` importaciones `import CachyOS.UI` y `0` referencias a componentes o tokens `Cachy*`.
- **Given** el applet cargado en Plasma 6.8.3 (en tema claro u oscuro)
  **When** se abre el Drawer, el menú contextual o el diálogo de configuración
  **Then** no se emiten errores de carga QML (`Type ... unavailable`, `ReferenceError`) y los colores de fondo, texto, acento, bordes y selección proceden exclusivamente de roles semánticos de `Kirigami.Theme` / `PlasmaCore` y se actualizan dinámicamente al cambiar el esquema de color del escritorio.

### RF-02 · Icono lanzador visible en el panel, posición y control de apertura/cierre
Como usuario con el widget en el panel inferior, quiero ver el icono lanzador y abrir o cerrar el Drawer haciendo clic en él, clic fuera o pulsando `Esc`.

- **Given** el applet recién añadido al panel inferior de Plasma sin configuración personalizada previa
  **When** el panel se renderiza
  **Then** la representación compacta es visible, ocupa el tamaño estándar del icono del panel y muestra `applications-all-symbolic`.
- **Given** el Drawer cerrado con modo de posición `Predeterminado`, `Centro horizontal` o `Centro de la pantalla`
  **When** el usuario hace clic izquierdo sobre el icono lanzador
  **Then** el Drawer se abre acotado a la geometría disponible de la pantalla correspondiente (`Predeterminado` lo sitúa anclado al borde del panel del widget y alineado con el lado del icono lanzador, o en la esquina inferior izquierda disponible si está en el escritorio) y el campo de búsqueda recibe el foco de teclado.
- **Given** el Drawer abierto en cualquier estado
  **When** el usuario hace clic de nuevo en el icono lanzador o hace clic fuera de la ventana del Drawer
  **Then** el Drawer se cierra y restablece su estado interno (cierra menú contextual si existía, limpia la búsqueda y contrae cualquier categoría expandida).
- **Given** el Drawer abierto y el usuario pulsa la tecla `Esc`
  **When** se evalúa el estado actual de la interfaz
  **Then** `Esc` sigue estrictamente la precedencia:
  1. Si hay un menú contextual abierto → cierra únicamente el menú contextual.
  2. En otro caso, si hay búsqueda activa → limpia el campo de búsqueda y restaura la vista previa (la categoría expandida si se buscó desde ella, o la vista de tarjetas).
  3. En otro caso, si hay una categoría expandida → contrae la categoría y vuelve a la vista de tarjetas.
  4. En otro caso (estado raíz) → cierra el Drawer.

### RF-03 · Apertura mediante tecla `Meta` y atajo global configurable
Como usuario de escritorio KDE Plasma, quiero que la tecla `Meta` abra y cierre el Drawer cuando esté asignado como lanzador principal, sin forzar otro atajo no solicitado.

- **Given** `metadata.json` del applet
  **When** Plasma registra el widget en el sistema
  **Then** declara `"X-Plasma-Provides": ["org.kde.plasma.launchermenu"]` para integrarse con la activación por tecla `Meta` de KWin/Plasma una vez que el usuario añada `PlasmaAppDrawer` a su panel y retire o desasigne su lanzador previo (`org.kde.plasma.kicker`).
- **Given** la inicialización del widget sin atajo global personalizado asignado
  **When** el applet arranca
  **Then** NO sobrescribe automáticamente `Plasmoid.globalShortcut` con `"F4"` ni ningún otro atajo arbitrario.
- **Given** `PlasmaAppDrawer` como lanzador activo para `Meta` (o con un atajo configurado en la pestaña nativa «Atajos de teclado» de Plasma)
  **When** el usuario pulsa y suelta la tecla `Meta` (o su atajo global)
  **Then** el Drawer alterna su visibilidad (si estaba cerrado se abre y enfoca la barra de búsqueda; si estaba abierto se cierra).

### RF-04 · Biblioteca por categorías, vista expandida y navegación por teclado
Como usuario, quiero ver mis aplicaciones organizadas en tarjetas 2×2 por categoría ordenadas alfabéticamente y poder navegarlas tanto con ratón como con teclado.

- **Given** las entradas `.desktop` del sistema y del usuario
  **When** el modelo de aplicaciones carga las categorías desde el grupo raíz (`KServiceGroup::root()`)
  **Then**:
  - Los subgrupos anidados se aplanan recursivamente dentro de su categoría raíz de primer nivel.
  - Se incluyen solo entradas válidas (`isApplication() == true && noDisplay() == false && showInCurrentDesktop() == true`).
  - Se deduplican entradas dentro de una misma categoría; una aplicación declarada en varias categorías XDG válidas puede aparecer en cada categoría aplicable.
  - Se incluyen todas las categorías con al menos 1 aplicación válida, ordenadas alfabéticamente por nombre (`localeAwareCompare`), sin ningún filtro fijo por texto (como `"Inicio y apagado"`).
- **Given** la vista de biblioteca en tarjetas
  **When** se disponen las tarjetas de categoría
  **Then** se muestran en una cuadrícula fluida de 2 columnas por defecto (ancho mínimo 160 px por tarjeta) con desplazamiento vertical si excede la altura disponible.
- **Given** una categoría con `1..4` aplicaciones
  **When** se renderiza su tarjeta
  **Then** muestra directamente sus aplicaciones en la rejilla 2×2 y no muestra mini-carpeta `+N`.
- **Given** una categoría con `K >= 5` aplicaciones
  **When** se renderiza su tarjeta
  **Then** muestra las 3 primeras aplicaciones en los 3 primeros huecos y en el 4.º hueco una mini-carpeta con hasta 4 mini-iconos y el texto `+(K - 3)`.
- **Given** el usuario hace clic izquierdo en la mini-carpeta `+N` (o la activa con teclado)
  **When** cambia al estado expandido
  **Then** oculta la vista de tarjetas y muestra la rejilla completa de esa categoría con el botón «Biblioteca», título de categoría y total `<K> aplicaciones`; pulsar «Biblioteca» o `Esc` devuelve a la vista de tarjetas.
- **Given** el usuario navega con teclado dentro de la biblioteca (tarjetas o vista expandida)
  **When** pulsa `Tab` / `Shift+Tab`, flechas (`Izquierda`/`Derecha`/`Arriba`/`Abajo`), `Enter`/`Espacio` o `Menu`/`Shift+F10`
  **Then** `Tab`/`Shift+Tab` mueve el foco entre la barra de búsqueda y la biblioteca (incluyendo el botón «Biblioteca» en vista expandida); las flechas desplazan el foco entre tarjetas o celdas de la rejilla; `Enter`/`Espacio` lanza la aplicación o expande la mini-carpeta; y `Menu`/`Shift+F10` abre el menú contextual del elemento enfocado.

### RF-05 · Lanzamiento de aplicaciones, recarga reactiva e indicadores de estado
Como usuario, quiero lanzar aplicaciones con un clic, ver qué apps están abiertas o tienen notificaciones y que el catálogo se actualice si instalo o desinstalo una aplicación.

- **Given** una aplicación visible en tarjeta, vista expandida o resultado de búsqueda
  **When** el usuario la activa (clic izquierdo o `Enter`/`Espacio`)
  **Then** se inicia mediante lanzamiento nativo de aplicación (`KIO::ApplicationLauncherJob`), se cierra el Drawer y el foco pasa a la aplicación lanzada.
- **Given** una aplicación en ejecución en el modelo de tareas de Plasma (`TaskManager.AbstractTasksModel`)
  **When** se muestra su icono en tarjeta, vista expandida o resultado de búsqueda
  **Then** muestra un indicador discreto de aplicación activa bajo el icono; además, si `IsDemandingAttention == true` muestra el badge `!`, y en caso contrario si `ChildCount > 1` muestra el badge numérico con el total de ventanas agrupadas (precedencia estricta: `!` de atención antes que contador de ventanas).
- **Given** un cambio en las aplicaciones instaladas
  **When** la caché de servicios del sistema notifica cambio (`KSycoca::databaseChanged`)
  **Then** el catálogo de categorías y aplicaciones se recarga automáticamente sin reiniciar `plasmashell`.

### RF-06 · Buscador KRunner unificado y navegación por teclado
Como usuario, quiero escribir en cualquier momento con el Drawer abierto para buscar aplicaciones, archivos, cálculos, conversiones, comandos o ajustes del sistema y navegar los resultados con el teclado.

- **Given** el Drawer abierto en la biblioteca de categorías o dentro de una categoría expandida
  **When** el usuario escribe texto no vacío (ignorando espacios solos) en el campo de búsqueda
  **Then** tras un debounce entre `50 ms` y `80 ms`, el motor de búsqueda consulta a KRunner, oculta la biblioteca y muestra la lista de resultados destacando el primer resultado («Mejor resultado» / `↵ para abrir`).
- **Given** resultados visibles en la lista de búsqueda
  **When** el usuario pulsa `Abajo` / `Arriba` o `Enter`
  **Then** la selección se desplaza dentro de los límites (subir desde el índice 0 devuelve el foco al campo de búsqueda) y `Enter` ejecuta la acción principal del resultado seleccionado y cierra el Drawer si el runner solicita cierre.
- **Given** una consulta sin resultados tras finalizar la búsqueda
  **When** se muestra el estado vacío
  **Then** aparece un mensaje claro en español («Sin resultados para esta búsqueda») y borrar el texto o pulsar `Esc` limpia la búsqueda y restaura la vista previa.

### RF-07 · Acciones secundarias de KRunner en resultados de búsqueda
Como usuario del buscador, quiero poder ejecutar directamente acciones secundarias de KRunner (por ejemplo, copiar un resultado de cálculo o abrir una carpeta contenedora) sin depender únicamente de descubrir el clic derecho.

- **Given** un resultado de búsqueda que expone una o más acciones secundarias de KRunner
  **When** la fila está seleccionada o bajo el puntero
  **Then** muestra botones icónicos compactos y accesibles (con `ToolTip` y `Accessible.name`) para sus acciones secundarias (hasta un máximo de 3 botones visibles en fila para mantener simplicidad visual; todas permanecen disponibles en el menú contextual).
- **Given** el usuario pulsa uno de esos botones o elige la acción en el menú contextual
  **When** se dispara la acción secundaria seleccionada
  **Then** se ejecuta `RunnerManager::run(match, selectedAction)` y se cierra el Drawer si el runner solicita cierre (o permanece abierto si la acción es no disruptiva o falla).

### RF-08 · Menú contextual inline adaptado al tipo de elemento
Como usuario, quiero un menú contextual por clic derecho (o `Menu`/`Shift+F10`) sin artefactos de popup en Wayland y que muestre únicamente acciones válidas para cada tipo de elemento.

- **Given** una aplicación (en tarjeta, vista expandida o resultado de búsqueda clasificado como aplicación `.desktop` válida)
  **When** el usuario abre su menú contextual
  **Then** el menú contextual inline muestra:
  1. `Abrir`
  2. `Fijar en el panel` o `Desfijar del panel` (solo visible si existe al menos un gestor de tareas compatible según `RF-09`)
  3. `Mostrar en el gestor de archivos` (si la ruta `.desktop` local existe)
  4. Separador + acciones rápidas del `.desktop` (Jump Lists), si las hay
  5. Separador + `Editar aplicaciones…` (solo si el ejecutable `kmenuedit` existe en el sistema; al activarse inicia `kmenuedit` de forma desacoplada y cierra el Drawer)
- **Given** un resultado de búsqueda **no-app** (según clasificación de Sección 2)
  **When** el usuario abre su menú contextual
  **Then** el menú muestra `Abrir` (si tiene URL local de archivo/carpeta `file://`) o `Ejecutar` (para cálculos, comandos y otras acciones de runner), seguido de `Mostrar en el gestor de archivos` únicamente si tiene URL local `file://` válida y, tras separador, las acciones secundarias de KRunner si existen; NO muestra `Fijar en el panel` ni `Editar aplicaciones…`.
- **Given** el menú contextual abierto
  **When** el usuario navega con `Arriba`/`Abajo` y pulsa `Enter`, o pulsa `Esc` / hace clic fuera de la caja del menú
  **Then** ejecuta la acción seleccionada o cierra únicamente el menú contextual manteniendo el Drawer abierto en su estado previo.

### RF-09 · Fijar y desfijar aplicaciones en el gestor de tareas de Plasma
Como usuario con un gestor de tareas (`org.kde.plasma.icontasks` u `org.kde.plasma.taskmanager`) en el panel inferior, quiero fijar y desfijar aplicaciones desde PlasmaAppDrawer usando la infraestructura nativa de Plasma, sin `macos-dock-pin`.

- **Given** el código del proyecto
  **When** se busca cualquier referencia a `macos-dock-pin` o `macos-dock`
  **Then** existen `0` coincidencias.
- **Given** `1` o más instancias activas de `org.kde.plasma.icontasks` o `org.kde.plasma.taskmanager`
  **When** se consulta el estado fijado de una aplicación o se activa `Fijar en el panel` / `Desfijar del panel`
  **Then** el sistema selecciona la instancia del mismo panel/pantalla que el Drawer (o la primera disponible si no hay coincidencia), refleja sus lanzadores reales y añade o elimina el identificador normalizado (`applications:<desktopId>`) usando el mecanismo nativo definido en el ADR de Fase 2, persistiendo tras recargar el menú.
- **Given** `0` instancias compatibles de gestor de tareas activas (por ejemplo en pruebas aisladas con `plasmoidviewer`)
  **When** el usuario abre el menú contextual de una aplicación
  **Then** la acción `Fijar en el panel` / `Desfijar del panel` se **oculta** limpiamente y no se registran errores ni subprocesos fallidos.

### RF-10 · Acciones rápidas de aplicaciones (Jump Lists)
Como usuario, quiero acceder con clic derecho a las acciones rápidas definidas en el archivo `.desktop` de cada aplicación (por ejemplo, «Nueva ventana de incógnito» en un navegador).

- **Given** un archivo `.desktop` que define acciones rápidas válidas (`KService::actions()`)
  **When** se consulta la lista de acciones de esa aplicación (tanto en biblioteca como en resultados de búsqueda clasificados como aplicación)
  **Then** el modelo expone la disponibilidad y la lista con texto, icono e identificador de cada acción.
- **Given** el usuario selecciona una acción rápida en el menú contextual
  **When** se activa dicha acción
  **Then** se ejecuta esa acción específica mediante `KIO::ApplicationLauncherJob` y se cierra el Drawer.

### RF-11 · «Mostrar en el gestor de archivos» multi-origen y seguro
Como usuario, quiero localizar el archivo `.desktop` (o archivo local) en Dolphin aunque la aplicación sea de usuario o Flatpak, sin riesgos de inyección de comandos.

- **Given** una aplicación cuyo `.desktop` reside en `/usr/share/applications/`, `~/.local/share/applications/` o rutas Flatpak (`~/.local/share/flatpak/...`, `/var/lib/flatpak/...`), o un resultado con URL local `file://`
  **When** el usuario selecciona `Mostrar en el gestor de archivos`
  **Then** la ruta local exacta se resuelve desde `KService::entryPath()` o `QUrl::toLocalFile()` validado en C++ y se abre la selección en el gestor de archivos nativo mediante `KIO::highlightInFileManager` (o D-Bus tipado `org.freedesktop.FileManager1.ShowItems`), sin invocar `bash -c` ni `find`.

### RF-12 · Configuración limpia en español de España
Como usuario, quiero configurar únicamente las opciones reales y activas del lanzador desde un diálogo claro en español de España, sin controles duplicados ni obsoletos.

- **Given** el usuario abre «Configurar App Drawer…»
  **When** se muestran las secciones de configuración
  **Then** contiene exclusivamente opciones activas y conectadas en español de España:
  - Icono del lanzador en el panel (selector de icono, arrastrar imagen, restablecer a `applications-all-symbolic`).
  - Posición del Drawer (`Predeterminado`, `Centro horizontal`, `Centro de la pantalla`), modo flotante y desplazamientos horizontal/vertical.
  - Tamaño de icono, número de columnas (`numberColumns`) y número de filas (`numberOfRows`) de la rejilla expandida: estos parámetros fijan las dimensiones objetivo del Drawer (siempre acotadas al área disponible de pantalla) y el tamaño de celda en vista expandida; si una categoría supera `columnas × filas` aplicaciones, habilita desplazamiento vertical.
- **Given** las opciones eliminadas por alcance (`showAllAppsCategorized`, `showAllAppsInList`, `showAllAppsInGrid`, `compactListItems`, `showListItemDescription`, `useSystemFontSettings`, favoritos) y la duplicación de atajo en la página general
  **When** se inspeccionan la vista de configuración y el esquema XML de configuración
  **Then** no aparecen controles huérfanos, entradas sin uso ni `KeySequenceItem` duplicado (la asignación de atajos globales personalizados se gestiona desde la pestaña estándar «Atajos de teclado» de Plasma).

### RF-13 · Eliminación total de archivos y código huérfanos e i18n sobrante
Como mantenedor del proyecto, quiero que el repositorio no contenga archivos ni símbolos muertos tras eliminar Favoritos, «todas las aplicaciones» e internacionalización multi-idioma.

- **Given** la estructura del repositorio tras completar la implementación
  **When** se revisan `src/`, `contents/`, `metadata.json` y `CMakeLists.txt`
  **Then** se han eliminado:
  - Los componentes y recursos QML/JS huérfanos (`AllAppsList.qml`, `AppCategorySwitcher.qml`, `CategoryPill.qml`, `AppGridView.qml`, `AppListView.qml`, `AppListViewDelegate.qml`, `Highlight.qml`, `Scrollbar.qml`, `MenuButton.qml`, `contents/ui/js/colorType.js` y SVGs no referenciados en `contents/ui/icons/`).
  - El código muerto en C++ (`FavoritesModel`, propiedades/métodos sin uso en `appmodel.*`, `src/plugin.*` no compilado).
  - Los artefactos y dependencias multi-idioma (`translate/`, `contents/locale/`, las traducciones `[cs]`, `[he]`, `[it]`, `[nl]`, `[pl]` y texto en inglés de `metadata.json`, y el enlace a `KF6::I18n` en `CMakeLists.txt` si no queda en uso).

---

## 4. Requisitos no funcionales

| ID | Categoría | Requisito cuantificado y criterio de verificación |
|---|---|---|
| **RNF-01** | Latencia y fluidez | Apertura del Drawer con caché cargada `p95 <= 120 ms`, debounce de escritura entre `50 ms` y `80 ms`, y renderizado tras finalizar búsqueda `<= 50 ms`. **Protocolo**: medición de 10 aperturas y búsquedas consecutivas en sesión local con marcas `QElapsedTimer` + test determinista en `ctest` verificando que abrir el Drawer no dispara recarga síncrona de `KSycoca` sin `databaseChanged`. |
| **RNF-02** | Economía de recursos | `0` timers activos, `0` sondeos periódicos, `0` consultas KRunner y `0` subprocesos lanzados mientras el Drawer está cerrado. Eliminar `Plasma5Support.DataSource` (`engine: "executable"`). |
| **RNF-03** | Seguridad | `0` llamadas a `bash -c`, `sh -c` o concatenación de rutas/argumentos en strings de shell; validación tipada de rutas/URLs antes de abrir o fijar; `0` secretos en código o configuración. |
| **RNF-04** | Accesibilidad y UX | Uso exclusivo de roles semánticos `Kirigami.Theme` sin opacidades bajas en texto principal ni bordes interactivos; contraste WCAG 2.2 AA verificado específicamente sobre los temas oficiales **Brisa claro** y **Brisa oscuro**; navegación completa por teclado (`RF-04`, `RF-06`, `RF-08`); `ToolTip` y `Accessible.name` en todos los botones icónicos sin texto. |
| **RNF-05** | Calidad de código y tests | Compilación C++20 con `0` errores y `0` warnings en `src/`; `/usr/lib/qt6/bin/qmllint` con `0` errores en todos los `.qml`; cobertura de ramas en lógica de negocio C++ `>= 80 %`; suite `ctest` determinista ejecutada en `< 5 s`. |
| **RNF-06** | Idioma exclusivo | `100 %` de textos visibles al usuario (UI, placeholders, menús, estados vacíos, configuración y `metadata.json`) en español de España (`es_ES`), sin mezcla con inglés ni dependencia de catálogos `.po`/`.mo` o `i18n()` multi-idioma. |
| **RNF-07** | Instalación y rollback | Instalación reproducible según el ADR elegido en Fase 2 y procedimiento de desinstalación (*rollback*) probado que deje el sistema sin archivos residuales ni errores en `plasmashell`. |

---

## 5. Casos límite y errores esperados
1. **Categorías extremas**:
   - Categoría vacía o con todas sus apps marcadas `NoDisplay=true` o excluidas por `showInCurrentDesktop()` → no se crea tarjeta.
   - Categoría con exactamente 1, 3 o 4 apps → ocupa 1..4 huecos de la tarjeta sin mostrar mini-carpeta `+N`.
   - Categoría con 5 o más apps (p. ej. > 30) → tarjeta 2×2 muestra 3 apps + mini-carpeta `+(total - 3)`; vista expandida usa scroll suave y muestra el conteo exacto.
2. **Entradas `.desktop` especiales**:
   - Aplicación sin icono declarado o icono inexistente → respaldo seguro con `application-x-executable` sin errores de imagen.
   - Rutas o nombres `.desktop` con espacios, comillas o caracteres especiales (p. ej. Flatpak/Wine) → manejados mediante `QString`/`QUrl`/D-Bus tipados sin shell escaping roto.
3. **Búsqueda KRunner**:
   - Texto compuesto solo por espacios (`"   "`) → NO dispara consulta KRunner y mantiene la vista previa visible.
   - Tecleo rápido con cancelación/reemplazo de consulta → solo se muestran resultados correspondientes a la consulta vigente, sin solapamiento visual de delegados.
   - Resultado no-app sin `url` ni `appId` (p. ej. cálculo `2+2=4` o conversor `10 km in m`) → clic izquierdo o `Enter` ejecuta la acción principal de KRunner; clic derecho muestra solo `Ejecutar` y acciones secundarias de KRunner sin errores de propiedades nulas.
4. **Entorno y posicionamiento**:
   - Panel situado en borde inferior, superior, izquierdo o derecho, y monitores con distinta escala/resolución → tanto el Drawer como el menú contextual inline quedan acotados dentro de la geometría disponible de pantalla.
   - Ausencia de `kmenuedit`, ausencia de gestor de tareas compatible (`0` instancias) o fallo al iniciar `KIO::ApplicationLauncherJob` → el applet no se bloquea ni lanza excepciones QML; oculta la acción no disponible o registra error controlado sin colgar la UI.
5. **Cambio dinámico de tema**:
   - Cambio de Brisa claro ↔ Brisa oscuro con el applet cargado → colores y contraste se actualizan automáticamente sin reiniciar `plasmashell`.

---

## 6. Fuera de alcance
- Favoritos o historial de aplicaciones recientes / documentos recientes.
- Vista global de «todas las aplicaciones» (rejilla o lista sin agrupar por categorías).
- Soporte multi-idioma (`translate/`, `contents/locale/`, `.pot`/`.po`) o cambio dinámico de idioma distinto de `es_ES`.
- Soporte para Plasma 5, módulo `CachyOS.UI` o dock externo `macos-dock`.
- Sustitución automática del widget `org.kde.plasma.kicker` del usuario en `~/.config/plasma-org.kde.plasma.desktop-appletsrc` (el usuario añadirá `PlasmaAppDrawer` manualmente; fijar/desfijar lanzadores bajo acción explícita del usuario en `icontasks` sí está dentro del alcance en `RF-09`).
- No borrar ni modificar `kpac` sin confirmación explícita del usuario.
