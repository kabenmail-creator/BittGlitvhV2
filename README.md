# GLITCH BOY OS — BittBoy Lite

Port nativo en C + SDL 1.2 para una consola ARM9 con pantalla 320×240. Este repositorio contiene el código fuente, la compilación cruzada reproducible mediante GitHub Actions y los ficheros de integración con GMenu2X.

> **Estado:** primera versión jugable. Incluye el menú del sistema, dos cartuchos (`VIPER.SYS` y `PING.EXE`), efectos de glitch, sonido sintetizado y guardado local de récords. La compatibilidad final depende del firmware y del mapeo real de botones de cada BittBoy Lite; hay que probar el binario en la consola antes de darla por validada.

## Contenido

- `src/main.c` — aplicación C/SDL 1.2, renderizado 320×240 RGB565 y dos juegos.
- `Makefile` — compilación nativa para PC si SDL 1.2 está instalado.
- `.github/workflows/build-bittboy.yml` — toolchain ARMv5TE soft-float, SDL 1.2 estática y artefacto `glitchboy`.
- `sd_card_main/` — lanzador e iconos para copiar a la partición `main` de la microSD.

## Compilar

### Automático (recomendado)

1. Abre la pestaña **Actions** del repositorio.
2. Ejecuta **Build GLITCH BOY for BittBoy Lite** con `Run workflow`, o haz un push a `main`.
3. Espera a que termine el trabajo `build-bittboy`.
4. Descarga el artefacto **glitchboy-bittboy**. Contiene el ejecutable ARM `glitchboy`.

### En PC

Necesitas un compilador C, `make` y las cabeceras/librerías de SDL 1.2:

```sh
make
./glitchboy
```

## Instalar en la microSD

1. Haz una copia de seguridad de la tarjeta.
2. Extrae `BittGlitch_SD_Card.zip` (o copia `sd_card_main/` de este repositorio).
3. Copia el contenido de `sd_card_main/` dentro de la partición `main`, conservando las carpetas `apps/` y `gmenu2x/`.
4. Copia el ejecutable descargado de Actions a `main/apps/glitchboy/glitchboy` (sin extensión).
5. Expulsa la tarjeta de forma segura e inicia la consola.

El lanzador añade una sección **GLITCH BOY OS** a GMenu2X. El guardado `scores.dat` se crea en el directorio de trabajo desde el que se inicia el programa; si el firmware inicia la aplicación desde una ruta no escribible, los récords no persistirán.

## Controles

### Teclado para pruebas en PC

- Flechas o WASD: dirección/navegación.
- Z o Ctrl izquierdo: A.
- X, Espacio o Alt izquierdo: B / glitch manual.
- Enter: Start / confirmar.
- Escape: Select / volver.
- Ctrl derecho: salir.

### Joystick SDL

Se detecta el primer joystick SDL disponible. Mapeo predeterminado: ejes 0/1 o hat para la cruceta; botón 0=A, 1=B, 6=Select, 7=Start y 8=Menu/salir. Los índices pueden variar según el firmware/controlador; si no coinciden con tu consola, habrá que ajustar `joy_set_hat` y el `switch` de `SDL_JOYBUTTONDOWN` en `src/main.c` tras comprobar el orden real.

- En el menú: izquierda/derecha cambia de cartucho; A/Start inicia.
- En partida: Start abre pausa; A confirma; B cierra pausa o activa el glitch según el juego.
- Select vuelve al menú desde una partida; Menu sale de la aplicación.

## Compatibilidad y diagnóstico

- Arquitectura objetivo del workflow: ARMv5TE / ARM926EJ-S, ABI soft-float, binario enlazado estáticamente con SDL 1.2.
- El workflow compila SDL con framebuffer (`fbcon`) y audio OSS. El firmware debe exponer esos dispositivos y ser compatible con esa ABI.
- Si arranca pero no hay imagen, prueba el controlador de vídeo SDL disponible en tu firmware. Si hay imagen pero no responde la cruceta, revisa el mapeo de joystick descrito arriba.
- La compilación correcta en GitHub Actions no sustituye la prueba física en la consola.

## Licencia

MIT. Consulta `LICENSE`.