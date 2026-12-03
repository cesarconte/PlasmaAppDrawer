# Backlog · Hallazgos fuera de alcance

- **BL-01** *(Completado 2026-12-03)*: Script raíz `kpac` eliminado del repositorio con confirmación del usuario.
- **BL-02** *(Completado 2026-12-03)*: Directorio heredado `build/` retirado del seguimiento de Git (`git rm -r --cached build`) y añadido a `.gitignore`.
- **BL-03** *(Corregido en código 2026-12-03; pendiente reinstalación y prueba en vivo)*: Corregida en `src/pinscriptlogic.cpp` la escritura de `launchers` como array JS (`writeConfig("launchers", next)`) + `reloadConfig()` y autorrecuperación de cadenas colapsadas por `.join(",")`. Pendiente reinstalación del usuario y confirmación para restaurar los 10 lanzadores originales en `org.kde.plasma.icontasks`.
