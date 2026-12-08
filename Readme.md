# Dolphin-RG405M-pirry

<p align="center"><img src="docs/dolphin-RG405M-pirry.jpeg" alt="Dolphin-RG405M-pirry" width="480"></p>

A fork of the [Dolphin](https://github.com/dolphin-emu/dolphin) GameCube and Wii emulator, tuned
for the Anbernic RG405M (Unisoc T618, Mali-G52, Android). It is based on Dolphin commit
`cf5cb7ef8` (2026-10-19) plus a few later upstream fixes.

Only the Android build is maintained here. The changes are generic ARM64/Android code, so they may
help other low-end ARM devices as well, but they were only tested on the RG405M.

All tuning and testing was done with GameCube games. Wii games were not tested and may behave
differently from upstream Dolphin.

## What is different

JIT (ARM64)
- Code of blocks that are invalidated by icache flushes is kept and revived when the same
  instructions come back, instead of being recompiled.
- New blocks first go into the smallest free range that fits, which keeps the code space from
  fragmenting.
- Slowmem paths of fastmem accesses are only emitted when an access actually faults.
- Blocks check the GQRs they only read against their compile-time values, so paired loads and
  stores can be emitted for the known quantization.
- Faster single to double conversion for zeroes.
- Stores that write the gather pipe through a register address are handled inline.

MMU / page table games (Rogue Squadron II/III)
- Page table updates after a `tlbie` only scan the two affected PTEGs.
- Flat tables instead of `std::map`/`std::set` in the page table scan, and host mappings that did
  not change are kept instead of being unmapped and mapped again.

Video
- Larger Vulkan texture upload buffer (64 MiB), the pipeline cache is also saved in the
  background and kept across builds.
- Optional second pass for destination alpha on GPUs without working dual-source blending (Mali).
- Uninitialized XFB memory is filled with black instead of fuchsia.

Other
- Emulation threads can be pinned to the big cores.
- PAL 60 Hz (EuRGB60) can be forced on or off per game.
- The game gamma slider goes down to 1.0 to brighten dark games.

## Per-game options

Unless noted, these are off by default and meant to be set in game INIs
(`GameSettings/<ID>.ini`).

| Section | Key | Purpose |
|---|---|---|
| `[Core]` | `RG405MJitReuse`, `RG405MJitBestFit`, `RG405MLazySlowmem`, `RG405MGatherDyn`, `RG405MPtTargeted` | The JIT and MMU changes listed above. On by default; set to `False` to rule them out when a game misbehaves. |
| `[Core]` | `RG405MFifoSync`, `RG405MFifoSyncSites` | Dual core FIFO sync fixes for games that rewind the GP FIFO (Rogue Squadron II/III). The bit mask is documented in `Source/Core/Core/Config/MainSettings.h`. |
| `[Core]` | `RG405MCpIntFix` | Don't block the GPU thread while a CP interrupt clear is pending. |
| `[Core]` | `RG405MFifoSnapshot` | Let the GPU thread decode a copy of each FIFO burst (games that overwrite the FIFO early). |
| `[Core]` | `RG405MEuRGB60` | `True` = PAL 60 Hz, `False` = 50 Hz, not set = as stored in the SRAM. |
| `[Core]` | `BigCoreAffinity` | Pin the emulation threads to the big cores. |
| `[Core]` | `RG405MJitRefresh` | Seconds between recompiles of backpatched blocks (0 = off). |
| `[Core]` | `RG405MMapUnreferenced`, `RG405MMapSkipSame` | Page table mapping tweaks for games with their own virtual memory. |
| `[Core]` | `RG405MRoutinePageFastmem` | Fastmem for page table addresses in the quantized load/store routines. |
| `[Core]` | `RG405MGatherQuant`, `RG405MGatherPsNoQuant` | Gather pipe shortcuts for `psq_st` (the second one is on by default). |
| `[Core]` | `RG405MPerfMonBatch` | Batch the performance monitor counter updates. |
| `[Video_Hacks]` | `RG405MDstAlphaPass` | Destination alpha in a second pass (see above). On by default. |
| `[Video_Hacks]` | `RG405MXfbFifoGuard` | Don't let an XFB copy overwrite unread FIFO data (Resident Evil PAL). |

## Configs

`configs/` holds the settings the build was tested with:

- `Config/` – base settings (Vulkan, dual core, audio, controller mapping for the built-in
  controls, hotkeys) and the `DPadAsStick` controller profile.
- `GameSettings/` – one INI per game with the options above, backend and graphics settings where a
  game needs them.

Copy both folders to `Android/data/org.dolphinemu.dolphinemu.rg405m/files/` on the device before
the first start, then add your game folder in the app. The game INIs only add to the
official ones in `Data/Sys/GameSettings`, they don't replace them.

## Building

You need the Android SDK, NDK `30.0.15729638` and a JDK 21.

```sh
git clone --recursive https://github.com/pirrypirrypirry/Dolphin-RG405M-pirry.git
cd Dolphin-RG405M-pirry/Source/Android
export ANDROID_HOME=/path/to/Android/Sdk
./gradlew assembleRelease
```

The APK ends up as `app/build/outputs/dolphin-pirry/dolphin-pirry.apk`. The version is set at the
top of `Source/Android/app/build.gradle.kts`. Without a release keystore it is signed with the
debug key and installed as `org.dolphinemu.dolphinemu.rg405m` ("dolphin-pirry"), next to the
official app. The build only targets arm64-v8a with `-mcpu=cortex-a75` and LTO; for other devices
change `abiFilters` and `ARM64_ARCH_FLAG` in `Source/Android/app/build.gradle.kts`.

## License

Dolphin is licensed under the GNU General Public License, version 2 or later. See `COPYING` and
`LICENSES/` for details. The same applies to the changes in this fork.
