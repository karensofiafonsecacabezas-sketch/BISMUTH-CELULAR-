# VERITY.MOD (BISMUTH-CELULAR-)

Mod de Geode para Geometry Dash: panel de ajustes (VERITY.MOD) con 8 categorias,
optimizacion de rendimiento, HUD configurable y atajos.

- Mod ID: `bismuth.panel`
- Version: `v1.5.1`
- Geode SDK: 6.1.0
- Geometry Dash: 2.2091 (win/android/mac/ios)
- Dependencia: `geode.node-ids >= v1.23.3`

## Categorias del panel (v1.5.1)
- Global: modo ligero, aviso al cambiar, ahorro en menus/pausa, ocultar boton en pausa, limite de FPS (30/60/120/240), restablecer todo.
- Nivel: confirmar reiniciar, confirmar salir, sin sacudida al terminar, velocidad solo en niveles.
- Jugador: sin particulas, sin efecto de muerte, sin sacudida de camara, sin estela, multiplicador de velocidad (0.10x - 5.00x).
- Bot / Creador / Atajos: reservados para la proxima version.
- Etiquetas: FPS real, reloj, porcentaje, velocidad, tiempo de sesion, porcentaje preciso, version del mod, ocultar etiquetas.
- Interfaz: etiquetas a la derecha / grandes / blancas / translucidas, tamano de interfaz (80/100/120%).

## Compilacion
Se compila en GitHub Actions: workflow `Build Geode Mod` (solo Android64).
El artefacto generado es `VERITY.MOD-v1.5.1`.

El nombre del binario debe ser `bismuth.panel.android64.so` (el `id` de mod.json).
El workflow lo verifica antes de subir el artefacto.

Instalacion: descarga el `.geode` del artefacto e instalalo en el launcher de Geode.

## Nota
La v1.2.0 se probo en Android64. Esta revision no se compilo en local
(sin SDK de Geode en el entorno de trabajo); el build real ocurre en Actions.
.