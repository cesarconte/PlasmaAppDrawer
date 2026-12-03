# Intent · PlasmaAppDrawer

## Problema
`PlasmaAppDrawer` no carga ni es utilizable en KDE Plasma 6.8.3 estándar porque 13 archivos QML importan un módulo inexistente en el sistema (`CachyOS.UI`), invoca un binario externo inexistente (`macos-dock-pin`), oculta su icono en el panel, presenta acciones contextuales rotas o incompletas y arrastra código y configuraciones huérfanas.

## Usuario y valor
Usuario de escritorio KDE Plasma 6.8.3 (CachyOS Linux) que necesita un lanzador estilo App Drawer / App Library rápido, ligero y visualmente coherente con Plasma nativo en español de España (`es_ES`), accesible desde su panel inferior (junto a `org.kde.plasma.icontasks`) y mediante la tecla `Meta`, con biblioteca por categorías y buscador unificado KRunner.

## Objetivos medibles
- **Métrica principal**: Instalación funcional y carga limpia en Plasma 6.8.3 sin errores QML/C++, con el 100 % de los flujos críticos verificados (apertura desde icono de panel y tecla `Meta`, navegación y lanzamiento por categorías, búsqueda y acciones KRunner, acciones contextuales incluido fijar/desfijar en `org.kde.plasma.icontasks`, y diálogo de configuración).
- **Métricas de resguardo**:
  - `0` referencias activas a `CachyOS.UI` y `macos-dock-pin`.
  - `0` sondeos, temporizadores activos ni subprocesos en segundo plano cuando el drawer está cerrado.
  - Cobertura de ramas en lógica de negocio C++ ≥ 80 % y `0` errores de compilación/`qmllint`.
  - Desinstalación / *rollback* verificados sin residuos ni impacto en el panel del usuario.

## No-objetivos
- Sección o modelo de Favoritos.
- Vista global de «todas las aplicaciones» (ni en rejilla ni en lista plana).
- Internacionalización multi-idioma ni catálogos de traducción (solo español de España `es_ES`).
- Compatibilidad con Plasma 5, `CachyOS.UI` o `macos-dock`.
- Modificación automática de la configuración del panel del usuario (el usuario añadirá el widget manualmente).
- Publicación en KDE Store o empaquetado de distribución.

## Restricciones
- Entorno destino: KDE Plasma 6.8.3 / Qt 6 / KF6 en CachyOS Linux.
- Idioma único: español de España (`es_ES`).
- Estilo nativo de Plasma (adaptado a tema claro y oscuro) maximizando UX/UI, simplicidad, velocidad de ejecución y economía de recursos.
- Eliminar todo archivo y código que quede huérfano tras quitar Favoritos, «todas las aplicaciones» e internacionalización.
- Icono lanzador visible en el panel inferior usando `applications-all-symbolic` por defecto (configurable).
- Apertura por clic en el icono del panel y atajo con la tecla `Meta` (además de atajo global configurable).
- Fijar/desfijar aplicaciones usando el mecanismo nativo de Plasma integrado con `org.kde.plasma.icontasks`.
- Confirmación explícita del usuario antes de acciones con `sudo` o borrado de artefactos ajenos (`kpac`).

## Riesgos
- Diferencias entre herramientas de prueba (`plasmoidviewer`) y una sesión real de `plasmashell` (posicionamiento en Wayland y sincronización con `org.kde.plasma.icontasks`).
- Carga del plugin QML C++ (`org.cesar.plasmaappdrawer`) según ubicación de instalación (`~/.local` vs `/usr`).
- Uso heredado de `Plasma5Support` y concatenación insegura en `bash -c`.

## Supuestos confirmados (0 abiertos)
1. Idioma exclusivo: español de España (`es_ES`), sin i18n multi-idioma.
2. Eliminación completa de archivos y código huérfanos.
3. Apertura mediante clic en el icono del panel y botón `Meta` (más atajo global configurable).
4. Flujo Git local con commits convencionales y sin push remoto salvo solicitud expresa.
5. Evaluación técnica de instalación (`/usr` vs `~/.local`) en Fase 2; cualquier `sudo` requerirá confirmación.
6. Artefactos previos en raíz (`kpac`, `build/` heredado) no se alteran sin preguntar antes al usuario.
