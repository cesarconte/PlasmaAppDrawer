# Backlog · Hallazgos fuera de alcance

- **BL-01** *(Completado 2026-12-03)*: Script raíz `kpac` eliminado del repositorio con confirmación del usuario.
- **BL-02** *(Completado 2026-12-03)*: Directorio heredado `build/` retirado del seguimiento de Git (`git rm -r --cached build`) y añadido a `.gitignore`.
- **BL-03** *(Completado 2026-12-03)*: Corregida en `src/pinscriptlogic.cpp` la escritura de `launchers` como array JS (`writeConfig("launchers", next)`) + `reloadConfig()` y autorrecuperación de cadenas colapsadas; usuario confirmó funcionamiento correcto en vivo («Parece todo correcto ahora»).
