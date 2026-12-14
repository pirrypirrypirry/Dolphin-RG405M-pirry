![Dolphin-RG405M-pirry](docs/dolphin-RG405M-pirry.jpeg)

# Dolphin-RG405M-pirry — GameCube for the Anbernic RG405M

An optimized build of the **Dolphin** GameCube emulator for the Anbernic RG405M
(Unisoc T618: 2× Cortex-A75 + 6× Cortex-A55, Mali-G52 MP2 GPU, Android / GammaOS).

The T618 is a small chip for GameCube emulation. Out of the box, many games ran
too slow, stuttered while shaders were built, or froze in the middle of a level.
So instead of only tweaking settings, I went into the emulator itself: profiled it
on the device, found where the time actually goes, and changed those parts. Every
change was measured game by game with recorded inputs and savestates, and only kept
if it made things faster **without breaking anything else**.

## What's in this build

**125 GameCube games tested and tuned on the RG405M.** The full list with speed,
frames per second and frame times is in [`tested-games.md`](tested-games.md).

- **Faster JIT (ARM64)**
  - Code of blocks that a game invalidates and then reloads unchanged is kept and
    revived instead of being recompiled.
  - New blocks go into the smallest free range that fits, so the code space does not
    fragment.
  - Slow memory paths are only generated when an access really needs them.
  - Paired loads and stores are generated for the quantization a block actually uses.
  - Faster single to double conversion and inline gather pipe stores.
- **Games with their own page tables** (Rogue Squadron II/III) — page table updates only
  scan what changed and keep unchanged mappings.
- **Dual core fixes** — fixes for games that rewind the GPU FIFO (Rogue Squadron II/III),
  so they can run in dual core mode (the official settings put Rogue Squadron III on
  single core).
- **Video**
  - Larger Vulkan texture upload buffer (64 MiB).
  - Destination alpha in a second pass on Mali, which has no working dual-source blending.
  - Uninitialized video memory is black instead of a pink line at the bottom of the screen.
- **Shader cache that stays**
  - The package comes with the GPU pipeline cache and shader lists from the test device,
    so most of the work is already done before you play.
  - Shader caches live in the app's own folder (`files/Cache`), where Android cannot
    clear them. Caches from older versions are moved over automatically.
  - The Vulkan pipeline cache is saved in the background and kept across builds; it is
    no longer rewritten on every start.
- **Per-game settings** — 96 game INIs with the best measured settings: dual or single
  core, CPU clock, 50/60 Hz, graphics hacks.
- **Upstream fixes** on top of the Dolphin base, among them *Load State Last N*
  loading one state too old and a memory write path that mixed up physical and
  effective addresses.
- **Other** — emulation threads can be pinned to the big cores, PAL 60 Hz can be forced
  on or off per game, the gamma slider goes down to 1.0 for dark games.

All changes are generic ARM64/Android code. The per-game INIs only add settings; there
are no game-specific code hacks.

## Requirements

- Anbernic RG405M (Unisoc T618). Other T618 devices may work, but were not tested.
- Android with Vulkan (tested on GammaOS).
- Your own GameCube game dumps. No BIOS needed.

## Installation

Download `Dolphin-RG405M-pirry-<version>.zip` from the [Releases](https://github.com/pirrypirrypirry/Dolphin-RG405M-pirry/releases) page. It contains:

| | |
|---|---|
| `dolphin-pirry.apk` | the app |
| `configs/Android/…` | settings, game INIs and shader cache — the folder `configs/Android` is `/sdcard/Android` on the device |

The same settings and game INIs (without the shader cache) are also in [`configs/`](configs/)
in this repository.

**1. Install the APK** — copy it to the device and tap it, or `adb install dolphin-pirry.apk`.
It installs as `org.dolphinemu.dolphinemu.rg405m` ("dolphin-pirry") **next to** an official
Dolphin app; settings, savestates and memory cards of both apps stay separate.
Updating from 1.0.0: just install over it.

**2. Start the app once and close it** — this creates
`/sdcard/Android/data/org.dolphinemu.dolphinemu.rg405m/files/`.

**3. Copy the configs** — copy the contents of `configs/Android/` to `/sdcard/Android/` on
the device and overwrite existing files:

| From the package | Contents |
|---|---|
| `…/files/Config/Dolphin.ini` | base settings: Vulkan, dual core, audio, all RG405M options |
| `…/files/Config/GFX.ini` | graphics: native resolution, hybrid ubershaders |
| `…/files/Config/GCPadNew.ini`, `Hotkeys.ini`, `Profiles/` | controls for the built-in buttons |
| `…/files/GameSettings/*.ini` | one INI per game (picked automatically by game ID) |
| `…/files/Cache/` | GPU pipeline cache and shader lists from the test device |

**4. Add your games** — start the app, add your GameCube folder.

## Tips

- **Performance profile:** set the handheld to its highest performance profile. All values
  in the game list were measured with the CPU fixed at 2.0 GHz and the GPU governor at
  `performance`.
- **Game language:** the base config sets the GameCube language to **German**
  (`SelectedLanguage = 1`). Change it under *Settings → GameCube → System Language*.
- **50/60 Hz:** PAL games run at 50 Hz unless their INI sets 60 Hz (`RG405MEuRGB60 = True`).
- **The first time you play a game** it can stutter a little now and then while its shaders
  and pipelines are built for your device. They are saved, so from the next time on the
  game runs smoothly. This happens once per game (and once again after installing a new
  version).
- **Old savestates:** savestates from other Dolphin builds can misbehave. If a game acts
  strangely after loading one, start fresh and make a new one.
- **Memory cards** are not part of the package; your saves live in `…/files/GC/`.

## Using the configs with US (NTSC) versions

My per-game configs are named by the full 6-character game ID of the version I tested,
mostly PAL (e.g. `GM8P01.ini` = Metroid Prime EU). Dolphin only loads them for exactly that
ID, so **US versions (`GM8E01`) get none of my per-game settings**. You'll find your game's
ID in the game details.

What to do:

1. **Rename the file** to your game's ID (`GM8P01.ini` → `GM8E01.ini`), or to the first
   3 characters (`GM8.ini`), which applies to all regions.
2. **Remove `[OnFrame…]`, `[Gecko…]`, `[ActionReplay…]` sections.** The codes in them patch
   memory addresses of that specific version and can crash or hang yours. See the table below.
3. **`RG405MEuRGB60` lines don't matter for US games.** That's a PAL-only 50/60 Hz switch.
   You can leave or delete it.
4. **Everything else carries over as is:** backend, CPU clock, FIFO fixes, texture cache,
   controller profile and so on.

Configs with version-specific codes:

| Config | Game | Code in it |
|---|---|---|
| `G3FD69.ini` | TimeSplitters: Future Perfect (German) | my own patch: skips a debug check (`OSCheckActiveThreads`), saves ~23 % CPU-thread load |
| `GTEP01.ini` | 1080° Avalanche (EU) | Gecko code: automatic 60 Hz |
| `GZ2P01.ini` | The Legend of Zelda: Twilight Princess (EU) | Hyrule Field Speed Hack (from Dolphin's built-in INI) |
| `GSAP01.ini` | Star Fox Adventures (EU) | Action Replay: viWidth 704 aspect-ratio fix |
| `GRYE41.ini` | Rayman Arena (US) | enables the "Disable Culling" patch against the hang in the Rise & Shrine cutscene. This one *is* the US version, so PAL users are the ones who must drop it |
| `GXXE01.ini` | Pokémon XG: Next Gen (fan mod of Pokémon XD US) | turns off the built-in memory-card/savestate patch, because the mod's code differs |

If Dolphin's built-in INI has an equivalent for your version, it shows up in the game's
Patches/Cheats list and you can enable it there.

**Keep in mind:** I benchmarked the PAL versions, mostly at 50 Hz. US versions run at 60 Hz,
which is about 20 % more work, so games that were borderline for me (Rogue Squadron III,
MGS: Twin Snakes, Metroid Prime) will probably run a bit slower on US copies.

## Test setup

| | |
|---|---|
| Device | Anbernic RG405M, GammaOS |
| CPU | Unisoc T618, both clusters fixed at 2.0 GHz |
| GPU | Mali-G52 MP2, governor `performance` |
| Emulator | Vulkan, native resolution, configs from the package |
| Method | recorded inputs replayed from a savestate, about one minute per game, frame times logged by Dolphin |

## Known limitations

- Only GameCube games were tested. Wii games may behave differently from upstream Dolphin.
- Not every game has been tested. If one gives you trouble, open an issue with the game
  name, its ID and what happens.

## Still in progress

I'm still working on the emulator — speed, accuracy and more games.
New builds will follow. Feedback and game reports are welcome.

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

## License and source code

Dolphin-RG405M-pirry is based on [Dolphin](https://github.com/dolphin-emu/dolphin)
(commit `cf5cb7ef8` plus later upstream fixes) and is licensed under the
**GNU General Public License v2 or later**. Each release is tagged in this repository (`v1.0.1`, …).

All credit for the original emulator goes to the Dolphin team.
