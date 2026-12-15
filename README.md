# VERITY.MOD

Panel de ajustes y optimización de rendimiento para Geometry Dash, hecho con Geode.

Abre el panel desde el botón naranja del menú principal o de la pausa. Todo se configura
desde una interfaz por pestañas y los cambios se aplican al instante.

## Categorías del panel (v1.5.0)

Ocho pestañas, igual que en el vídeo de referencia:

1. **Global** — modo ligero (desactiva a la vez partículas, efecto de muerte, sacudida y
   estela), avisar al cambiar ajustes, guardar el estado del menú, guardar el estado de la
   pausa, ocultar el botón en pausa, confirmar reinicio, confirmar salida, sin sacudida al
   terminar y topes de FPS (30 / 60 / 120 / 240).
2. **Nivel** — ajustar la velocidad del juego (10x-300x, con `-` y `+`), limitar la velocidad
   solo dentro de niveles, y los interruptores de rendimiento (sin partículas, sin efecto de
   muerte, sin sacudida de cámara, sin estela).
3. **Jugador** — reservado: llega en la próxima versión.
4. **Bot** — reservado: llega en la próxima versión.
5. **Creador** — reservado: llega en la próxima versión.
6. **Etiquetas** — mostrar el porcentaje, mostrar los FPS, el reloj, la velocidad actual y el
   tiempo de sesión.
7. **Atajos** — reservado: llega en la próxima versión.
8. **Interfaz** — estilo de etiquetas (normal / grande / blanco / atenuado), escala del panel
   (80% / 100% / 120%) y ocultar el HUD.

Además: botón **Restablecer todo** que borra todas las claves guardadas.

Las categorías reservadas (Jugador, Bot, Creador, Atajos) no activan hooks todavía, para no
romper niveles con la versión actual.

## Instalación

1. Instala Geode en Geometry Dash.
2. Descarga el `.geode` desde la pestaña **Actions** de este repositorio (artefacto
   `VERITY.MOD-v1.5.0`).
3. Coloca el archivo en la carpeta `geode/mods` del juego.
4. Reinicia Geometry Dash.

## Estado

Versión v1.5.0. La v1.2.0 se probó en Android64. Esta revisión **no se compiló en local**
(no hay SDK de Geode en el entorno donde se editó): la compila GitHub Actions al subirla.
Compilación automática vía GitHub Actions.