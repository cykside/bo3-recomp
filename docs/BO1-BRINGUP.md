# Call of Duty: Black Ops: bring-up

Treyarch's game of 2010, the engine after World at War's
([WAW-BRINGUP.md](WAW-BRINGUP.md)). This is the log of what was found, what
was done and what has been seen to work. A statement is **verified** (run,
with what was seen), **derived** (read out of the executable, not run) or
**open**. On Windows the campaign saves, continues and loads a second level,
and Kino der Toten is played from the launcher's level to its third round;
"Five" and Dead Ops Arcade start; the multiplayer plays a Split Screen and a
System Link match and one with the title's own bots. On the AYN Thor and the
Retroid Pocket Flip 2 the app, built by setup, was set up from the disc image
on its own screens and ran the menu, Operation 40, Kino der Toten and a
Nuketown match with the Bots setting's bots.

Nothing from the disc is in the repository: `bo1/`, `ppc_bo1/`, `ppc_bo1_mp/`
and the switch tables are git-ignored (`tools/check_no_game_files.py`).
Evidence is in `C:\Users\solim\mw3-android-work\private-captures\bo1\`.

## The disc

`Call of Duty - Black Ops (USA, Europe).iso`, 7,838,695,424 bytes (SHA-256
`fd59bc11...a95479`, as `SHA256SUMS.txt` beside it has it; not hashed again
here), read with `tools/xdvdfs.py` and never written to. The XDVDFS
partition starts at `0xFD90000`; the root directory is at sector 7631.

| | |
|---|---|
| Files | 98 in 7.27 GB, all in the root but the two of `$SystemUpdate` |
| Fastfiles (`.ff`) | 48, 2.61 GB: `code_post_gfx`, `common`, `frontend`, `ui_mp` and their kin; 15 campaign levels (`cuba`, `vorkuta`, `pentagon`, `flashpoint`, `khe_sanh`, `hue_city`, `kowloon`, `creek_1`, `river`, `wmd_sr71`, `wmd`, `pow`, `fullahead`, `rebirth`, `int_escape`, `underwaterbase`, with `outro`); **`zombie_theater`** (Kino der Toten), **`zombie_pentagon`** ("Five") and `zombietron` (Dead Ops Arcade); 14 multiplayer maps (`mp_array` to `mp_villa`) |
| Image packs | `images.pak` (2.35 GB) and `images_low.pak`: the streamed textures |
| Sound | `snd.all.pak`, `snd.english.pak` (1.11 GB) |
| Movies | 39 `.bik`, 1.11 GB |
| Executables | `default.xex` (8,245,248 bytes) and `default_mp.xex` (8,802,304 bytes) |

| | `default.xex` | `default_mp.xex` |
|---|---|---|
| Original name | `CoD.exe` | `CoDMP.exe` |
| SHA-256 | `6027bd4fa4edc750fc60f544ef51feca766290f8a2785e91ebdda6368f281851` | `b76de77a5b29994579f01d8bfd1f14bc902505dff366ced150851a0c8a7b17f5` |
| Title id | `41560855` | `41560855` |
| Media id | `cfd2e6184386829ec2e590870aeb2159` | the same |
| Version, base version | `00000003`, `00000003` | the same |
| Image base, size | `82000000`, `2070000` | `82000000`, `25F0000` |
| Entry point | `824DBDB8` | `82536390` |
| `.text` | `82120000`, `4F2CC0` bytes | `82130000`, `555340` bytes |
| Compression, encryption | raw blocks, retail key | the same |
| Static libraries (XDK 2.0.11626.64) | XMP, D3D9, D3DX9, XGRAPHC, XPARTY, XAPILIB, XBOXKRNL, XHV2, XAPOBA, XAUDIO2, XAUD, XMCORE, XNET, XONLINE, LIBCPMT | the same with D3D9LTCG and THASH |
| Imports | `xam.xex`, `xboxkrnl.exe`: 255 functions | 265 |

It is the disc's own build, no title update. The campaign, Kino der Toten,
"Five", Dead Ops Arcade and fourteen multiplayer maps are on the disc and
need no update to start (the first three **verified** to load or start
below; "Five", Dead Ops Arcade and the multiplayer's maps **derived** from
the listing). The later zombie maps (Ascension, Call of the Dead, Shangri-La,
Moon, the Rezurrection maps) and the map packs came as downloads that need a
title update. **Open**: none of that was looked at.

A public Windows recompilation exists, LucioXerus/bo1-recomp
(<https://github.com/LucioXerus/bo1-recomp>, MIT, ReXGlue). Its README was
read for facts and nothing of it was copied: it recompiles the executables
as **title update 11** makes them (19,554 functions for the campaign and
Zombies, 21,820 for the multiplayer), where this bring-up uses the disc's.

Another public port is T5Jool, Joolace/T5-Jool---Black-Ops-Recomp
(<https://github.com/Joolace/T5-Jool---Black-Ops-Recomp>, read at `8dadc83`,
30 November 2026). It is not a recompilation of the console's executables:
since its 0.10 it is OpenBLOPS-NX (HDErick, NaGaa95), source reconstructed
from the Windows game (its asserts name `C:\projects_pc\cod\codsrc\...`),
built 64-bit for Linux and Android, with Direct3D 9 through DXVK and an
OpenGL ES backend, and it plays the Windows game's `zone` and `main`
folders converted once to a 64-bit layout. Its `LICENSE` is the GPL-3.0,
but the engine's source is made from the game's executable and it carries
`binkw32.dll`, the Steam SDK and NVAPI libraries: **nothing of it was
copied and nothing of it may be**, as this repository holds no code made
from a game. It was read for facts. It was not run: it cannot read an Xbox
360 disc and no Windows copy of the game is on this PC. Its fixes are
nearly all faults of the 64-bit reconstruction (a pointer kept in 32 bits,
an object never constructed), which a recompiled executable does not have.
What it has that this port lacked or lacks: a field of view setting (done
below, our own way), the downloaded Zombies maps, a lowest graphics preset
made of the title's own settings, and a page of the achievements earned
(the last three under Open).

## Recompiling

XenonRecomp at the pinned commit `ddd128bc` with `patches/xenonrecomp-mw2.patch`
(the checkout World at War's bring-up built: the patch applies to it in
reverse cleanly), `config/BO1.toml` and `config/BO1MP.toml`,
`MW2_TITLE=bo1` / `bo1mp` (`tools/title.py`), executables in `bo1/tu0/`.
**Verified** on this PC:

| | campaign and Zombies | multiplayer |
|---|---|---|
| Jump tables | 190 (189 from XenonAnalyse, 1 from `tools/intext_switch_tables.py`) | 207 (206 and 1) |
| Source files written | 116 | 125 |
| Switch-case errors, first run | 561 at 28 sites | 570 at 28 sites |
| Leaf-function extents (`tools/fixbounds.py`) | 28, and 1 from `tools/ctr_branch_extents.py` | 28 |
| Switch-case errors now | 0 | 0 |
| Instructions stepped over (`tools/extra_instructions.py`) | 8: `lvehx` 4, `bdnzt` 2, `vaddsws` 2 | the same 8 |
| Kernel imports left as logging stubs | 35 of 255 | 44 of 265 |

- The eight register helpers, `setjmp` and `longjmp` were found by
  `tools/port_hooks.py --version tu0` from MW2's disc executable: each
  matches once with MW2's size.
- The two words in front of a function with an exception handler are data
  (`invalid_instructions`, as World at War's configuration has them).
- The three kinds of instruction the recompiler has no case for are ones the
  runtime already has functions for (`runtime/recomp/ppc_extra_instructions.cpp`,
  now compiled for this title too).
- The campaign has one leaf function whose counting branches reach past its
  first `blr` (sub_82417118): without its extent the tree did not compile.

Both link for Windows (llvm-mingw): `bo1.exe` and `bo1mp.exe`.

## The title blocks (`runtime/title.h`, `BO1_TITLE`, `BO1_TITLE_MP`)

Built as World at War is: `MW3_TITLE` beside `BO1_TITLE` (`CMakeLists.txt`,
`MW2_IS_BO1`). Each entry was found in these executables and the comments
there say how: `T_Com_Error`, `T_Cbuf_AddText`, `T_D3D_Present`,
`T_D3D_ArenaWait`, the device offsets (the present interval at 13808, the
progress block at 10896) and the three kernel data imports. No `Com_Printf`
was found: nothing in either executable has its shape and callers.

What the runtime needed beside the table:

- **`getCompTexLOD`** (`runtime/gpu/vulkan/shader_translator.cpp`, every
  title): fetch opcode 17, the level of detail a texture's coordinates pick,
  now `OpImageQueryLod`'s unclamped level in a pixel shader and 0 in a vertex
  shader. Eight of the campaign's pixel shaders use it; untranslated, their
  draws were skipped (1,880,843 in a 130 s run) and Operation 40 was black
  with a few props. **Verified** for this title. For the others: the three
  changed places are reached by fetch opcode 17 alone, and the translator
  before and after (built side by side, every device mode of each shader)
  wrote the same SPIR-V, word for word, for every shader at hand:
  Advanced Warfare's campaign 280 shaders (5,304 translations), Call of
  Duty 4's multiplayer 176 (2,328), Modern Warfare 2's multiplayer menu 9
  (96) and World at War's start 8 (88), from `MW2_DUMP_SHADERS`. No log of
  another title kept here names opcode 17 (Advanced Warfare's name `depth
  export 61` only). **Open**: Modern Warfare 3 and Black Ops III had no
  game folder on this PC and were not dumped; no title's frames were
  compared.
- **Reservations at multiples of 64 KB** (`runtime/kernel/memory.cpp`,
  `NtAllocateVirtualMemory`, this title only): see the first fault below.
- **The streamed images' moves** (`runtime/image_move.cpp`,
  `T_Image_FlushMoveQueue`): this engine queues its GPU memory-export copies,
  twelve bytes each in a ring of 2048, and one function draws all that wait.
  The hook reads the queue and has each copy made at its draw, as the other
  titles' are. Without it the frontend's walls and a level's models were
  coloured noise; with it a 150 s run of Kino der Toten moved 1,382 blocks,
  every one at its own draw.
- The kernel's variables, the link that reads as up for the multiplayer and
  the heap at `86000000` are taken from the earlier titles' settings
  (**derived**: none was tried without).

## What has been seen to work

### Windows (`bo1.exe game\default.xex game`, RTX 5080)

| | State | Evidence |
|---|---|---|
| Starts on the first run; the Treyarch and Activision movies | **verified** | `pc-first-boot-intro-sheet.png`, `pc-first-boot.log` |
| The first-run screens (brightness, sound, safe area, graphic content), the main menu (Campaign, Multiplayer, Zombies, Options), Campaign's New Game, Mission Select, Intel; 58 to 60 presents a second | **verified** | `pc-main-menu-sheet.png`, `pc-main-menu.png`, `pc-main-menu.log` |
| Resume Game from the menu loads the save and Operation 40 (`cuba`): the briefing movie, then the bar scene drawn right | **verified** | `pc-cuba-resume-bar-sheet.png` |
| Resume Game (the continue) after the fix below: Operation 40's bar, then in play five minutes in (the pad walks), no stall; from there the console's `devmap vorkuta` loads the second level ("Escape Vorkuta, Step 1: Secure the keys", the fight drawn right) and its save is written; 60 presents a second | **verified**; the level's own end into the next was not played (`changelevel` is no console command here) | `pc-cuba-continue-after-fix-sheet.png`, `pc-cuba-play-5min-after-fix-sheet.png`, `pc-vorkuta-from-cuba-sheet.png`, `pc-save-continue-vorkuta.log` |
| A new save from `devmap cuba`, 420 s | **verified**: no stall, 58 to 60 presents a second (before the fix four runs of six stalled, between 90 and 300 s) |
| Zombies, Kino der Toten from the launcher's level (`MW2_CONTENT_LEVEL=zombie_theater`): the title starts the map by itself 23 s in. With `god` sent once the player has spawned ("godmode ON"; sent while the level loads it does nothing, which is why it "did not help" before) and the knife (`rthumb`), rounds 1, 2 and 3 were played: the round marks read II, then III, the points 500, 1290, 1430, 2130, 2190 (a barrier rebuilt) | **verified**: rounds 2 and 3. **Open**: no purchase. Quick Revive stands lit at the left end of the lobby's counter; four runs steered at it by the pad's script did not reach it (the zombies stand in the way, `notarget` does not stop them, `noclip` flew through the floor), so the machine was never asked | `pc-zombies-kino-round3-god-sheet.png`, `pc-zombies-kino-rounds.log` |
| Kino's darkness | **fixed, verified on Windows**; the phones not run again. It was never the exposure: the level's is the map's own (the world's default 1.234; its five exposure volumes, 1.5 and 2, lie elsewhere; `exposure/zombie_theater.xpo` is not on the disc and the table keeps the title's defaults; `vision/zombie_theater.vision` loads; the display's ramp is the title's at `r_gamma 1`), all read out of a run. The scene is drawn into an 8_8_8_8_GAMMA surface, which holds the console's piecewise curve, and the grading pass reads its copy back through a fetch that says `gamma` (signs 3 3 3 0 at `19840000`): this runtime undid that with an sRGB view, which returns the dark half up to three times darker (linear 0.01 as 0.003). Now the copy is sampled as stored and the program undoes the piecewise curve (`bindings::kPiecewiseReadBack`, this title only; the other titles read theirs as before, and have the same difference in principle). Same frame, mean brightness of 255: the scene 27 before and after, the graded frame 16.4 to 30.6, the presented frame 8.5 to 18.6; the walls and the balcony are there. All 8,448 modules of the 639 dumped shaders pass `spirv-val` with it. **Open**: no console capture was at hand to lay beside it | `pc-kino-before-after.png`, `pc-kino-gamma-readback-before-after-sheet.png` |
| The screen went black at a hit | **fixed, verified on Windows and on the AYN Thor** (a debug app of its own, Kino for 262 s at 115.5 frames a second: the first hit is the red blur over the room, in a screen recording; one resolve skipped in the run, where the owner's log of the published build has 6,720). Kino's first hit before: one or two frames of red, then the room black under the interface for about a second, fading back; the same with pipelines compiled at the draw, so not draws skipped for one (two draws were, in the frame of the hit). The hit starts a blur: the graded scene (1040x608, one sample a pixel, EDRAM tile 1554) is resolved as a 4x surface of pitch 520 into a 512x304 texture at `18F4C000`, blurred through two 256x152 surfaces and blended back over the scene. A surface here is an image per sample count, so that resolve found none and was skipped ("resolve of a surface never drawn into"), and the blur was of a texture nothing had written. The same resolve of the half-size surface at tile 1782 (pitch 560, into 256x152 at `18C60000`) was skipped in every frame. A resolve that names a multisampled surface where a single-sampled one of the same row lies is now a half-size copy of it (4x halves columns and rows, 2x the rows; the average of the samples is a linear blit): `renderer_resolve.cpp`. The other two Treyarch titles do not do this, seen on Windows in builds without the change: World at War's Nazi Zombies and Black Ops III's Shadows of Evil show a first hit as a red wash with the scene visible, and skip no resolve (World at War) or two in a run (Black Ops III) | `pc-kino-first-hit-before-sheet.png`, `pc-kino-first-hit-after-sheet.png`, `thor-kino-first-hit-after-sheet.png`, `pc-waw-zombies-first-hit-sheet.png`, `pc-bo3-soe-first-hit-sheet.png` |
| "Five" (`MW2_CONTENT_LEVEL=zombie_pentagon`) and Dead Ops Arcade (`zombietron`) | **verified** to start: "Five" in the war room, round 1, 500 points, the pistol in hand; Dead Ops Arcade's title card, then the island from above, the right stick fires, the score 300, then 1,799. Neither was played further; from the main menu's own Zombies entry: **open** | `pc-five-and-dead-ops-arcade-sheet.png`, `pc-five.log`, `pc-dead-ops-arcade.log` |
| Multiplayer: the menu (Xbox LIVE, Local, Options, Main Menu), Local's Split Screen and System Link, the notice before System Link and its list of matches; Split Screen's Start Match loads Array (Team Deathmatch) and the player spawns; from System Link's screen `devmap mp_nuked` loads Nuketown: Choose a Team, a class, the player spawns, walks, turns and fires (30/90 to 9/90), the scoreboard; 58 to 60 presents a second | **verified**. What was missing: the console never starts this executable first, the campaign's `startMultiplayer` does, leaving 992 bytes of launch data (a 9 first, a 1 last; read out of a campaign run, `MW2_LAUNCH_DATA`). Without them the title takes no controller for its player (the menu's entries could not be chosen, `XBOXLIVE_MUSTLOGIN` from sub_82255C10). A start without launch data is now given them (`XamLoaderGetLaunchData`, `runtime/kernel/misc.cpp`). Then Nuketown ended in "Out of memory" and a restart of the title: its 422 MB pool (sub_823EAEE8) asks `MmQueryAddressProtect` as Call of Duty 4's does and is now answered the same way (`runtime/kernel/memory.cpp`) | `pc-mp-nuketown-systemlink-bots-sheet.png`, `pc-mp-nuketown-systemlink-bots.log` |
| Multiplayer bots: the title's own (Combat Training's), `MW2_BOTS=<n>` (`runtime/bo1_bots.cpp`, with `MW2_BOT_SKILL`, `MW2_BOT_TEAMS`, the level from `MW2_CONTENT_LEVEL` or Nuketown): the match is started from the console's lines as the title starts (`xblive_basictraining 1`, `bot_friends`, `bot_enemies`, `bot_difficulty`, `systemlink 1`, `makeLocalClientActive`, `map`). `MW2_BOTS=7`: Nuketown, three bots with the player and four against ([3arc] names), they move and kill (a killcam of the player's death, the scoreboard 300 to 100) | **verified** on Windows. A match from Split Screen's menu has no bots whatever the dvars say. The app's Bots entry is switched on for this title (`Title.hasBots`), **not built or run** | `pc-mp-bots-launcher-sheet.png`, `pc-mp-bots-launcher.log` |
| Sound | **verified** after the fix below (Sound): the mix written out with `MW2_AUDIO_DUMP` is not silent; heard by nobody on this PC, which has no playback device | `pc-sound-first-frames.log` |

### Known faults, in order of weight

1. **The campaign stalled after a save: fixed.** The job queue's free nodes
   come from an 8 MB bump heap ("TL_MemAlloc support", sub_82342230), whose
   header lies at the start of the memory the title reserves. Half a second
   into the start the header's first word, the kind of heap (0), was 3:
   every later allocation went to another kind's function and came back
   empty, and the first time the queue's 160 free nodes ran out (90 to 300 s
   into a level) its threads span in sub_82546210 for ever. The reservation
   was at a multiple of 4 KB (`862A4000`); at a multiple of 64 KB, as the
   console makes them, the word stays 0 (`runtime/kernel/memory.cpp`, for
   this title only). **Verified**: the rows above. **Open**: what wrote the
   3 was not found (not the job system's start, sub_823A1348, nor the
   functions after the 3.6 MB block is handed to sub_82549910).
   **Root cause, verified** with a write watch on the word (the reservation put
   back at 4 KB, the page read-only, each write single-stepped;
   `pc-heap-header-watchpoint.txt`): the writers are the console library's own
   heap, sub_824D2E68 and sub_824D2530, called under the title's allocator
   sub_8239D790 on the main thread. That heap's 512 KB reservation at
   `86224000` ended at `862A4000`, exactly where the job heap's began, and it
   wrote its blocks' headers there (FB, E2, 9F, 05 at `862A4002`). It counts
   on the kernel's 64 KB: the fault was this runtime's answer, and the 64 KB
   is the fix, not a way round.
   **The other titles, checked** with `MW2_RESERVE_GUARD` (64 KB of pattern
   behind every reservation, read again twice a second; `=4096` on Black Ops
   shows its fault again: 2 bytes written 2 and 3 bytes past the 512 KB
   heap reserved from 824D2BE4). The same library heap is in all of them:
   the reserve with `0x60002000` (heap, 64 KB pages) in Modern Warfare 3,
   World at War, Black Ops III and Advanced Warfare's multiplayer, with
   `0x20002000` in Modern Warfare 2, Call of Duty 4 and Advanced Warfare's
   campaign (**derived** from the recompiled code). Each title built from
   this branch's runtime at its own 4 KB and run under the guard on Windows
   (`reserve-guard-other-titles.txt`):

   | Title, run | Reservations, ends off 64 KB | Written past an end | Commits past an end |
   |---|---|---|---|
   | Modern Warfare 2 multiplayer, Rust with 6 bots, 170 s | 6, 6 | none | none |
   | Call of Duty 4 multiplayer, Shipment by System Link, 150 s | 10, 8 | none | none |
   | World at War campaign, Semper Fi, 170 s | 9, 9 | none | 153: every 64 KB block reserved from 8237C6F4 (`0x20102000`) is committed from the next 64 KB line, 32 KB past its end |
   | Black Ops at 4 KB, Operation 40, 75 s | | the heap's 2 bytes | the same pattern from 824D0F74, 28 or 12 KB past |
   | Modern Warfare 3, Advanced Warfare, Black Ops III | not run: the first two did not find their game folders in this test, Black Ops III does not link on this branch | | |

   So no released title was seen to write past a reservation; World at War
   commits past its 64 KB blocks as Black Ops does, which at 4 KB puts the
   block's upper 32 KB in the next allocation's memory if it is ever written
   (no write was seen in the pattern in that run). Their behaviour is not
   changed here. The shaders those three runs drew with (348, 114 and 269)
   translate the same before and after as well.
2. **Fetch opcodes 25 and 26** (setGradientH, setGradientV: the gradients a
   later fetch uses) are translated (`shader_translator.cpp`: two variables
   in a program that has either, and `Grad` on the fetches that ask for the
   registers'). **No released title's shader changes.** The comparison made
   first was on a bad corpus: `tools/extract_shaders.py` took the first
   window after a shader's header that decoded, and what it wrote was mostly
   not shaders (48,340 of Modern Warfare 2's 48,736 ran less than nine
   tenths of their own dwords; the 2 and the 11 that "began to translate" ran
   6 to 18 dwords of 139 to 448). The tool now reads the microcode where the
   header's own table says it is, in the program that streams before the
   object (the rule of `launcher/zone/shaders.cpp`), and takes it only when
   its control flow runs all of it: 85,969 of Modern Warfare 2's 85,969
   headers, 18,153 of Call of Duty 4's, 20,492 of World at War's. Old and
   new translators, every device mode, on those: Modern Warfare 2, 14,637
   shaders (228,448 translations); Call of Duty 4, 2,391 (36,712); World at
   War, 3,688 (52,896): **no line differs**, and none names opcode 25 or 26
   (what fails in both is the unbound vertex shaders' "vertex format 0", and
   16 "depth export 61"). So no draw of those titles is drawn that was
   skipped, and there are no frames to compare. Black Ops, 639 shaders from
   a run of Operation 40 and of Nuketown with bots (`MW2_DUMP_SHADERS`):
   eight pixel shaders use the gradients, failed before and translate now
   in all 16 modes, and all 128 modules pass `spirv-val --target-env
   vulkan1.1` (SPIRV-Tools v2022.4, the NDK's). The other titles' shaders
   from runs: see the table under the first fault's check below.
3. **A level started with `devmap` over an existing profile asks "Save Device
   Selected: Retry Save / Resume without saving / Quit without saving"**
   after a notice that saves overwrite. Not seen on the menu's Resume Game.
4. **One run of Kino der Toten ended without a word.** Seen twice more here
   and explained for those two: the test's shell ended, and took the game it
   had started with it. The same lines with the game as the shell's own job
   ran to their end.

### `setup\setup.cmd -Game bo1`, `setup/setup.sh --game bo1`

**Verified** for Windows' PowerShell: `setup\setup.ps1 -Game bo1 -Iso ...
-Title both -Build android -Dev -Suffix .bo1 -Yes -NoInstall` checks both
executables, builds both game libraries and the app (4 min 16 s with the
recompiled code there). Run from a shell with no keyboard and without
`-Title` or `-Yes` it stops at its first question ("You cannot call a method
on a null-valued expression", `Choose`): **open**, the script takes that for
an interactive run. **Open**: `-Build pc`.

**Verified** under WSL (Ubuntu 24.04, a fresh clone of this branch):
`bash setup/setup.sh --game bo1 --iso ... --dev --suffix .bo1 --sdk
/opt/android-sdk --no-install --yes --jobs 12` reads both executables out of
the image, clones and builds XenonRecomp, recompiles (116 and 125 files, 190
and 207 jump tables, 8 errors each, as expected), builds both game libraries
(the same ABI records, bo1 `0f43188b5e31`, bo1mp `0922943fb3ce`) and the app:
5 min 26 s, 6.3 GB of memory at its fullest. Its APKs were not put on a
phone; the phones ran the ones PowerShell's setup built.

### Android (`com.bo1.recomp`, the `bo1` flavour)

Built: the flavour, its resources in fourteen languages, the kit's entry,
both libraries; `config/abi/bo1` and `bo1mp` are recorded (bo1
`0f43188b5e31`, bo1mp `0922943fb3ce`). The launcher's Zombies entry starts
Kino der Toten (`zombie_theater`) through the campaign's executable; Bots
sets how many of the title's own bots the multiplayer starts Nuketown with.

Both phones through the app's own screens: the app found the disc image
(Download on the Thor, the SD card's root on the Flip 2), "Use this file",
"Continue without DLC", "Ready to play" (`thor-setup-*.png`,
`flip-setup-*.png`); then each entry of the main screen, the pad from
`MW2_INPUT_SCRIPT`. Frames a second over the seconds of play, the slowest
two seconds in brackets:

| | AYN Thor | Retroid Pocket Flip 2 |
|---|---|---|
| Play: the first-run screens and the campaign's menu | 103.4 over 52 s (87.4) | 48.4 over 52 s (43.9), held by the graphics chip |
| Play, then Operation 40 (`devmap cuba`): the briefing, the bar, in play | 109.5 over 100 s (85.2) | 57.9 over 101 s (45.8), held to 60, the scene at 92% |
| Zombies: Kino der Toten, `god`, the knife; 500 to 1,150 points on the Thor | 116.2 over 108 s (78.7) | 59.6 over 109 s (56.5) |
| Bots set to 6, then Multiplayer: Nuketown, Team Deathmatch, the score running (800 to 1,000 on the Thor, 700 to 800 on the Flip 2) | 113.7 over 213 s (96.3) | 59.3 over 211 s (52.6) |

All **verified** (`thor-appsetup-*`, `flip-appsetup-*`: a sheet and a log
each). Kino was as dark on the phones as on Windows in those runs. Both
phones were left as found: the app, its files and the image removed.

**Kino with the read-back fix, on the Thor** (the app of this branch after
its rebase, the game library as built before: its record is unchanged; the
image in Download, the executables pushed; no `god`): the lobby's walls, the
banners and the counter are there where the earlier frames were black but
for the lamps (`thor-kino-gamma-fix-sheet.png`, the two older frames under
the four new), 116.0 frames a second over 94 s of play, the slowest two
seconds 82.0 (`thor-kino-gamma-fix.log`); the player, standing, was down in
round 1. The Flip 2 was not run again. The Thor was left as found.

## Done since, with what was seen

- **The field of view** (`MW2_FOV`, `runtime/field_of_view.cpp`; the app's
  Field of view setting). This port had none: the app sent `cg_fov`, which
  the console takes in a level started with `devmap` (Kino der Toten from
  the Zombies entry: the view widens) and not in one started with `map`
  (Nuketown with the title's bots: `cg_fov 100` 150 s in, the view the
  same; `pc-cg_fov-console-nuketown-kino-sheet.png`), and which the
  campaign's scripts walk. Now the view is the runtime's in both
  executables: `T_CG_ViewFov` (CG_GetViewFov, the one reader of
  `cg_fovScale`: `82170B38`, multiplayer `821AD760`) answers its angle
  times `MW2_FOV / 65`, never above 170; `T_CG_SetViewFov` (CG_CalcFov,
  `82170F78`, `821ADB00`) has the sensitivity scale it keeps (cg `+0xA9584`,
  `+0x5CF2C`) put back to the hip's 1; and the aim assist's update of a
  client's targets (`82137608`, `82166400`), which keeps the pad's turn
  rate scale at state `+172`, has that put back too, only in a state in
  use (the title writes no other). The level of detail takes the view's
  tangent as drawn (`8258B030`), the title's own rule, and is left to it.
  **Seen on Windows** at 65 and at 100: Operation 40's briefing and bar
  (`pc-fov-operation40-65-sheet.png`, `-100-sheet.png`), Kino der Toten's
  lobby (`pc-fov-kino-65-100.png`), Nuketown with six bots, wide again
  after a death and a respawn (`pc-fov-nuketown-65-100-sheet.png`,
  `-100-after-death-sheet.png`). In Kino at 100 both scales read 1.0 from
  the hip (`pc-fov-kino-100-scales.log`), and the first eight frames of a
  full turn of the stick add the same angles at 65 and at 100 (0.68, 1.02,
  1.26, 1.70, 2.04, 2.22, 2.71, 3.06 degrees). `ctest`:
  `field-of-view-bo1`, `field-of-view-bo1mp`. Down a sight the view is the
  sight's times the same ratio, so a sight magnifies less at a wider view.
  **Seen on the Retroid Pocket Flip 2** (a debug app of its own with the
  game code built before this change, the app's Field of view at its 85:
  the log has `MW2_FOV=85` and `fov: the view is 85 degrees`): the three
  recorded checks pass, Kino der Toten at 59.3 frames a second over 113 s,
  Operation 40 at 56.4 over 123 s, Nuketown with six bots at 59.4 over
  186 s (`flip-fov85-bo1-*-report.txt`, `-game.log`), where the release's
  table has 59.8, 56.7 and 59.3.
  **Seen on the AYN Thor** (30 Nov 2026, a debug app of its own, the same
  three recorded checks at the app's 85 and with `MW2_FOV=100`, all six
  pass): Operation 40 at 102.6 and 104.5 frames a second, Kino der Toten
  at 115.7 and 115.8, Nuketown with six bots at 110.3 and 111.9
  (`thor-fov-operation40-85-over-100.png`, `-zombies-`, `-bots-`).
  **Seen on the AYN Thor at the app's widest, 110** (1 Dec 2026, android
  2297e60f, a debug app of its own, the recorded checks at 85 and with
  `MW2_FOV=110`, all pass): Operation 40 at 108.3 and 103.6 frames a
  second, Kino der Toten at 115.5 and 116.0, Nuketown with six bots at
  115.4 and 115.0; and two vehicle openings by `devmap` (Crash Site, its
  camp by the helicopters, 103.8 and 103.4; Redemption, the player flying
  the helicopter, 108.9 and 108.2). The main menu's room (the
  interrogation chair's view) is wider at 110 and whole; Operation 40's
  bar scene, the pistol and the rifle after it, the helicopter's cockpit
  with the pilot's hands and Crash Site's rifle show no arm ending in the
  picture and no part of a weapon missing; the briefing film is the same
  at both (`thor-fov-operation40-85-vs-110.png`,
  `thor-fov-menu-room-crash-site-85-vs-110.png`,
  `thor-fov-redemption-huey-85-over-110.png`, `thor-fov-kino-85-over-110.png`,
  `thor-fov-nuketown-85-over-110.png`). Nothing needed the console's view
  forced back. In both Nuketown runs the player had no weapon in hand and
  no ammunition on the screen, at 85 as at 110, as in the Flip 2's run of
  30 November and unlike the Thor's at 85 and 100 that day: the scenario's
  timed presses choose a class, and which one they reach was not
  established, so this is not the field of view's.
  **The campaign's scripted scenes at a wider view** (Windows, `devmap`,
  each level's opening at 100, some beside 65 or at the app's widest,
  110; `pc-fov-*-opening-100.png`, `pc-fov-vorkuta-start-65-vs-100.png`,
  `-kowloon-interrogation-65-vs-110.png`, `-pow-roulette-100-vs-110.png`,
  `-pentagon-65-vs-110.png`, `-wmd-sr71-65-vs-100.png`): the scenes
  between missions (the interrogation room, the briefings) are films and
  do not change; Operation 40's bar, Vorkuta's fight, U.S.D.D.'s
  aeroplane and car, Numbers' interrogation, Payback's roulette,
  Revelations' room, S.O.G.'s jeep, Executive Order, Rebirth, Victor
  Charlie's helicopter, Project Nova, Crash Site, WMD's cockpit (its
  visor is the same oval at 65) and Redemption's helicopter are wider and
  whole: no arm ends in the picture, and at 110 the roulette shows the
  player's own sleeves and chest joined. **The Defector (`hue_city`) is
  whole too**, where an earlier pass took the view for rolled some fifteen
  degrees after the swing through the window. It is not rolled: the scene
  hands the player a view that looks 10.7 degrees down, at 65 as at any
  other angle, and a picture that looks down has its upright lines lean
  outwards by the tangent of where they are across it times tan(10.7
  degrees), which is 9 degrees at the edge of the console's picture, 17
  at the edge of 100 and 20 at the edge of 110, and nothing in the
  middle. Measured in two runs at 65, four at 100 and four at 110, each
  with the view the title keeps (cg's angles, and the axes at cg + 0x8C130
  that `sub_821CFA58` makes from them) logged after the scene: player
  angles (10.7, -150.9, 0.0) in every run but one at 110 (-151.0), the
  left axis with no height, a roll of 0.00 degrees; and the
  middle of each wider frame, enlarged by the two tangents' ratio, lies on
  the 65 frame turned by 0 degrees of the 41 tried from -20 to 20
  (`pc-fov-hue_city-after-breach-65-100-110-same-view.png`). The stick
  brought the view level at 100 and at 110 and the door, the shelves and
  the pipes stood upright
  (`pc-fov-hue_city-after-breach-100-110-levelled.png`). Not seen: the
  levels past their first two minutes, a player with the pad.
- **Dead soldiers lie down** (Windows, `devmap cuba`, the three policemen
  killed in the bar; `pc-cuba-bar-corpses-before.png`, `-after.png`). They
  stood where they died in their model's bind pose: the figures taken for
  Woods and Bowman, who leave by the door animated. A corpse's body is the
  ragdoll's to pose (its animation tree holds the face's `f_death_v6` and
  nothing for the body), and the pose's controllers (sub_821AB308) hand
  the skeleton to the ragdoll (sub_823438B0) only where the pose's
  ragdoll "handle" is above zero as a signed number. The handle is the
  ragdoll body's address, in memory from `NtAllocateVirtualMemory`: below
  0x80000000 on the console, at 0x862DA07C here, so never above zero (four
  more places ask the same way). Black Ops' virtual memory is now where
  the console's is, 0x40000000 to 0x60000000, committed as it is handed
  out (`guest::kVirtualBase`, `kernel::AllocateVirtual`); the body is at
  0x401AA07C and the policemen lie on the floor. The other titles'
  memory is as it was: the five files preprocess to the same text for
  each of them. Not run: the multiplayer, a phone.
- **A purchase in Kino, and round 6** (Windows, nothing else heavy running;
  `pc-kino-olympia-bought.png`, `pc-kino-round4.png`, `pc-kino-later.png`,
  `pc-kino-purchase-round6.log`). The map's entities were read out of the
  running game's memory (the wall weapons, the perk machines, the doors and
  the box with their origins), and `setviewpos -350 -1265 130 180` stands the
  player at the Olympia's chalk outline: "Hold X to buy Olympia [Cost: 500]",
  X held, the points 500 to 0, the Olympia in hand (2/38), the prompt then
  "Weapon [500], Ammo [250], Upgraded Ammo [4500]". With `god`, the knife
  and the trigger while turning: round 4 at 5,208 points some minutes
  after, round 6 at 8,090 with a Double Points taken, 56.3 presents a second
  over the run, the longest frame 3.4 s once; **no stall in
  `Draw_EnsurePipeline`** in the ten minutes. A teleport to Quick Revive's
  origin put the player outside the map; no perk was bought.
- **Black Ops III's write past its reservation: the writer and what it
  hits** (its zombies from the disc image, Shadows of Evil played to Game
  Over; a local measurement build, nothing of it here). The 704 KB
  reservation from 826DF16C is the console library's heap being made
  (sub_826DEE20). With the page behind it read-only the first write faults
  at `862EB002` in **sub_826DEAB8, called by sub_826DFCE8** (the heap's
  commit of more pages under its allocate) from sub_82613F10 on the main
  thread at start: it rounds to 64 KB in absolute addresses and writes a
  block header's two bytes there. Without the guard the reservation is
  `8622B000` to `862DB000` and the two bytes change at `862DB002` (00 02,
  then 03 33 in another run); what lies there is the 512 KB block of the
  **"Stream" thread's stack** (ExCreateThread, thread 2, a 96 KB stack), at
  its lowest address, which the thread reaches only with its stack full: in
  use, not seen to be read. Reserved at multiples of 64 KB (the
  measurement's switch) the guard reports nothing in 170 s of the same
  play. Black Ops III now reserves at 64 KB beside Black Ops
  (docs/BO3-BRINGUP.md, Reservations at 64 KB).
- **Which released titles read a gamma surface's copy back linearised**
  (what `kPiecewiseReadBack` is about). It is not in the shaders: the fetch
  constant of the draw says `gamma`, so the dumps cannot be counted; a
  local build counted the binds in 250 s of a campaign level each, from
  the disc images. Modern Warfare 3 (`london`): 10,584 binds and more, 7
  pixel-shader translations, one copy (256x150); Modern Warfare 2
  (`roadkill`): over 18,000 binds, 7 translations, two copies (256x150 and
  1024x600); Call of Duty 4 (`bog_a`) and Advanced Warfare (`seoul`): none.
  In both that have it one translation makes the first ten thousand binds
  before the level is played and the rest come in play. So Modern Warfare
  2 and 3 have Black Ops' difference at a quarter-size copy. It is the
  glow's, and those two have `kPiecewiseReadBack` since
  ([rendering.md](rendering.md#gamma)).

- **Sound: there was none, on any device.** Every log of this title, the
  phones' too, ended "N callbacks, 0 frames submitted". Its XAudio2 (XDK
  11626) registers a render callback that begins by loading its object from
  where its argument points (sub_8251AEA8: `lwz r3,0(r3)`, then a branch to
  sub_8251ACD8) and registers the object itself as the context, as Advanced
  Warfare's and Black Ops III's do: handed the context, the callback waited
  on "events" read out of the object's table of functions and never took a
  frame. The driver now hands it the address of a word that holds the
  context (`runtime/apu/audio.cpp`, this title beside those two; the other
  titles' path is the same text as before). **Verified** on Windows: 11,249
  frames of 11,249 callbacks in 60 s, the dumped mix at 0.02 to 0.09 RMS;
  on the Flip 2: 112,519 of 112,519 in 600 s, 30 dropped, AAudio low latency.
- **The campaign's "ran out of voice states" was the same fault.** The
  title's "Sound Mix" thread (sub_8245EAA8) mixes six blocks ahead and then
  waits for the callback to take one; with no frame ever taken it ran twelve
  passes and stopped, nothing released a voice's state, and a level with
  enough sounds used all 222. With sound it ran 22,280 passes in a minute
  and the states in use stay under 30.
- **A campaign level's own end, into the next.** U.S.D.D. (`devmap
  pentagon`, the pad held forward) played to its end and loaded Executive
  Order by itself (`level: flashpoint`, its briefing, then "Infiltrate
  Baikonur Cosmodrome" in play): **verified** on Windows
  (`pc-pentagon-level-end-to-flashpoint-sheet.png`,
  `pc-flashpoint-after-pentagon-sheet.png`, the log of the same name) and on
  the Flip 2 at 58.6 frames a second over 480 s of play, the slowest two
  seconds 36.7 (`flip-pentagon-level-end-sheet.png`,
  `flip-pentagon-level-end-sound.log`). The Thor: not run.
- **"Five" and Dead Ops Arcade played** (Windows). "Five" with `god`, the
  trigger and the knife: 500 to 3,520 points over five minutes, the round
  marks counting up, a Double Points and an Insta-Kill taken
  (`pc-five-played-sheet.png`). Dead Ops Arcade with the two sticks: the
  score 1,234 to 2,950 and "Round 1 is Complete"; the script did not walk to
  an exit, so no second round (`pc-dead-ops-arcade-played-sheet.png`).
  With sound the title's opening movie plays for about a minute before a
  level started by `MW2_CONTENT_LEVEL` loads (63 s; 23 s before), unless
  Start is pressed. The app's Zombies entry now asks which of the three.
- **Kino on the Flip 2 with the read-back fix and sound**: the lobby's walls
  are there, 500 to 1,860 points, 59.6 frames a second over 145 s, the
  slowest two seconds 56.5 (`flip-kino-sound-gamma-fix-sheet.png`).
- **The first release's device checks on the Flip 2** (29 November 2026,
  the release-signed `.b1r` app, a fresh install). The disc image on the SD
  card was found by itself; **Build the game** asked to update the build
  tools (2 to 3) and built both libraries on the phone in 394.4 s (bo1:
  24.9 s recompiling, 165.0 s compiling; bo1mp: 26.0 and 177.5; 239 files,
  eight compilers at once, the battery at most 33.7 C), with the codes a PC
  builds (`bo1 0f43188b5e31`, `bo1mp 0922943fb3ce`); the launcher said
  Ready and the campaign started (`flip-release-ondevice-build-report.txt`,
  `flip-release-app-launcher-ready.png`). From the Zombies entry's list
  "Five" and Dead Ops Arcade started with that code; the release app takes
  no switches, so their frame rates are from the debug app started the same
  way, with `god` and a scripted pad: "Five" 500 to 900 points at 59.5
  frames a second over 90 s, Dead Ops Arcade "Round 1 is Complete" at 59.6
  over 84 s (`flip-five-dead-ops-from-picker-sheet.png`, the logs of the
  same names). `tools/visualqa`: `bo1-zombies` PASS at 59.6 over 113 s,
  `bo1-campaign` PASS at 55.6 over 124 s (the slowest two seconds 37.0,
  30% of the time under 54), `bo1-bots` PASS at 59.4 over 185 s
  (`flip-visualqa-bo1-*-report.txt`). The two campaign scenarios press
  Start three times first: without it the opening movie runs a minute
  (`devmap` queued at 59.7 s, at 14 s with it), "Five" is in play at 155 s
  and Operation 40's script ends on "Unable to Write to Default Save
  Device" (seen on Windows), because its presses land in the movie. The
  movie is the game's own (the documents, the two logos, the numbers
  station), as a console plays it at every start: it is left. A key event
  from `adb shell input keyevent 108` did not skip it; the scripted pad's
  Start does. The setup's third step offered "Add my DLC" for a game whose
  downloads this port does not support (gone since: below).
- **The same checks on the AYN Thor** (29 November 2026). The disc image in
  Downloads found by itself; the build tools updated 2 to 3; both libraries
  built on the phone in 233.7 s (bo1: 18.8 s recompiling, 91.5 s compiling;
  bo1mp: 19.6 and 103.1; the battery at most 30.0 C), the same two codes;
  the campaign started at 118 frames a second in its opening movie
  (`thor-release-ondevice-build-report.txt`,
  `thor-release-app-campaign-started.png`). `tools/visualqa`:
  `bo1-zombies` PASS at 114.9 over 113 s (the slowest two seconds 95.7),
  `bo1-campaign` PASS at 100.8 over 124 s (53.4; a pacing warning, 3 of 79
  seconds slow after the first visit, the slowest 45 frames of 120),
  `bo1-bots` PASS at 109.1 over 188 s (79.4)
  (`thor-visualqa-bo1-*-report.txt`). Sound in all three: a frame for every
  callback, 33 to 56 dropped. "Five" and Dead Ops Arcade were not run on
  the Thor. Both phones were left as found, the build tools put back to 2.
- **The release checks again, on `android` with World at War's deep-file
  index, and three things left open** (29 November 2026, `930189e`).
  - *No map packs asked for.* `Dlc.offered` is false for this app: the
    setup is two steps ("Step 1 of 2", "Step 2 of 2", then Done) and the
    main screen has no Add DLC (`Setup.afterBuild`, `Setup.steps`,
    `SetupStepsTest`; `flip-930189e-setup-step-*.png`,
    `flip-930189e-launcher-no-add-dlc.png`).
  - *The deep-file index changes nothing here.* The disc has 98 files, 96
    at its root and two in `$SystemUpdate`; none is further down than a
    folder. No file of drive D: was "not found" in any run, before the
    index or with it.
  - *Sound, from the mix* (`MW2_AUDIO_DUMP`, six channels, the Flip 2,
    the debug app with the same code): Operation 40 150 s at -19.8 dBFS,
    Kino 133 s at -22.6, Nuketown with bots 135 s at -24.7; nothing at
    full scale, no value that is not a number, spectral flatness 0.0004,
    0.0018 and 0.0005 (white noise about 0.5), lag-1 autocorrelation 0.96
    to 0.98. faster-whisper (large-v3-turbo) is sure of 33 segments of
    speech in Operation 40 (182 words) and 4 in Kino (its opening
    narration, 58 words). In the bots match its voice detector passes
    nothing of the stereo mix; on the centre channel alone, without the
    detector, it writes the announcer's lines (the mode's name, the lead
    taken, a spy plane). A frame submitted for every callback, 3 to 15
    dropped (`flip-930189e-sound-bo1-*.log`, `*.wav`).
  - *Operation 40's dips* (the Flip 2, `MW2_REPORT_SECONDS`). The 124 s the
    scenario counts are 13 s of the main menu's room, before `devmap cuba`,
    and 111 s of the level. The room runs at 46 frames a second with the
    graphics chip at 17.9 ms a frame while the scene is narrowed to 76 to
    92% of its width: the chip's limit, in a menu. In the level 12
    seconds are under 54; 7 of them are seconds in which pipelines are
    compiled for the first time, the other 5 are in the street's fight
    (860 to 3,200 draws, the renderer's thread at 12 to 19 ms a frame).
    The same scenario twice in one install, the shader and pipeline caches
    kept: the level at 59.2 frames a second with 6 slow seconds, all of
    them compiling, then at 60.2 with 1 (`flip-operation-40-first-visit.log`,
    `flip-operation-40-second-visit.log`). So: first-visit compiling, which
    every port has and a second visit does not, and a menu the Adreno 650
    does not draw at 60. One lead: re-reading textures is 4.7 ms of the
    renderer's 11.9 ms a frame here, more than in the five other ports'
    campaign scenarios on this phone (1.5 to 3.9 ms). Nothing cheap to
    change was found; nothing was changed.
  - *The Flip 2's gates on this commit.* The release-signed app freshly
    installed, the disc image on the SD card found by itself, built on the
    phone in 398.9 s (the same two codes), the campaign started; "Five" in
    play and Dead Ops Arcade's first round completed from the release
    app's Zombies entry (59.6 frames a second over 60 s in the release
    app's own log). `tools/visualqa`: `bo1-zombies` PASS at 59.8 over
    113 s, `bo1-campaign` PASS at 56.7 over 124 s (the slowest two seconds
    42.1), `bo1-bots` PASS at 59.3 over 185 s
    (`flip-930189e-visualqa-bo1-*-report.txt`).
  - *The AYN Thor's gates on this commit.* The same: two steps, the disc
    image in Downloads found by itself, built on the phone in 232.4 s (bo1:
    18.7 s recompiling, 90.9 s compiling; bo1mp: 19.7 and 102.4; the
    battery at most 30.0 C), the campaign started at 119 frames a second in
    its opening movie. From the release app's Zombies entry, in its own
    log: "Five" in play at 116.3 over 60 s (the slowest two seconds 73.4),
    Dead Ops Arcade's first round completed at 118.1 over 60 s (103.7).
    `tools/visualqa`: `bo1-zombies` PASS at 115.9 over 113 s (103.9),
    `bo1-campaign` PASS at 106.9 over 124 s (75.3), `bo1-bots` PASS at
    114.2 over 188 s (75.7); no file of drive D: not found; a frame of
    sound for every callback, 23 to 58 dropped
    (`thor-930189e-*`). Operation 40 at 120: the menu's room at 97 frames
    a second (the chip 6.8 ms a frame); in the level 39 of 111 seconds are
    under 108, 5 of them compiling, 22 of the others with the renderer's
    thread over the 8.3 ms a frame that 120 allows (up to 10.8 ms).
    Twice in one install: the level at 109.3 with 40 slow
    seconds, then at 114.6 with 19, none of them compiling, the renderer's
    thread at 6.6 to 8.6 ms (`thor-operation-40-*-visit.log`). Both phones
    were left as found, the build tools put back to 2.

## Open, in order

1. Operation 40 at 120 on the Thor: the renderer's thread in the street
   (6.6 to 10.8 ms a frame, 8.3 allowed; re-reading textures is the
   largest known part of it, above), and the main menu's room on both
   phones (the Flip 2 46 of 60, the Thor 97 of 120). First-visit compiling
   is every port's. A level's start points (`set start plane` did nothing)
   are open as before.
2. Black Ops III at 64 KB (above); whether World at War ever writes the
   32 KB it commits past a block; Black Ops III's shaders through both
   translators.
3. Zombies from the main menu's own entry; Dead Ops Arcade past its first
   round; a perk bought.
4. Online, Find Match plays a Team Deathmatch and Zombies through a relay
   ([multiplayer.md](multiplayer.md#black-ops-online-29-november-2026)).
   Open: a search that keeps to its playlist, private matches, two machines
   on System Link, hosting from the title's own menus with bots.
5. `T_R_VideoSizes` (this engine keeps the sizes in a global, 16-bit) for the
   phones' frame sizes; Bink's three; the title update and the downloads.
6. What T5Jool has and this port does not (above), each our own way:
   - **The downloaded Zombies maps and map packs.** They came as
     downloads that need a title update (The disc, above). The way is
     Advanced Warfare's
     ([dlc.md](dlc.md#advanced-warfare-map-packs-and-exo-zombies)): the
     player's own packages and update from the console's
     `Content\0000000000000000\41560855`, the update applied to both
     executables and those recompiled, the packages mounted, the app's
     Add DLC step switched on for this title. `Z:\Xbox 360 DLC` has no
     Black Ops folder (Advanced Warfare, Black Ops II, Black Ops III and
     Modern Warfare 3 are there), so the first step is the owner's own
     packages and update off the console. Nothing of it was looked at.
   - **A lowest preset of the title's own settings: done** (30 Nov 2026).
     Each of the settings the executables register was given its other
     value through the title's console on a Retroid Pocket Flip 2 (a debug
     app of its own, the app's 85 degree view, sun shadows forced on and
     the scene whole, the Turnip the app carries, a 60 Hz screen), seven
     seconds off and seven on, twice over, the view standing still; the
     figures are a second's means of the graphics chip's own time a frame
     and the renderer's thread's, without the first two seconds after a
     change. The street is Operation 40's in front of the bar (`devmap
     cuba`, firing a burst every two and a half seconds); the menu room is
     the main menu as it comes up, which the title's own console takes the
     commands in without `devmap`. The room's camera drifts and the phone
     warmed over the run (23.2 to 25.0 ms with everything on), so a
     difference under about half a millisecond there, and 0.4 in the
     street, is noise:

     | Setting, off against on | Street: chip, thread (ms saved) | Menu room: chip, thread (ms saved) | The picture |
     |---|---|---|---|
     | `sm_enable 0` | 1.1 of 13.9, 1.2 of 6.3 (2544 draws to 1776) | 4.2 of 23.6, 0.8 of 7.1; 35.7 to 42.7 frames a second | the menu room's table is dark: the lamp over it lights it no more; the dark street shows no difference |
     | `r_dof_enable 0` | 0.2, 0.0 | 1.5 of 23.2, -0.1; 36.0 to 37.9 frames a second | the screens on the room's far wall are sharp where they were blurred; the street has no blur either way |
     | `fx_marks 0` | 0.4, 0.2 | -0.4, -0.3 | none seen |
     | `r_lodScaleRigid 4` | -0.3, -2.1 (slower) | 0.4, 0.5 | none seen |
     | `r_lodScaleSkinned 4` | 0.0, 0.2 | 0.7, 0.3 | none seen |
     | `r_dlightLimit 0` | 0.3, 0.1 | -0.2, 0.0 | none seen |
     | `ragdoll_max_simulating 0` | -0.1, 0.0 | 0.0, 0.6 | none seen (nobody died in view) |

     So two of the seven help and the other five were left out: whether the
     console's build obeys those five at all was not established, since the
     log has no answer from the console and no picture changed.
     The **Lowest** preset of the app (`GraphicsPresets.LOWEST`, Black Ops
     only: `Title.hasDepthOfFieldSwitch`) is sun shadows Off
     (`MW2_SHADOWS=0`), depth of field Off (`MW2_DOF=0`, new:
     `gpu/d3d_hooks.cpp`, `live::SetDepthOfField`, with a row of its own on
     the Advanced page and in the game's menu) and the 3D scene always
     smaller (`MW2_SCENE_SHARE=70`), at the frame rate the device keeps. With
     those three given at the start the menu room ran at 56.9 frames a
     second with 13.8 ms of the chip a frame where it had 35.7 and 23.6,
     and the street at 60 with 11.0 ms where it had 13.9 (that second
     street view stood half behind a pillar, so it is not the same view).
     Pictures: `flip-lowest-street-on-off.png`,
     `flip-lowest-menu-room-on-off.png` (each setting on, then off),
     `flip-lowest-menu-room-preset.png`, `-bar-preset.png`,
     `-street-preset.png`. `GraphicsPresetsTest` (236 of the app's unit
     tests pass). **Not seen:** the preset chosen by touch in the app on a
     phone (both phones were taken by then); the Thor; Kino der Toten and
     a match. On Windows `MW2_DOF=0` is said at the menu (`depth of field:
     none` in the log) and Operation 40's bar, loaded after it, has the
     men behind Woods sharp where they are blurred without it
     (`pc-dof-operation40-bar-on-vs-MW2_DOF0.png`): a level's load does
     not put it back.
   - **Achievements.** The runtime has no code that names an achievement
     (the executables import no achievement function of their own; the
     write would be one of the XMsg requests, **not traced**). To do:
     find the write, keep what is earned in the player's folder with the
     date, show a line over the game, and list them in the app.
