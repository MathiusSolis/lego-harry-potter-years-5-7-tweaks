# lego-harry-potter-years-5-7-tweaks

> **Hecho con IA.** Todo lo técnico de este repositorio lo hizo Claude, el asistente de IA de Anthropic: la
> ingeniería inversa, el código y la documentación. Trabajamos juntos sobre el juego en vivo: yo probé cada paso y
> decidí cómo tenía que quedar, y el resultado es el que buscaba. No revisé el código en detalle; soy programador,
> pero no especialista en bajo nivel/x86 ni en modding de juegos. Por eso dejé aquí todo lo necesario para comprobar,
> recompilar o mejorar el trabajo, por si alguien con esa experiencia quiere revisarlo o llevarlo más lejos. Ver
> [docs/RESEARCH.md](docs/RESEARCH.md) (en inglés).

[English](README.md) · **Español**

**lego-harry-potter-years-5-7-tweaks** es un mod para **LEGO Harry Potter: Years 5-7** (PC, el juego original de 2011,
`harry2.exe`). Por ahora quita los **tirones** que el juego tiene prácticamente en todas partes cuando juegas a más de
30 FPS.

Es para el juego original, no para la versión incluida en LEGO Harry Potter Collection (ver
[LEGO Harry Potter Collection](#lego-harry-potter-collection)).

Es el comienzo del mod: más adelante se sumarán otras mejoras, como la corrección para pantallas panorámicas.

## Qué corrige

### Tirones (stuttering)

> [!NOTE]
> **Los tirones no tienen que ver con la tasa de FPS en sí**, sino con cómo trabaja el juego por dentro: su limitador
> de FPS baja el objetivo mientras se carga algo, y la preparación de los shaders le quita el procesador al resto. Eso
> es lo que corrige el mod. Juegues a 60, a 200 o a 400 FPS, ocurren igual; solo que mientras más alta es la tasa, más
> se notan.
>
> Probado entre 60 y 120 FPS. A tasas mayores debería funcionar igual, siempre que el juego las soporte: no conocemos
> un límite documentado, y si alguna tasa muy alta da problemas, dependerá del juego y no de esta corrección.

#### Tirones cada pocos segundos

Mientras juegas, el juego va cargando cosas en segundo plano. El problema está en el limitador de FPS del propio
juego: **mientras se está cargando algo, cambia su objetivo a 60 FPS, y en la práctica a 30**. Así que cada pocos
segundos el juego cae a 30 por un momento y vuelve a subir. Eso se siente como tirones constantes, y mientras más alta
sea tu tasa de FPS, más se nota: si juegas a 120, por ejemplo, pasa de 120 a 30 de golpe.

El mod hace que el limitador ya no cambie su objetivo durante las cargas. La carga sigue igual; solo que el juego ya no
se frena mientras tanto.

#### Tirones la primera vez que pasas por un lugar

El juego prepara sus shaders (los pequeños programas que le dicen a la tarjeta de video cómo dibujar cada material o
efecto) mientras juegas, la primera vez que necesita cada uno. Después los guarda, y por eso los tirones no vuelven
cuando pasas de nuevo por el mismo lugar.

Los prepara con hasta 8 hilos a la vez, pero además **amarra su hilo principal a un solo procesador**. Cuando esos hilos
ocupan los procesadores, el hilo principal tiene que esperar su turno, y la imagen da tirones aunque el juego casi no
tenga trabajo que hacer.

El mod reparte los procesadores: la mitad para preparar shaders y la otra mitad para el hilo principal. Los shaders se
siguen preparando casi a la misma velocidad, pero ya no estorban al juego.

#### Resultados

Medido a 120 FPS en Linux (Proton), en la misma parte del juego y, en el caso de los shaders, sin ninguno guardado de
antes:

| | Juego original | Con el mod |
|---|---|---|
| FPS mientras se carga algo | 40 FPS | 120 FPS |
| Fotogramas lentos (más de 12 ms) mientras se preparan shaders | 8,9 % | 0,08 % |
| Fotograma más lento mientras se preparan shaders | 35 ms | 19 ms |

Todavía puede aparecer algún tirón aislado, normalmente tan pequeño que no se nota.

## Próximamente

- Corrección para pantallas panorámicas (de 16:9 a 32:9): se rompen algunos elementos, como el icono del 100 %, los
  iconos en mosaico de los personajes u objetos que necesitas y el contador de studs al terminar un nivel.
- Un menú dentro del juego para activar y desactivar cada corrección.
- Un ajuste del **campo de visión (FOV)** de la cámara. En pantallas muy panorámicas el juego puede sentirse como
  con zoom; el ajuste de FOV aleja un poco la cámara para que veas más a tu alrededor.

## LEGO Harry Potter Collection

La versión Collection también sufre tirones por los shaders, pero este mod no funciona con ella: esa versión usa
DirectX 12, que maneja los shaders de otra forma. Tiene su propio mod,
[lego-harry-potter-collection-tweaks](https://github.com/MathiusSolis/lego-harry-potter-collection-tweaks), por ahora solo probado en Years 1-4.

## Versiones de las tiendas

El objetivo es que funcione con las versiones de **GOG** y de **Steam**. Por ahora solo está probado con la de GOG, con
este ejecutable exacto:

| | |
|---|---|
| Versión | GOG 1.0 (17967) |
| Archivo | `harry2.exe`, 16.754.176 bytes |
| Compilado | 20 de octubre de 2011 (marca de tiempo PE `0x4EA05B7A`) |
| SHA-256 | `0159f149aee484bd2076a312716dcd19e10993062875fd172714b0ef9598f1ff` |

El mod **no usa posiciones fijas del ejecutable**: al arrancar busca el código que tiene que corregir por su forma (su
"huella" de bytes) y lo parchea esté donde esté. Si una huella no aparece, esa corrección no se aplica y el registro lo
indica. Por eso debería funcionar con la versión de Steam, o con cualquier otra, siempre que el código que corrige sea
el mismo. Con la de Steam queda algo por comprobar: si su ejecutable está cifrado, puede que la corrección de los
shaders no se aplique.

Si no es así, el código está abierto: las direcciones y cómo se encontró cada una están en
[docs/RESEARCH.md](docs/RESEARCH.md) (en inglés), así que se puede adaptar, a mano o con ayuda de una IA.

## Instalación

Por ahora no hay releases para descargar: hay que compilarlo (ver
[Compilar desde el código fuente](#compilar-desde-el-código-fuente)). Más adelante se publicarán releases listas para
usar.

Requisitos:
- LEGO Harry Potter: Years 5-7 (ver [Versiones de las tiendas](#versiones-de-las-tiendas)).
- Un cargador de ASI: [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader), compilación Win32,
  renombrado a **`dinput8.dll`** (el juego carga DirectInput 8).

Pasos:
1. Copia `dinput8.dll`, `LegoHarryPotterYears57Tweaks.asi` y `LegoHarryPotterYears57Tweaks.ini` a la carpeta del juego,
   junto a `harry2.exe`.
2. **Linux / Steam Deck (Proton):** Wine solo usa un `dinput8.dll` propio si se lo indicas.
   - En Lutris: configuración del juego → Opciones del ejecutor → Anular DLLs, con la clave `dinput8` y el valor `n,b`.
   - En Steam, agrega esto a las opciones de lanzamiento del juego:
     ```
     WINEDLLOVERRIDES="dinput8=n,b" %command%
     ```
3. Inicia el juego. Junto al `.asi` aparece `LegoHarryPotterYears57Tweaks.log`, por ejemplo:
   ```
   LegoHarryPotterYears57Tweaks 0.1
   Shader stutter fix: on (workers: 0x005919B0)
   Stutter fix: on (frame limiter found at 0x004B4310)
   ```

Para desinstalarlo, borra `LegoHarryPotterYears57Tweaks.asi`.

## Configuración (`LegoHarryPotterYears57Tweaks.ini`)

```ini
[LegoHarryPotterYears57Tweaks]
FixStutter = on
FixShaderStutter = on
```

| Clave | Significado |
|---|---|
| `FixStutter` | `on` (por defecto): el juego ya no baja a 30 FPS mientras carga en segundo plano. `off`: como el juego original. |
| `FixShaderStutter` | `on` (por defecto): preparar los shaders ya no le quita procesador al hilo principal. Necesita al menos 4 procesadores (hilos). `off`: como el juego original. |

## Compilar desde el código fuente

En Arch / CachyOS:

```sh
sudo pacman -S mingw-w64-gcc
make          # genera LegoHarryPotterYears57Tweaks.asi
```

En otros sistemas sirve cualquier toolchain MinGW-w64 de 32 bits (`i686-w64-mingw32-gcc`).

## Cómo funciona (versión corta)

- Los `.asi` son DLL de Windows normales con otra extensión. El juego carga el cargador de ASI (`dinput8.dll`) como
  si fuera DirectInput, y el cargador carga todos los `.asi` de la carpeta.
- En el limitador, el salto que se salta la regla de carga pasa a ser incondicional (un byte, `74` → `EB`). En el
  exe de GOG está en `0x4B4316`.
- Para los shaders, el mod intercepta dos funciones de Windows que usa el juego: `CreateThread`, para mandar los hilos
  que preparan shaders a la mitad superior de los procesadores, y `SetThreadAffinityMask`, para que el hilo principal
  tenga toda la mitad inferior en vez de un solo procesador.

La historia completa está en [docs/RESEARCH.md](docs/RESEARCH.md) (en inglés).

## Errores y colaboración

Si encuentras un error, algo que no funciona bien o un problema nuevo del juego, por ejemplo a tasas de FPS altas, abre
un [issue](https://github.com/MathiusSolis/lego-harry-potter-years-5-7-tweaks/issues) en este repositorio. Ayuda mucho que indiques:
- en qué nivel y en qué momento ocurre;
- a cuántos FPS juegas, y si es en Windows o Linux;
- si también pasa sin el mod;
- el archivo de registro del mod (`LegoHarryPotterYears57Tweaks.log`).

Si quieres corregirlo tú, las pull requests son bienvenidas. La idea es reunir las mejoras aquí, para que les sirvan a
todos.

## Relacionado

El mismo tipo de correcciones para otros juegos LEGO:
- LEGO Star Wars (2005): [lsw-tweaks](https://github.com/MathiusSolis/lsw-tweaks).
- LEGO Star Wars II: [trilogy-tweaks](https://github.com/MathiusSolis/trilogy-tweaks).
- LEGO Star Wars: The Complete Saga: [complete-tweaks](https://github.com/MathiusSolis/complete-tweaks).
- LEGO Pirates of the Caribbean: [pirates-tweaks](https://github.com/MathiusSolis/pirates-tweaks).
- LEGO Indiana Jones: The Original Adventures: [indy-tweaks](https://github.com/MathiusSolis/indy-tweaks).
- LEGO Indiana Jones 2: The Adventure Continues: [indy-adventures-tweaks](https://github.com/MathiusSolis/indy-adventures-tweaks).
- LEGO Batman 2: DC Super Heroes: [lego-batman2-tweaks](https://github.com/MathiusSolis/lego-batman2-tweaks).
- The LEGO Movie Videogame: [lego-movie-tweaks](https://github.com/MathiusSolis/lego-movie-tweaks).
- LEGO Jurassic World: [lego-jurassic-world-tweaks](https://github.com/MathiusSolis/lego-jurassic-world-tweaks).
- LEGO Marvel's Avengers: [lego-marvel-avengers-tweaks](https://github.com/MathiusSolis/lego-marvel-avengers-tweaks).
- LEGO Marvel Super Heroes: [lego-marvel-super-heroes-tweaks](https://github.com/MathiusSolis/lego-marvel-super-heroes-tweaks).
- LEGO Harry Potter Collection: [lego-harry-potter-collection-tweaks](https://github.com/MathiusSolis/lego-harry-potter-collection-tweaks).

## Créditos

- [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader), de ThirteenAG.
- Herramientas: capstone, Linux `perf`, GNU binutils / MinGW-w64.

## Licencia

GPL-3.0-only, ver [LICENSE](LICENSE). LEGO, Harry Potter y el juego pertenecen a sus respectivos dueños. Este
repositorio no contiene archivos del juego.
