# Guía de uso del buscador de PlasmaAppDrawer

El buscador integrado de **PlasmaAppDrawer** se apoya directamente en el motor **KRunner** de KDE Plasma (`KRunner::RunnerManager`, hasta `50` resultados ordenados por relevancia con actualización automática tras `60 ms`).

> [!TIP]
> **Truco integrado:** escribe **`?`** o **`ayuda`** en la barra de búsqueda del cajón para consultar en vivo los complementos activos y su sintaxis en tu sistema.

---

## 1. Aplicaciones, ajustes y herramientas de escritorio

| Qué quieres hacer | Qué escribir (ejemplos) | Complemento KRunner |
| --- | --- | --- |
| Buscar y abrir aplicaciones | `firefox`, `dolphin`, `editor` | `krunner_services` |
| Abrir módulos de Preferencias del sistema o Centro de información | `pantalla`, `audio`, `energía`, `teclado` | `krunner_systemsettings` |
| Buscar software instalable (AppStream / Discover) | `gimp`, `inkscape`, `vlc` | `krunner_appstream` |
| Listar o abrir perfiles de **Konsole** | `konsole`, `konsole <nombre>` | `krunner_konsoleprofiles` |
| Listar o abrir sesiones de **Kate** | `kate`, `kate <sesión>` | `krunner_katesessions` |
| Buscar libretas de **Marknote** | `<nombre de libreta>` | `Marknote` |
| Buscar atajos globales y disparar su acción | `<nombre del atajo>` | `krunner_keys` |

---

## 2. Archivos, carpetas y ubicaciones

| Qué quieres hacer | Qué escribir (ejemplos) | Complemento KRunner |
| --- | --- | --- |
| Buscar archivos por nombre o contenido (indexador Baloo) | `factura`, `informe pdf` | `baloosearch` |
| Abrir documentos usados recientemente | `<nombre del documento>` | `krunner_recentdocuments` |
| Abrir carpetas locales, rutas directas o URLs | `/home/cesar/Proyectos`, `~/Descargas`, `https://…` | `locations` |
| Listar o abrir marcadores de **Lugares** en Dolphin | `lugares`, `Descargas`, `Papelera` | `krunner_placesrunner` |

> [!TIP]
> Para consultar esta misma guía en cualquier momento desde el cajón, escribe o pega `/home/cesar/Proyectos/PlasmaAppDrawer/docs/guia-buscador.md` (o busca `guia-buscador`).

---

## 3. Cálculos, conversiones, fecha/hora y utilidades

| Qué quieres hacer | Qué escribir (ejemplos) | Complemento KRunner |
| --- | --- | --- |
| Calculadora científica básica (`+`, `-`, `*`, `/`, `!`, `^`) | `2+2*15`, `=sqrt(144)`, `5!`, `2^10`, `45*1.21=` | `calculator` |
| Conversor de unidades y divisas (`>`, `a`, `como`, `en`) | `100 km en millas`, `25 C en F`, `50 eur en usd`, `4 GiB a MB` | `unitconverter` |
| Fecha y hora local o conversión entre zonas horarias | `fecha`, `hora`, `fecha Tokyo`, `hora Madrid`, `18:00 Madrid en New York` | `org.kde.datetime` |
| Consultar o activar/detener temporizadores y alarmas (**Reloj**) | `timer`, `alarm`, `<nombre>` | `kclock` |
| Previsualizar un color (hexadecimal, SVG, `rgb`, `rgba`) | `#3daee9`, `crimson`, `rgb(61,174,233)`, `rgba(0,0,0,128)` | `krunner_colors` |
| Insertar o copiar caracteres Unicode especiales | `#20ac`, `#00a9` | `krunner_charrunner` |
| Comprobar la ortografía de una palabra | `ortografía <palabra>` | `krunner_spellcheck` |
| Consultar la definición en diccionario | `definir <palabra>` | `krunner_dictionary` |

---

## 4. Navegador y búsqueda web

| Qué quieres hacer | Qué escribir (ejemplos) | Complemento KRunner |
| --- | --- | --- |
| Buscar directamente en motores web con palabra clave | `g:kde plasma`, `wp:wayland`, `yt:concierto`, `duckduckgo:linux`, `yahoo:…`, `!duckduckgo rust` | `krunner_webshortcuts` |
| Buscar y activar pestañas abiertas del navegador | `<título o URL de la pestaña>` | `browsertabs` |
| Buscar páginas en el historial del navegador | `<título o URL visitada>` | `browserhistory` |
| Listar o abrir marcadores del navegador | `marcadores`, `<nombre del marcador>` | `krunner_bookmarksrunner` |

---

## 5. Ventanas, escritorios y actividades

| Qué quieres hacer | Qué escribir (ejemplos) | Complemento KRunner |
| --- | --- | --- |
| Listar todas las ventanas abiertas | `window` | `windows` |
| Buscar ventana concreta o actuar sobre ella (`activate`, `close`, `min`, `max`, `fullscreen`, `shade`, `keep above`, `keep below`) | `close firefox`, `min konsole`, `<título de ventana>` | `windows` |
| Listar escritorios virtuales o cambiar a uno | `desktop`, `<nombre del escritorio>` | `windows` |
| Listar y cambiar entre actividades de Plasma | `<nombre de actividad>` | `org.kde.activities2` |

---

## 6. Sistema, sesión, energía y comandos

| Qué quieres hacer | Qué escribir (ejemplos) | Complemento KRunner |
| --- | --- | --- |
| Ejecutar un comando o programa directamente | `htop`, `plasmashell --version` | `krunner_shell` |
| Terminar una aplicación en ejecución | `matar firefox` | `krunner_kill` |
| Acciones de sesión de escritorio | `bloquear`, `bloquear pantalla`, `cerrar sesión`, `cambiar usuario` | `krunner_sessions` |
| Energía y brillo de pantalla | `suspender`, `brillo de la pantalla 50`, `reducir el brillo de la pantalla` | `krunner_powerdevil` |
| Abrir consolas interactivas de depuración (Plasma / KWin) | `consola de escritorio`, `consola wm` | `krunner_plasma-desktop` |
| Buscar contactos locales (PIM) | `<nombre de contacto>` | `krunner_pimcontacts` |

---

## 7. Atajos de teclado y acciones en la interfaz del cajón

- **`Meta` o clic en el icono del panel**: abre o cierra el cajón; al abrirlo, el cursor entra directamente en la barra de búsqueda.
- **Escribir cualquier consulta**: cambia automáticamente de la vista de Biblioteca a la lista de resultados (`Mejor resultado` arriba).
- **`Intro` / `Enter`**: ejecuta el resultado resaltado (o el primero de la lista si sigues escribiendo en la barra).
- **`Flecha abajo` / `Flecha arriba`**: mueve la selección entre la barra de búsqueda y cada resultado de la lista.
- **Botones de acción en línea** (iconos a la derecha de cada fila): ejecutan acciones secundarias de KRunner (por ejemplo, copiar resultado calculado o activar una ventana/acción extra sin abrir menú).
- **Clic derecho**, tecla **`Menú`** o **`Shift+F10`**: abre el menú contextual del resultado con las acciones disponibles según el tipo:
  - *Abrir* (apps o archivos locales) o *Ejecutar* (comandos/calculadoras/acciones).
  - *Fijar en el panel* / *Desfijar del panel* (en aplicaciones, integrado con `org.kde.plasma.icontasks`).
  - *Mostrar en el gestor de archivos* (en rutas o archivos `.desktop` locales).
  - *Acciones rápidas (.desktop Jump Lists)* y acciones secundarias de KRunner.
  - *Editar aplicaciones…* (abre `kmenuedit` si está disponible).
- **`Esc`** (orden de prioridad exacto):
  1. Cierra el menú contextual si está abierto.
  2. Limpia la búsqueda actual y vuelve a la Biblioteca.
  3. Si estabas dentro de una categoría expandida, vuelve a la Biblioteca.
  4. Cierra el cajón.

---

## 8. Personalizar qué complementos participan

Como **PlasmaAppDrawer** comparte la configuración global de KRunner, puedes activar, desactivar o ajustar la prioridad de cualquier complemento desde:

> **Preferencias del sistema → Búsqueda → Búsqueda de Plasma**
