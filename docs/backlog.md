# Backlog · Hallazgos fuera de alcance

- **BL-01** *(Completado 2026-12-03)*: Script raíz `kpac` eliminado del repositorio con confirmación del usuario.
- **BL-02** *(Completado 2026-12-03)*: Directorio heredado `build/` retirado del seguimiento de Git (`git rm -r --cached build`) y añadido a `.gitignore`.
- **BL-03** *(Abierto 2026-12-03)*: Investigar y corregir el fallo reportado al reconstruir/fijar iconos en `org.kde.plasma.icontasks` del panel inferior (`src/pinscriptlogic.cpp:160-208` usa cadena con comas sin `reloadConfig()` y puede requerir escritura compatible con `StringList`/recarga en Plasma 6.8), además de ofrecer la restauración de los 10 lanzadores originales del panel tras confirmación del usuario.
