# lego-harry-potter-years-5-7-tweaks

> **Made with AI.** All the technical work in this repository was done by Claude, Anthropic's AI assistant: the
> reverse engineering, the code and the documentation. We worked on the live game together: I tested every step and
> decided how it had to turn out, and the result is what I was after. I did not review the code in detail; I am a
> programmer, but not a specialist in low-level/x86 or game modding. That is why I left everything needed to check,
> rebuild or improve the work here, in case someone with that experience wants to review it or take it further. See
> [docs/RESEARCH.md](docs/RESEARCH.md).

**English** · [Español](README.es.md)

**lego-harry-potter-years-5-7-tweaks** is a mod for **LEGO Harry Potter: Years 5-7** (PC, the original 2011 game,
`harry2.exe`). For now it removes the **hitches** the game has practically everywhere when you play above 30 fps.

It is for the original game, not for the version included in LEGO Harry Potter Collection (see
[LEGO Harry Potter Collection](#lego-harry-potter-collection)).

This is where the mod starts: more improvements will follow, such as a fix for wide screens.

## What it fixes

### Stuttering

> [!NOTE]
> **The hitches have nothing to do with the frame rate itself**, but with how the game works inside: its frame limiter
> lowers its target while something loads, and preparing the shaders takes the processor away from the rest. That is
> what the mod fixes. Whether you play at 60, 200 or 400 fps, they happen just the same; only that the higher the
> rate, the more you notice them.
>
> Tested between 60 and 120 fps. At higher rates it should work just the same, as long as the game supports them: we
> know of no documented limit, and if some very high rate causes problems, that will depend on the game and not on
> this fix.

#### Hitches every few seconds

While you play, the game keeps loading things in the background. The problem is in the game's own frame limiter:
**while something is loading, it switches its target to 60 fps, and in practice to 30**. So every few seconds the game
drops to 30 for a moment and climbs back up. That feels like constant hitches, and the higher your frame rate, the
more you notice it: if you play at 120, for example, it goes from 120 to 30 all of a sudden.

The mod makes the limiter keep its target while loading. Loading works just the same; the game simply no longer slows
down meanwhile.

#### Hitches the first time you go through a place

The game prepares its shaders (the small programs that tell the graphics card how to draw each material or effect)
while you play, the first time it needs each one. Then it saves them, which is why the hitches do not come back when you
go through the same place again.

It prepares them on up to 8 threads at once, but it also **ties its main thread to a single processor**. When those
threads fill the processors, the main thread has to queue for its turn, and the picture hitches even though the game has
hardly any work to do.

The mod shares out the processors: half of them for preparing shaders and the other half for the main thread. The
shaders are still prepared at almost the same speed, but they no longer get in the way of the game.

#### Results

Measured at 120 fps on Linux (Proton), in the same part of the game and, for the shaders, with none of them saved
beforehand:

| | Original game | With the mod |
|---|---|---|
| Frame rate while something loads | 40 fps | 120 fps |
| Slow frames (over 12 ms) while shaders are prepared | 8.9 % | 0.08 % |
| Longest frame while shaders are prepared | 35 ms | 19 ms |

There can still be the odd isolated hitch, usually too small to notice.

## Coming later

- A fix for wide screens (16:9 up to 32:9): some elements break, such as the 100 % icon, the mosaic icons of the
  characters or objects you need, and the stud counter at the end of a level.
- An in-game menu to turn each fix on and off.
- A **camera field-of-view (FOV)** setting. On very wide screens the game can feel zoomed in; the FOV setting
  pulls the camera back a little so you see more around you.

## LEGO Harry Potter Collection

The Collection version also hitches because of its shaders, but this mod does not work with it: that version uses
DirectX 12, which handles shaders in a different way. It has its own mod,
[lego-harry-potter-collection-tweaks](https://github.com/MathiusSolis/lego-harry-potter-collection-tweaks), for now only tested with Years 1-4.

## Store versions

The goal is for it to work with both the **GOG** and the **Steam** versions. For now it has only been tested with the
GOG one, this exact executable:

| | |
|---|---|
| Version | GOG 1.0 (17967) |
| File | `harry2.exe`, 16,754,176 bytes |
| Built | 20 October 2011 (PE timestamp `0x4EA05B7A`) |
| SHA-256 | `0159f149aee484bd2076a312716dcd19e10993062875fd172714b0ef9598f1ff` |

The mod **does not use fixed positions in the executable**: at start-up it looks for the code it has to fix by its
shape (its byte "fingerprint") and patches it wherever it is. If a fingerprint is not found, that fix is not applied and
the log says so. So it should work with the Steam version, or any other, as long as the code it fixes is the same. One thing
still has to be checked with the Steam one: if its executable is encrypted, the shader fix may not be applied.

If it does not, the code is open: the addresses and how each one was found are in
[docs/RESEARCH.md](docs/RESEARCH.md), so it can be adapted, by hand or with the help of an AI.

## Installation

There are no releases to download yet, so for now you have to build it from source (see
[Building from source](#building-from-source)). Ready-to-use releases are planned.

Requirements:
- LEGO Harry Potter: Years 5-7 (see [Store versions](#store-versions)).
- An ASI loader: [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader), Win32 build, renamed to
  **`dinput8.dll`** (the game loads DirectInput 8).

Steps:
1. Copy `dinput8.dll`, `LegoHarryPotterYears57Tweaks.asi` and `LegoHarryPotterYears57Tweaks.ini` into the game folder, next to
   `harry2.exe`.
2. **Linux / Steam Deck (Proton):** Wine only uses a native `dinput8.dll` if you tell it to.
   - In Lutris: game settings → Runner options → DLL overrides, with key `dinput8` and value `n,b`.
   - In Steam, add this to the game's launch options:
     ```
     WINEDLLOVERRIDES="dinput8=n,b" %command%
     ```
3. Start the game. `LegoHarryPotterYears57Tweaks.log` appears next to the `.asi`, for example:
   ```
   LegoHarryPotterYears57Tweaks 0.1
   Shader stutter fix: on (workers: 0x005919B0)
   Stutter fix: on (frame limiter found at 0x004B4310)
   ```

To uninstall, delete `LegoHarryPotterYears57Tweaks.asi`.

## Settings (`LegoHarryPotterYears57Tweaks.ini`)

```ini
[LegoHarryPotterYears57Tweaks]
FixStutter = on
FixShaderStutter = on
```

| Key | Meaning |
|---|---|
| `FixStutter` | `on` (default): the game no longer drops to 30 fps while it loads in the background. `off`: as the original game. |
| `FixShaderStutter` | `on` (default): preparing shaders no longer takes processor time away from the main thread. It needs at least 4 processors (threads). `off`: as the original game. |

## Building from source

On Arch / CachyOS:

```sh
sudo pacman -S mingw-w64-gcc
make          # builds LegoHarryPotterYears57Tweaks.asi
```

Any i686 MinGW-w64 toolchain (`i686-w64-mingw32-gcc`) works on other systems.

## How it works (short version)

- `.asi` files are ordinary Windows DLLs with another extension. The game loads the ASI loader (`dinput8.dll`) as if
  it were DirectInput, and the loader loads every `.asi` in the folder.
- In the limiter, the jump that skips the loading rule is made unconditional (one byte, `74` → `EB`). In the GOG
  exe it is at `0x4B4316`.
- For the shaders, the mod intercepts two Windows functions the game uses: `CreateThread`, to send the threads that
  prepare shaders to the upper half of the processors, and `SetThreadAffinityMask`, so that the main thread gets the
  whole lower half instead of a single processor.

The full story is in [docs/RESEARCH.md](docs/RESEARCH.md).

## Bugs and contributing

If you find a bug, something that does not work well or a new problem in the game, for example at high frame rates, open
an [issue](https://github.com/MathiusSolis/lego-harry-potter-years-5-7-tweaks/issues) in this repository. It helps a lot to say:
- in which level it happens, and when;
- your frame rate, and whether you play on Windows or Linux;
- whether it also happens without the mod;
- the mod's log file (`LegoHarryPotterYears57Tweaks.log`).

If you want to fix it yourself, pull requests are welcome. The idea is to gather the improvements here, so that they
are useful to everyone.

## Related

The same kind of fixes for other LEGO games:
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

## Credits

- [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader) by ThirteenAG.
- Tools: capstone, Linux `perf`, GNU binutils / MinGW-w64.

## License

GPL-3.0-only, see [LICENSE](LICENSE). LEGO, Harry Potter and the game belong to their respective owners. This
repository contains no game files.
