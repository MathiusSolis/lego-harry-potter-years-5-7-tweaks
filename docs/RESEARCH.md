# Reverse-engineering notes

All addresses are for the **GOG** `harry2.exe` (1.0 (17967), PE timestamp `0x4EA05B7A`, image base `0x400000`, not
packed, SHA-256 `0159f149aee484bd2076a312716dcd19e10993062875fd172714b0ef9598f1ff`). There are no symbols; names come
from strings in the exe or were inferred from code and live experiments.

Worked on Linux (CachyOS, GE-Proton, DXVK) with the game running at 120 fps.

## 1. Measuring

`tools/research/frames.py` reads the time stamp the frame limiter stores at `[0xF17FA4]` (8 bytes, changes once per
frame) from `/proc/PID/mem`, so it logs every frame without touching the game, plus the loader flag `[0xF150B4]`.
`pestack.py` samples the Windows stack of a thread while it is blocked; `run` means runnable, not necessarily running.

## 2. The frame limiter

Same design as LEGO Batman 2 (`0x53B1B2`) and LEGO Pirates of the Caribbean (`0x4778FE`):

```
4b4310  cmp  [0xF150B4], ebx     ; loader busy?
4b4316  je   4b434f              ; no: keep the normal target   <- 74 37 -> EB 37
4b4318  cmp  [0x10300A4], 6      ; detail level
4b431f  jl   4b4329
4b4321  fld  [0xAEF360]          ; 60.0
4b4327  jmp  4b432f
4b4329  fld  [0xADB1D4]          ; 30.0
4b4333  cmp  byte [0xF178F2], bl
4b4339  je   4b4349
4b433f  fmul qword [0xAD6758]    ; x 0.5
```

In the tested session the detail level was 6 and `[0xF178F2]` was 1, so the target while loading was 30 fps, eased in
with a 0.15 factor. Something loaded about every 3 seconds.

| 30 s in the same place | Original | Patched |
|---|---|---|
| Frames while loading | 227, mean 40 fps | 648, mean 120 fps |
| Over 20 ms while loading | 168 | 0 |

## 3. The shader hitches

The second kind of hitch only happened the first time through a place. The game compiles HLSL "ubershaders" with
`D3DXCompileShader` (thunk `0xA5739A`, called from `0x58E840`) the first time each one is needed, and stores the result
in `%APPDATA%\WB Games\LEGO Harry Potter 2\CachedShaders` (read in `0x590B10`, written in `0x590D90`). To repeat the
test, move that folder away while the game is closed.

- The compiling is already done in the background: `NuShaderManagerGen::WorkerThreadFunc` (`0x5062D0`) and up to 8
  `NuUbershaderBytecodeCache::WorkerThreadFunc` (`0x5919B0`), created at `0x5922E4` (min(8, processors)).
- It is not the lock problem of LEGO Star Wars: The Complete Saga. In the slow frames (12 to 35 ms) the main thread is
  runnable 82 % of the time, but `perf` gives it only about 3.4 ms of processor time per frame: it is **waiting for a
  processor**.
- Just after start-up the game calls `SetThreadAffinityMask(GetCurrentThread(), 1)` (`0x588F06`), so the main thread can
  only run on the first processor. In the slow frames nearly all 8 workers were compiling at once (7.9 on average, against
  2.2 in frames under 9 ms), and the process was limited to 8 of the 16 processors (GameMode does that on this
  computer), so they filled all of them.

**First attempt, not enough:** ignore that call and create the workers with `THREAD_PRIORITY_LOWEST`. On the test
computer the system (ananicy-cpp) sets the priority of every thread of the game, so the workers kept theirs.

**Fix:** separate processors. The mod asks for all the processors of the system, splits them in two halves and hooks two
imports:
- `CreateThread`: the engine starts its threads suspended through `0x4C4790`, with an argument whose first field is the
  real thread function. If it is the shader worker, the thread gets the upper half.
- `SetThreadAffinityMask`: the (current thread, 1) call gets the lower half instead.

| No saved shaders | Original | First attempt | Fix |
|---|---|---|---|
| Frames over 12 ms while compiling | 8.88 % | 7.18 % | 0.08 % |
| 99th percentile while compiling | 21.4 ms | 18.9 ms | 9.3 ms |
| Longest while compiling | 35.4 ms | 31.2 ms | 19.2 ms |
| Shaders per second while compiling | 34 | 34 | 31 |

All three columns already include the limiter fix. The processors are shared out by number: on the test computer (4 fast
cores with 2 threads each, 8 efficient cores) the lower half is the fast cores. Not measured on Windows.

## 4. What is left

In 8 minutes, 32 frames out of about 57,000 took more than 12 ms. In about 9 of them DXVK was compiling pipelines, in
most of the others the game was loading in the background, and one took 323 ms with the main thread waiting inside
`d3d9.dll` and the processor almost idle (cause unknown, seen once).

## 5. Finding the code in other builds

- Limiter: `39 1D ?? ?? ?? ?? 74 ?? 83 3D ?? ?? ?? ?? 06 7C 08 D9 05 <60.0> EB 06 D9 05 <30.0>`, checking the two
  constants. Searched for up to 60 s, in case the exe is decrypted at start-up.
- Shader worker: `6A 01 6A 00 68 <name> 6A 00 ?? ?? ?? ?? 68 <function>`, where `<name>` is the string
  `NuUbershaderBytecodeCache::WorkerThreadFunc`. Searched once, when the mod loads: the game sets its affinity right after
  start-up. If a build is encrypted at that point this fix is not installed and the log says so (pending check with the
  Steam version).

Exactly one match is required in both cases.

## 6. Tools

| File | Purpose |
|---|---|
| `tools/research/frames.py PID OUT` | Log every frame (time, ms, loading) until the game loses focus (Hyprland). |
| `tools/research/find_tebs.py PID` | List the Windows stack range of every thread. |
| `tools/research/stackof.py PID TID` | Windows stack range of one thread. |
| `tools/research/pestack.py PID TID LO HI SECS OUT` | Sample the Windows stack of a thread from outside. |
