# ADR-0002 · Sistema visual nativo Plasma 6 / Kirigami en sustitución de CachyOS.UI

- **Estado**: Aceptado (2026-12-03)
- **Fecha**: 2026-12-03

## Contexto
13 archivos QML en `contents/ui/` importan `CachyOS.UI` (no disponible en el sistema) y referencian `CachyTheme`, `CachyPalette`, `CachyBadge`, `CachyButton`, `CachyMenu`, `CachyMenuItem`, `CachyMenuSeparator`, `CachyComboBox`, `CachySwitch`, `CachySlider`, `CachySpinBox` y `CachySearchField`. La interfaz debe funcionar nativamente en KDE Plasma 6.8.3 adaptándose a Brisa claro y Brisa oscuro (`RF-01`, `RNF-04`).

## Opciones consideradas
1. **Reemplazar `CachyOS.UI` directamente por controles y tokens semánticos nativos de Plasma 6 (`org.kde.plasma.components 3.0`, `org.kde.plasma.extras`, `org.kde.kirigami`)**:
   - Tokens de color: `Kirigami.Theme.textColor`, `disabledTextColor`, `backgroundColor`, `alternateBackgroundColor`, `highlightColor`, `highlightedTextColor`, `hoverColor`, `focusColor`, con `Kirigami.Theme.colorSet` (`Window`/`View`/`Button`) y `Kirigami.Units`.
   - Controles: `PlasmaExtras.SearchField`, `PlasmaExtras.PlaceholderMessage`, `PlasmaComponents.Button`, `ToolButton`, `ComboBox`, `Switch`, `Slider`, `SpinBox`, `Menu`, `MenuItem`, `MenuSeparator`, `ScrollView`, `Label`, `ToolTip`.
   - Badge compacto nativo: pequeño `Rectangle` estilizado con `Kirigami.Theme.highlightColor` / `highlightedTextColor` dentro del delegado (sin depender de librería externa).
2. **Crear una librería local de componentes QML personalizada imitando `CachyOS.UI`**:
   - Contras: duplica controles estándar de Plasma, introduce deuda de mantenimiento, dificulta seguimiento automático del tema de Plasma y arriesga regresiones de contraste WCAG 2.2 AA o accesibilidad de teclado.

## Decisión
Adoptar la **Opción 1**: sustitución directa por componentes nativos de Plasma 6 y roles semánticos de `Kirigami.Theme` / `Kirigami.Units`, verificados en Plasma 6.8.3, sin capas de compatibilidad ni opacidades bajas sobre texto principal o bordes interactivos.

## Consecuencias
- **Positivas**: integración visual automática con Brisa claro/oscuro y cualquier esquema de Plasma, accesibilidad nativa de foco/teclado, menor tamaño del paquete y `0` errores en `/usr/lib/qt6/bin/qmllint`.
- **Negativas / Trade-offs**: cambio estético respecto a las capturas originales de `CachyOS.UI`, alineado intencionalmente con la estética nativa de Plasma 6.
