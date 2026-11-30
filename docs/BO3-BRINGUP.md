# Black Ops III (Xbox 360, title 4156091D): bring-up log

Titles `bo3` (default.xex, the multiplayer) and `bo3zm` (default_zm.xex, the
zombies); the Xbox 360 game has no campaign. Windows, and a first boot on
Android. Every state below says how it was seen; what was not seen is listed
as open.

## The files

- The disc has only `core_*` fastfiles (version 595). The multiplayer, zombies
  and front-end zones are in title update 5 and Compatibility Pack 1 (version
  606), which the disc's executables refuse.
- The update's `default.xexp` and `default_zm.xexp` apply to the disc's
  executables (0.0.0.5 to 0.0.8.5, XenonRecomp's patcher), and the two titles
  are those patched executables (`bo3/tu5/`, not in the repository).
- The player's packages are read where they lie (`MW2_DLC_DIR`, or `dlc`
  beside the game): the update is mounted as `update:`, the others as the
  title asks for them.

## Recompiling

50,989 functions (multiplayer) and 50,747 (zombies), 168 jump tables each
(161 from XenonAnalyse, 7 from `tools/intext_switch_tables.py`), 61 function
extents. `tools/extra_instructions.py` writes 1,006 hooks for each: nineteen
instructions the pinned recompiler has no case for, and two it writes without
their dot, `rldicl.` (6) and `rlwimi.` (2), which must set cr0. The Lua
interpreter tests a boolean with `rldicl.`, so every `false` read as true and
the menus asked for a module only a campaign would have
(`T6.Menus.Bracket`). No earlier title has either instruction (their images
were scanned), so their configurations and game-library statements are as
they were.

## What the kernel had to learn

- A licence of bit 0 alone is told to the title as every bit. Treyarch's
  engine takes it for a trial that counts only signed in to Xbox Live
  (sub_826528F8), and Compatibility Pack 1, The Giant and Awakening are
  licensed so: the title asked to download Compatibility Pack 1. The reading
  is Black Ops II's port's (spartansprm/BO2-Android-xbox360,
  `android/game/dlc_license.h`, GPL-3.0); no code was copied.
- A package's folders are listed (ReadVolume::Children). The title walks each
  package folder by folder and finds a sound bank by its name and the folders
  above it; with the root's files alone it read the update's banks from the
  disc and gave up (`snd_bank.cpp:1352`).
- The renderer translates `getWeights` (41 of the 263 pixel shaders seen).

## Milestones on Windows (RTX 5080, 1280x720)

| State | How it was seen |
|---|---|
| `Press A to Start`, no Lua error | frames, log |
| Brightness, Safe Area, the main menu (Multiplayer, Freerun, Zombies, Find LAN Game, Play Online) | frames |
| Multiplayer's local lobby, Combine, Team Deathmatch, the countdown, the loading screen, Choose Class | frames |
| In the match: the HUD and the map, the pad moves and turns the player, the magazine counts down as the trigger is held (30, 24, 9) | frames |
| `bo3zm`: the zombies' lobby (Shadows of Evil), the match starts, 500 points, `Game Over, You Survived 1 Round` with nobody playing | frames |
| The world | drawn in both titles (frames): a resolve fetched as a tiled volume, a depth and a colour copy at one address, a depth resolve running on into the next surface, colour format 10, and the streamed images' moves |
| Multiplayer with bots (Setup Bots, 3 a side, Combine) | frames and the scoreboard: the bots kill each other, the scripted player moves, fires, reloads and dies; 58 to 60 frames a second |
| Find LAN Game between two copies on one PC (`MW2_NETWORK=lan`) | frames: the host's lobby is listed, joined (2 Players in both lobbies) and one match is played by both |
| `bo3zm`: Shadows of Evil to `Game Over` and the After Action Report | frames; the scripted player kills nothing, so round 1 only |
| `bo3zm`: Shadows of Evil past round 1 | `Game Over, You Survived 2 Rounds`, 8 kills with the knife, 1,560 points (frames, the test drive below) |
| `bo3zm`: The Giant, from the owner's pack read where it lies | Change Map lists Shadows of Evil, The Giant and Der Eisendrache; The Giant's opening film plays (about 150 s, or `A` skips it), the match starts at the mainframe and ends in `Game Over` in round 1 (frames) |

The runs were driven by `MW2_INPUT_SCRIPT="20:a,28:a,36:a,46:a,56:a,84:a,90:a"`
(the zombies' `36:a` is Start Game; `35:down,36.5:a,40:down,42:a,46:up,47.5:a`
in its place picks The Giant). About 42 frames a second in the match, with
the diagnostics on.

**The zombies' test drive.** Fixed times cannot aim, and a player who stands
still is down within 35 seconds of the first round. The drive reads the
dumped frames while the game runs and writes `MW2_INPUT_LIVE` lines: it
waits for the HUD, turns the view by the mouse (`turn1000/0:1`, three times),
then keeps what is green in the frame in the middle (the doorway the first
zombies come through) and uses the knife and the pistol twice a second. A
turn of the mouse is not the same angle at every frame rate, which is why
it steers by the picture. It is not in the repository (it needs the frames
of a diagnostics build and this PC's paths).

## The Vulkan validation layer, and the GPU resets (26 November 2026)

A multiplayer match and a zombies match were run under
`VK_LAYER_KHRONOS_validation` 1.4.363 with GPU-assisted validation
(`VK_LAYER_ENABLES=VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT`), 200
seconds each, one copy alone.

- Two pixel shaders were not valid SPIR-V: a texture slot fetched both as a
  volume and along two axes (`getWeights` of a volume) took the last fetch's
  dimension, and the other fetch asked the image's size in two components.
  A slot any fetch reads as a volume is a volume now; the layer has nothing
  to say of the shaders since.
- Once in a run, at a loading screen: `vkQueueSubmit` signals a semaphore
  the swapchain may still be using (the presenter has a semaphore for each
  frame slot, not for each image). It is the same for every title and was
  left as it is.
- Nothing else: no error of GPU-assisted validation in either match.

Windows logged no NVIDIA reset (nvlddmkm 153) in any of some forty runs that
night: under validation, without it, two copies at once, and one that
presented four frames a second for its whole length. That last state is what
preceded the resets of the evening before, and it is not a hang: the log
says `the window took no frame in 250 ms`, which is the window covered by
other windows (three other agents' games were open). The resets of the
evening before came with up to nine game copies of four agents on the card,
and were not reproduced with this title alone.

## The freeze in the zombies (gpu/memory_watch.cpp)

`Loosen` left a page Loose and read-only when a writer was put aside between
making it writable and marking it (the page was armed again in between):
every write then faulted for ever. The zombies stopped there about twenty
seconds into a match in 2 runs of 6 (a worker spinning on one store in
sub_8247C450, the main thread waiting for its job; lldb, and a diagnostic
that found the page Loose with `PAGE_READONLY` after 20,000 faults and let
the match go on once it made the page writable). A Loose page is made
writable at its next fault. Thirteen zombies matches and five multiplayer
matches since, on Windows and on the Thor, none stopped. The change is in
`android` by itself (7a1973a), after a run of each of the four games with
it on an AYN Thor.

## Android (26 November 2026)

The `bo3` flavour (`com.bo3.recomp`, an orange emblem with a diamond):
`libbo3.so` is the multiplayer and has the place the other apps' campaign
has, `libbo3zm.so` is the zombies and has their multiplayer's. The game
package holds `libbo3game.so` and `libbo3zmgame.so`
(`config/abi/bo3`, `config/abi/bo3zm`: the statement is the code's hash).

**One set of game code, from the disc and title update 5.** The game folder
has the disc's files with the disc's two executables, and the `dlc` folder
beside it the player's packages as the console keeps them: the title update,
Compatibility Pack 1 and the map packs. At every start the runtime applies
the update's `default.xexp` (`default_zm.xexp`) to the disc's executable in
memory and runs it when its image is the one that was recompiled
(`runtime/install/install.cpp`, as Advanced Warfare's updated multiplayer).
The packs are only read. Nothing is built for a pack.

| State (AYN Thor, debug app `com.bo3.recomp.bo3`, the game libraries built on the PC) | How it was seen |
|---|---|
| `Press A to Start`, the main menu, the local lobby, Choose Class | screenshots; 57 to 60 frames a second |
| A multiplayer match on Combine, the scripted player walking and firing | screenshots; 42.7 frames a second over 169 s of play (45 to 57 on the overlay) |
| Shadows of Evil to `Game Over` | screenshots; 56.5 frames a second over 64 s of play |

**With no PC (26 November 2026).** The app's steps are three, in this
order, and each was done on an AYN Thor through the app's own screens (taps
over adb, screenshots):

1. *Install & Play* finds the disc image and sets the game up to play from
   it: the two executables and the picture are copied, a few seconds. The
   disc's sound banks are two folders down (`snd\en\<bank>`), so the image's
   volume holds its deeper files and lists its folders for this title
   (`kernel/volume.cpp`). Copied instead, the installer takes the `.xpak`
   files, `video\` and `snd\<language>\` as well (`install/install.cpp`; the
   copy was not run on a device).
2. *Add DLC*, the folder `4156091D` chosen in the system's picker: title
   update 5 and Compatibility Pack 1 (2.0 GB) were in the dlc folder ten
   seconds later, and the build started by itself.
3. The build: both libraries from the image and the update, the statements
   the PC's (`InTextTables.kt`'s tables and the patched executables are the
   script's and XenonRecomp's to the byte).

| | AYN Thor (Snapdragon 8 Gen 2, 16 GB) | Retroid Pocket Flip 2 (Snapdragon 865, 8 GB) |
|---|---|---|
| recompile, each title | 36 s | 47 s |
| compile, each title (201 and 202 files) | 226 and 229 s | 378 and 368 s |
| the whole build | 529 s | 842 s |
| compilers at once, least free memory | 8, 10.3 GB | 8, 4.0 GB |
| hottest battery | 31.0 C | 33.2 C |

The Flip had no room for the image (8.7 GB): its game files and packages
were pushed over adb, and only the build went through the app there. Both
devices had toolchain package 1; package 2, which this app's kit names, was
installed over adb for the runs and package 1 put back after.

**Compatibility Pack 2 is needed too.** With the update and Pack 1 alone
the multiplayer says `In order to play multiplayer, you need to download
new required content`; with Pack 2 added it plays. The app counts both as
missing until they are there (`Dlc.kt`).

**A thread's data.** The image says a thread has 8,568 bytes of its own
(the earlier titles' say 36 to 56); the runtime gave each 512 and did not
copy the image's beginning of them. The rest lay in whatever the heap gave
next, another thread's block among it. The engine keeps there how many
times a thread has entered each of its critical sections, and enters only
at zero (sub_82651B80): from section 106 on the count was outside the
block. `kernel::CreateThreadBlock` sizes the block by the image now. This
is the likeliest cause of the errors listed under Open as "reading memory
another thread has not finished with", and of `Exceeded limit of 80
'physpreset' assets` on the Thor: a match uses 32 of the 80 (read from the
pool on Windows), and the error is raised when the pool's list of free
entries is empty, not at a count. It was not seen again in the three device
matches since, one of them before the change, so that is not shown; the
error now logs each pool with no free entry and its count
(`engine_log.cpp`), which tells a list that lost entries from a pool that
ran out.

**Frames a second on the bundled Turnip driver** (`driver:
libvulkan_freedreno.so (adrenotools)` in every log; the scripted player
walking and firing; game code built on a PC, the statement the device's;
`MW2_REPORT`, every run recorded with `adb screenrecord`). The figures of
the rounds before were Qualcomm's own driver's: the worktree had neither
the Turnip package nor libadrenotools (`android/fetch_deps.sh`).

| | in play | the chip's frame | the chip at work |
|---|---|---|---|
| Thor, multiplayer on Combine, first run and second | 55.6, 56.5 | 5.5 ms | 31 to 35% |
| Thor, Shadows of Evil | 56.7 | 6.7 ms | 38% |
| Flip, multiplayer on Combine | 55.1 to 55.7 | 14.2 to 15.3 ms | 79 to 84% |
| Flip, The Giant | 58.4 (26.2 before the loops below) | 15.5 ms (37.5) | 91% |
| Flip, Shadows of Evil, before the crossing jumps below | 23 to 33 | 31 to 44 ms | 98% |
| Flip, Shadows of Evil, with the 30 dispatcher shaders left out | 58.4 | 13.4 ms | |

The Thor is not held by its chip: the title's own 60 a second is what it
runs at. The Flip's scene is at 70% of its width and height nearly all the
time (`MW2_SCENE_DYNAMIC`), and the Thor's is drawn smaller too (76 to 92%
in half its frames) though its chip is idle two thirds of the time: the
rule that shrinks it measures against the 120 Hz display there, which is
open.

Two things were the zombies' frame on the Flip, both the shader
translator's dispatcher ([shaders.md](shaders.md#backward-jumps-as-loops)):
a glow in the HUD that loops 121 times a pixel (32 ms a frame in The Giant),
and the lit surfaces' `if`/`else` (26 ms in Shadows of Evil). Both are
emitted as loops and selections now. Shadows of Evil and The Giant were not
measured again on either device after the second change and the merge of
`android` (the Thor's 56.7 is with both).

**Add DLC on the Thor, through the app** (26 November, taps over adb):
Install & Play found the image in a folder of Download and set the game up
in six seconds; Add DLC, the folder `4156091D` chosen in the system's
picker, copied title update 5, Compatibility Packs 1 and 2, The Giant and
Awakening (4.0 GB) in under five seconds and named each. The merge of
`android` had Modern Warfare 3's rule for packs (a `dlc<n>.id` marker)
applied to this title, which then used none of its packs and asked for its
required content; `kernel/content.cpp` leaves it out.

**The frames** (`tools/visualqa`, every frame of each recording). On the
Flip: multiplayer, second run, nothing but the player's own muzzle flashes;
its first run, with the pipelines compiled as they are drawn, one frame of
a flat wash with the HUD over it. The Giant: a panel of the teleporter drawn
with another texture for one frame, twice in two seconds, 25 s into the
match; not looked into. One multiplayer run in five on the Flip ended in a
lost device after a five second stall (before the dispatcher changes; not
seen since, in four runs).

**The round of 26 November, afternoon** (the build with `android` merged to
`821d28f`; Turnip in every log; `tools/visualqa` over every recording and a
look at each frame it named).

| | in play | |
|---|---|---|
| Flip, multiplayer on Combine, first run and second | 56.4, 56.1 | muzzle flashes only; no flat wash on the first run |
| Flip, The Giant | 57.5 | muzzle flashes and snow only, with the lighting table read at its bind (below) |
| Flip, Shadows of Evil | 57.8 | the far end of the street drawn as flat rectangles for a second as the zombies arrive: open |
| Thor, multiplayer on Combine, first run | 56.5 | the scene whole in every frame, the chip at work 33% of the time |

- **The Thor's scene kept its size** at the time: the title then made 60 a
  second at most (see "Past 60 frames a second" below, which ended that).
- **Models lit wrongly for one frame** (the teleporter's door and pad, the
  held weapon, a zombie's arm; the "panel's texture" above). The model
  lighting table, a 512x256x4 volume as Modern Warfare 2's, was read again at
  the end of each segment that binds it and found half written: four or five
  such frames in 46 s of standing still in The Giant on the Flip, none in
  three runs with the table read once, where the frame first binds it
  (`MW2_TABLE_AT_BIND`, on for this title alone then; since, every rewritten
  texture in every title is read so, `MW2_TEXTURES_AT_BIND`). Not seen on Windows
  either way.
- **The zombies' start.** The launcher's ZOMBIES entry starts the zombies'
  executable with no launch data (`TitleUpdate.zombiesLaunchData` is Advanced
  Warfare's Exo Zombies'), and the executable opens at its own lobby. Twice,
  on a Flip whose new app had only run the multiplayer, its first start
  showed the main menu instead, where A is Multiplayer; the start after was
  the lobby. Not looked into. A test's `run_request.txt` is written again by
  the launcher's direct launch, so a second line in it never reaches the
  game.
- The Thor's zombies of this round are not counted: `adb push` of the game
  folder stopped at 111 files of 380 (`copy response: EOF`), and a
  multiplayer run on it ended in `Could not load default asset`.

**The chequerboard moves (26 November, evening).** The image
pool's move function takes flags, and with bits 3 to 8 set the block is
every other 128 bytes of a 4 KB or 8 KB piece, the other 128s in the next
piece: two blocks lie in each other's gaps, and a second vertex shader
copies them a piece a draw (`image_move.cpp`). Taken for plain moves, they
matched no draw and were made whole at the end of the frame after, late and
over the other block's half: 4,517 of 22,309 moves in a hundred seconds of
Shadows of Evil on Windows, none since (`image pool:` in the log, 0 at the
end of their frame). It was the Flip's flat far street (the round below).

What it is not: the one flat frame in several thousand on Windows. That is
still there at the same rate with the moves right (2 in 12,100 frames of
one copy alone; `MW2_FLASH_LONE=6` marks them), and is not the shadow of
guest memory (seen with `MW2_NO_SHADOW=1 MW2_KEEP_VERTICES=0`), the scene's
size (seen with `MW2_SCENE_DYNAMIC=0`), a slow ring consumer or a vertex
constant that is not a number. In the marked frames looked at (about a
dozen) a thin streak or a wide flat band, the colour of the zombies' eyes
or of the fog, starts at a zombie's head, and the streak is there some
frames either side: it looks like the eyes' trail drawn from a point that
is not the zombie's. Its vertices were not caught, so that is a guess.

That a draw's vertices past its declared piece write nothing is read from
the layout (the pool's sources come in pairs 4 KB apart, each as long as
the other, which only fits if each has half), not from a console: with all
of them written the far street was flat rectangles in dozens of frames a
run, with the piece alone in none beyond the streaks above.

**The round of 26 November, night: both phones, and the merge into
`android`.** The apps are the debug builds of the branch with `android`
merged (`ae96179`: the guided setup, what a device keeps measured), but for
the first three rows, which are of the commit before that merge; Turnip in
every log; every run recorded, `tools/visualqa` over the recordings and a
look at each frame it named. Frames a second are of the seconds of the
match.

| | in play | the chip | the frames |
|---|---|---|---|
| Thor, Shadows of Evil, from the app's own install (below) | 57.6 | 6.6 ms, at work 37% | the player's own tracers only |
| Thor, The Giant | 58.6 | 8.4 ms, 49% | clean |
| Thor, multiplayer on Combine | 56.5 | 5.6 ms, 32% | muzzle flashes only |
| Thor, Shadows of Evil, the merged launcher's ZOMBIES entry | 58.7 | 6.1 ms, 35% | |
| Flip, Shadows of Evil, two runs | 58.4, 58.3 | 13.8 ms, 80% | no flat rectangle; a thin streak for one frame, once and five times (open) |
| Flip, The Giant | 58.7 | 14.7 ms, 86% | muzzle flashes and snow only |
| Flip, multiplayer on Combine (the commit before the merge), two runs | 56.0, 56.1 | 14.1 ms, 78% | |

- **The Flip's flat far street is gone.** Counted as frames unlike both
  their neighbours over more than a twentieth of the picture, in the eighty
  seconds of recording around the zombies' arrival: 100 of 4,271 before
  (`c6d16c5`), 0 of 4,569 and 0 of 4,577 now. The log's count of moves made
  late: 6,535 of 30,464 before, 0 of 36,159 and 0 of 39,668 now.
- **The Thor's install was the app's.** Install & Play found the image in a
  folder of Download and set the game up to play from it in five seconds;
  Add DLC, the folder `4156091D` chosen in the system's picker, copied the
  update and the four packages (4.0 GB) in three seconds, and Shadows of
  Evil, The Giant and a multiplayer match were played from that. Done again
  with the merged launcher, where the one large button is *Install the game
  files*, then *Add DLC*, then *PLAY*: Black Ops III keeps the install
  screen and is not in the guided setup, whose order is disc, build, packs
  (`Setup.guided`).
- **The rate's steps stopped at 60** (`adaptive.cpp`) while the title made
  60 at most; since "Past 60 frames a second" they are the other games'.
- The Flip's scene is at 58% of its width in three quarters of the frames
  (70% before the merge of `android`, whose floor is lower).

**The other four games on this build** (`tools/visualqa`, the ten
scenarios, the test apps beside the owner's). On the Thor, 117.1 to 118.9
frames a second, eight passed at once and two did not:

- `mw3-bots`: the held weapon and the arm drawn black for one frame, 82 s
  into the run; three more runs passed. A model lit by nothing for a frame
  is what this title's lighting table read half written looks like (above);
  Modern Warfare 3 read its table at the segments' ends then
  (`MW2_TABLE_AT_BIND` was off for it; since, `MW2_TEXTURES_AT_BIND` reads it where the frame first binds it), and no run of `android` by itself was
  made to say whether it is seen there.
- `aw-shadows`: the run ended 57 s in, while Solar loaded. The debug
  build's dump of every thread's stack at a `STALL` (`crash.cpp`) faulted
  inside the unwinder (`SIGILL` at an `autia1716` of libunwind's
  `stepWithDwarf`); the run after passed at 118.5. Not this branch's code:
  an app built from `android` alone (`8b7d1a6`) ended the same way in one
  run of three. Not in a release build, which has no such dump.

**Again with `android` at `8b7d1a6`** (the frame slots' kept vertex data,
Advanced Warfare's field of view; the branch at `6ddc0ad`), the ten
scenarios on each phone and Shadows of Evil on the Flip:

- The Flip: ten of ten, 59.7 to 60.4. Shadows of Evil: no flat rectangle,
  no move made late, and the thin streak in nine single frames of a match
  of 4,400.
- The Thor: eight of ten, 117.3 to 118.7, `mw3-bots` among them. The two:
  `aw-campaign`, the whole frame washed bright for one frame in the drop
  pod, 94.6 s into the run, in one run of four (a run of another branch
  without this one's changes had the same at 93.0 s that day); and
  `aw-shadows`, three runs of three, each a single frame late in the walk
  where a door post or a wall's edge crosses the left of the picture in a
  fast turn, or the view passes a dark doorway: the check's own mistake,
  the picture whole in each. The walk is wider since that merge
  (`MW2_FOV=85` where the scenario had set `cg_fov`), and the one run of
  `android` alone that finished passed.

Open on Android:

- A thin streak, white or yellow, from a zombie's head across the picture
  for one frame: one, five and nine such frames in three Shadows of Evil
  matches of 3,400 to 4,400 frames on the Flip, two in 12,100 frames on
  Windows (above).
- The copied install was not run on a device.
- Setup on a PC (`setup.ps1 -Game bo3`) does not exist.

## Past 60 frames a second (27 November 2026)

**What held it at 60.** Not the present interval (the runtime asks D3D for
an immediate flip, as for the other games) and not the guest's blank (a
blank at 120 Hz left a match at 60.0): the title's vsync dvar, a bool whose
pointer is at 0x83820150 (zombies 0x83858360). The swap callback the title
gives D3D (sub_824A2848, D3DDevice_SetSwapCallback's one caller) sets each
flip's blank to the last one's plus one while it is on, and the render
thread waits for the flip before the next frame (sub_82478270 polling
D3D's pending-swap count), so frames came at the guest's 60 whatever the
limit. Its com_maxfps is read by Com_Frame (sub_8264DFD0) only while vsync
is on. The console cannot be asked for either (the dvars go by hashes), so
the runtime writes the dvar's value at every present while the title is
off the console's pacing and puts the title's own back on it
(`d3d_hooks.cpp`, `TitleVsync`, `T_DATA_VsyncDvar`), and holds a limit under
the display's rate itself (`HoldToLimit`, as Call of Duty 4's). The 60 caps
in `adaptive.cpp`'s steps and the scene rule's frame time are gone.

**Windows** (RTX 5080, 240 Hz, a match on Combine, frames counted between
dumps 10 s apart): no limit 60.0 before, 237 with the dvar off; a limit of
120 holds 119.4 to 119.5; 60 is the console's 59.6 to 59.9.

**The game's timing at 120 against 60** (Windows, the same build, the
scripted player):

| | 60 | 120 |
|---|---|---|
| match clock, 70 s of wall time | | 9:40 to 8:30, 70 s |
| server frame (sv thread, sub_8267F438), multiplayer | 50.1 ms | 50.0 ms |
| server frame, Shadows of Evil | 50.0 ms | 50.0 ms |
| KN-44, trigger held 2 s | 21 rounds, 10.0 a second | 21 rounds, 10.3 a second |
| reload, press to a full magazine | 1.50 to 1.77 s | 1.37 to 1.64 s |
| walk 1 s forward, back, left, right (the minimap's shift) | 14, 15, 15, 14 px | 15, 14, 14, 14 px |
| mixer frames, xma errors (no sound device) | 25,085, 0 | 25,082, 0 |

The rates and times agree within a frame dump's 0.27 s; the server, which
runs the zombies, the rounds and the scripts, keeps its 20 frames a second
on its own thread at either rate. No `Com_Error` or `[E]` in the runs.

**AYN Thor** (debug app, Turnip, `MW2_REPORT_SECONDS`, the mean of the
seconds of play after the first ten, the slowest second in brackets):

| | limit 60 (before) | limit 120 |
|---|---|---|
| Shadows of Evil | 59.0 (51) | 105.7 (60) |
| The Giant | | 107.0 (62) |
| multiplayer, Combine | | 110.6 (70) |

On the Retroid Pocket Flip 2 (60 Hz) the limit is 60 and the pacing the
console's, as before: Shadows of Evil 57.5 (43) on a first run that compiled
its pipelines in play and 59.4 (50) on the second (58.3 and 58.4 in the
round of 26 November). At 120 on the Thor the processor is what the late
frames wait for (19 to 63% of the time; the chip 4.6 to 6.0 ms a frame).
Open: the scene rule draws the scene smaller where the processor is late
(The Giant at 58 to 70% of its width, Shadows of Evil 76 to 100%), which
does not help a frame the chip is not late for; a second multiplayer map
and the Thor's 1% low over single frames were not measured.

## Every mode and map (27 November 2026)

**The console's queue.** `Cbuf_AddText` is found in both executables
(multiplayer sub_8263A6A0, zombies sub_82631630: the "p<digit> " prefix
parse, then the client's buffer; `title.h`), so `MW2_CONSOLE` and the app's
console reach the title, and `MW2_TRACE_CBUF` shows what the menus queue.
Commands work; dvars work by name where the title registered them so
(`cg_drawFPS 1` drew the counter). The local lobby's Start Game queues
`lobbyLaunchGame 1 <map> <type>`, which ignores its arguments and takes
`ui_mapname` and `ui_gametype`: the runs below set those after the lobby's
`exec gamedata/configs/mp/mp_default_gamesettings.cfg` and before the launch.
A guest does not get a map set that way (it loads the lobby's own and drops,
`Script file not found: scripts/mp/<map>.gsc`), so the two-copy runs keep
the lobby's map. `map <name>` from the main menu fails (`mem_pmem.cpp:645`).

**Looking by touch.** `AimAssist_UpdateGamePadInput` is sub_821634E8
(zombies sub_82163388): it copies the input's pitch at +8 and yaw at +20 to
the output before anything else, as Modern Warfare 3's does. The local
client is a byte at +52 (`T_AIM_INPUT_LOCAL_CLIENT_BYTE`). The turn rates
(sub_821614E0) are multiplied by state + 168, tan(half the view's height)
over 0.75 * tan(32.5 degrees). With these, `mouse_look.cpp` turns the view
by a finger's angle in BO3 too, where before it fell back to the stick.
Measured on both phones (below): every swipe turned the view by what it
asked for at the default 13 degrees a centimetre.

**What the packages hold** (`tools/stfs.py`): Compatibility Pack 1 has the
twelve base maps, the four Freerun courses and Shadows of Evil; The Giant is
zm_factory; Awakening has mp_crucible (Gauntlet), mp_rise, mp_skyjacked and
mp_waterpark, plus zm_castle (Der Eisendrache). Eclipse (Zetsubou No Shima),
Descent (Gorod Krovi) and Salvation (Revelations) are not on this PC:
untested. The 360's zombies lobby offers only the classic mode (Start Game,
Change Map, GobbleGum, Weapon Kits), so there is no Nightmares to test.

**Windows** (RTX 5080, diagnostics build of `bo3-modes`, a fresh profile
each run, frames dumped and looked at, 150 s runs, frames a second of play):

| | result |
|---|---|
| Team Deathmatch on all 16 multiplayer maps: mp_apartments, biodome, chinatown, ethiopia, havoc, infection, metro, redwood, sector, spire, stronghold, veiled; Awakening's crucible, rise, skyjacked, waterpark | pass: each loads and plays, no `Com_Error`, 45 to 60 (two copies at once) |
| Every mode on Combine: FFA, Domination, Hardpoint, S&D, Demolition, CTF, Kill Confirmed, Uplink, Safeguard, Gun Game, Sticks and Stones | pass: each loading screen names the mode, the match runs, 58.5 to 59.3 |
| `clean` (Fracture), `prop` (Prop Hunt) | not on the 360: `Script file not found: scripts/mp/gametypes/<type>.gsc`; the menus don't offer them |
| Bots (bot_maxAllies 5, bot_maxAxis 6), Domination on Aquarium | pass: the player is killed by a bot (killcam), 53.1 |
| Freerun: mp_freerun_01 to 04 | pass: each course loads at its start, 58.7 to 59.3 |
| Zombies: Shadows of Evil, The Giant, Der Eisendrache | pass: each map's match plays to `Game Over` in round 1 (the scripted player doesn't fight), 56.0, 57.2, 59.0 |
| Find LAN Game, two copies (`MW2_NETWORK=lan`) | pass: the guest joins the host's lobby (2 Players) and plays the match on Combine |
| The relay, two copies (`MW2_NETWORK=server`, mw2-relay built from `relay/` in WSL) | pass: Find LAN Game through the relay, 2 Players, the match on Combine, until the idle guest is kicked for inactivity |
| The project's own relay, two copies (`MW2_NETWORK=server MW2_SERVER=mw3.yassin.app:3074`, `bo3-owner`, 29 November) | pass: the host's Multiplayer lobby is listed in the guest's Find LAN Game, 2 Players, both spawn on Combine; the same with two copies of `bo3zm`: the Zombies lobby listed, 2 Players, both in Shadows of Evil and each sees the other |
| Play Online | not available, and says so. Signed out (the default) the menu asks for a profile on Xbox LIVE (`XamShowSigninUI`, flags 1000002) and took no answer in silence; the runtime now writes the title's delayed error (`T_DATA_LiveErrorText`), and the error box names Find LAN Game. Signed in (`MW2_LIVE=1`) the title asks Live's title storage for `content_ids_1_ww.csv` (`_ea`, `_ja` by region; sub_826D9A00: XStorageBuildServerPath, then an enumeration the kernel does not answer, then a download of at most 1 KB), fails with "Could not download required information from title storage" and starts itself again; its lobbies behind that are the publisher's servers' |
| Play Online, signed in (`MW2_LIVE=1 MW2_NETWORK=server`, the multiplayer on Windows, `bo3-owner`, 29 November; a developer's switch, the default above is unchanged) | goes further, not to a menu yet. Answered now: the title-storage file (`XStorageEnumerate`, message 0005000A, lists it; an empty one is taken: it holds the compatibility packs' marketplace numbers, `mediainstid` and `ppofferid`); the logon to `ops3-xbox360-auth3` (the reply needs `extended_data` beside `dpi`, 827B4260); `XampXAuthShutdown` and `XampXAuthGetTitleBuffer` (without them the second logon is `Out of memory: filename 'XR', line 512000`, 82A27FB0); the lobby on port 1029; the publisher's and the player's files under tasks 20, 21, 10, 12, 13 of service 10; the fast file of the day (`en_core_mp_ffotd_ptu5_606.ff`) as the disc's empty `en_core_patch.ff`, which the title loads. Then `Connecting to Online Service` ends in "The Call of Duty: Black Ops III service is not available at this time", error code `A.B.C.-.-.F.G.H.-.J.K.-.-.N.-.-.Q.-.S.-.U.V.-.X.` (before the fast file: without J and U). The letters are the bits of 8253EEE8, which wants 0xB123DE. Still missing: **D** the six statistics files and **E** the four loadout files of the player (82565008, tables at 82AF94D8 and 82AF9448; asked for with task 16 of service 10, several files at once, each answered as owner, account type, name, a word and the bytes, 827B9DE8; task 18 uploads them), and **I** the playlists: `playlists_ptu5.gz` is not gzip but a line of base64, an ECDSA signature over the Tiger hash of the text after it, checked against a 192-bit key in the executable (8256B550, keys at 82AF924C), so a stand-in needs that check answered by the runtime (a hook of 8256B550) and the playlists' text format read (8256B6C0 on). The zombies' executable was not run signed in |
| Play Online, signed in, second pass (same switch and build line, 29 November) | one copy reaches a public lobby; no two-copy match yet. Added: the player's statistics and loadouts (service 10 task 16 answers each file by name, error 1000 for one not kept, which the title takes as a new player's and fills from its own `*_reset_*_online.cfg`; task 18 keeps them as the title compressed them, under `saves/online/user/<xuid>`; a Specialist unlocked in one run was unlocked in the next); the playlists (`relay/playlists_bo3.info`, sent as a zlib stream behind a first line, with the signature check sub_8256B550 answered by `runtime/bo3_play_online.cpp` while the stand-in is what is logged on to; a category needs `filter playermatch` and `sessionmode mp` or `zm` to be listed); the event log's category list (a message of the lobby's own, number 45, after task 6: without it the title's library drops every event and the title stops itself on a freed task, `KeBugCheck` from 82A16734, at the first Specialist unlock); matchmaking on service 21 (create 1, update 2 and 12, delete 3, find 5) through the online service's listings. Seen: Multiplayer, Public Match, Find Match, the Core category with five playlists, Team Deathmatch's lobby with the map vote, "Searching for games (0 matches)", then "Waiting for 1 more player", the session listed on the relay. Not seen: a second copy finding it (on the test PC `vkCreateDevice` failed for every further copy while other agents' games ran), so the search results' layout (827A4640 then 823361D8) is written from the request and unproven; the zombies' executable signed in; a phone |
| Play Online, signed in, third pass (`bo3-owner`, 29 November; from here on by default with `MW2_NETWORK=server`, `MW2_LIVE=0` turns it off) | works, the multiplayer and the zombies: two copies on Windows, and a copy on Windows with an AYN Thor (debug app, built on the phone from the disc), through mw3.yassin.app. Seen: Public Match, Find Match, Core, Team Deathmatch: the second copy's search found the first's lobby ("2 Players"), both loaded Combine and played on opposite teams; the zombies' Join Public Game: the second found the first's lobby, both played Shadows of Evil (the Thor and the PC to GAME OVER, one round). What was missing: a search's query leaves out a number it does not ask about (type byte 20 alone, the zombies' party size: the task was refused, "Failed to host lobby"); the title asks every session found for what its host gave `XNetQosListen` (twelve bytes here) and joins none without it (`QoSProbeInitiate`, 825A8560, then nothing): the host's offer and its XUID now travel in the listing, in the room of six words every host sends as zero, and `XNetQosLookup` hands the offer back; the joiner's request names the host's XUID, which is not the service's number for it. Signed in, Play Local in the main menu leads to the old menu with Find LAN Game; the Store says it has no items; with no relay answering the title opens signed out. Not seen: two phones; more than two players; a match in the other playlists |
| Zombies from the multiplayer's main menu | pass: `XamLoaderLaunchTitle: default_zm.xex` is one of the title's executables (it was not: the run ended and nothing started, which closed the app); `bo3zm` started with the launch data that run left (952 bytes) opens at the Zombies menu with no `Press A` |
| The Sun shadows switch | does nothing: `sm_enable 0` and 13 other likely names change no frame; the app hides the row for BO3 |

**Phones** (debug app `com.bo3.recomp.bo3m` built from `android` at
`4c809bd`, Turnip, the default Automatic setting; the game files pushed
into a test folder whose `saves/` and `mp/saves/` were deleted before each
run; frames a second of play from the log's report; 1% low = the mean rate
of the slowest 1% of single world frames from `MW2_FRAME_LOG`, over the
match: from five seconds after its last loading stall to its end screen;
in brackets, over the whole run from five seconds after the first world
frame, menus and loading included, as in the first rows):

| | AYN Thor (120 Hz) | Retroid Pocket Flip 2 (60 Hz) |
|---|---|---|
| Multiplayer, base map | mp_spire TDM: 110.7, 1% low not logged. Combine TDM (standing, the touch run): 112.6, 1% low 27.6 (20.5) | Combine TDM: 56.5, 1% low (13.1); again in the touch run: 56.8, 15.7 (13.3) |
| Multiplayer, Awakening | mp_rise Domination: 110.9, 1% low 25.7 (19.2), the slowest 1% of frames from 27 ms | mp_rise Domination: 57.1 |
| Shadows of Evil | 105.3, 102.4 and 104.8 in three matches; 1% low (16.7 to 17.3) | 56.5, 58.1 and 59.1; 1% low (9.0 to 12.8) |
| The Giant | pass, to Game Over in round 1: 109.1, 1% low 20.9 (17.7) | pass, to Game Over in round 1: 58.1, 1% low 12.7 (12.7) |
| Der Eisendrache | pass, to Game Over in round 1: 102.7, 1% low 20.8 (18.9) | pass, to Game Over in round 1: 57.6, 1% low 18.0 (13.2) |
| Freerun | mp_freerun_01: pass, the course's clock runs: 110.5, 1% low 17.4 (15.7) | all four courses pass: 57.1, 57.3, 56.8, 56.9; 1% low 15.9, 17.3, 16.0, 15.2 |
| Audio | one to three "mixer is finishing its frames late" lines a run, no underrun | the same |
| Looking by touch (`touchControls` on, `MW2_TRACE_LOOK=1`, `adb shell input swipe` on the right half, Combine) | pass: 2 cm turned 26.03 degrees slow (2 s), brisk (0.3 s) and as a flick (0.06 s), either way; 1 cm down and up 12.97; asked 26.04 and 12.98 | pass: 2 cm turned 25.95 of 25.96 at each speed, 1 cm 13.02 of 13.02 |

The Thor's frames waited for the processor 10 to 13% (multiplayer), 25%
(Freerun) and 30 to 79% (zombies) of the time, with the chip at 3.4 to 6.2
ms: that is the 120 work (Bo3Thor120). The Flip holds 60 everywhere, its
chip at 11.4 to 13.7 ms. A `STALL` at a run's end is the After Action
Report, which draws no world. The app's FOV setting now reaches BO3 as
`cg_fov 85` at the start of each run, since the console takes it.

## Toward 120 on the Thor (27 November 2026)

**Where a frame's time went** (The Giant at 120 before, `MW2_REPORT`,
the threads in % of one core, in brackets the share of the time each stood
ready with no core): the ring consumer 75, 3_Server 65 (29), 2_Backend 63
(31), Main 59 (37), the three JQ Workers 46, 45, 30 (43, 43, 58), the
recorder 20 (20); the chip 6.0 to 6.5 ms a frame, at work about 70% of the
time. Every thread the title makes was on the four performance cores
(cpu 3 to 6) with the recorder, and the three efficiency cores were left to
other programs. The title lays its threads out as Advanced Warfare does:
`KeSetAffinityThread` (logged now) puts Main on processor 0, 2_Backend on 3,
3_Server on 5, the JQ Workers on 1, 2 and 4, and Stream, Database, Sound Mix
and Netchan on 4. On Windows (lldb, 50 samples of every thread) Main and
3_Server are 92 to 97% busy at 120 a second: they wait for each other
by polling an event between jobs (sub_826B4448 calling sub_826662B8,
`WaitForSingleObject(h, 0)`), and a quarter of Main's samples stood on the
kernel's dispatcher lock or in the two heap blocks every wait took.

**What changed.**
- `T_FRAME_PROCESSORS` is Advanced Warfare's for Black Ops III: the JQ
  Workers and the streaming threads may run on the efficiency cores
  (`MW2_FRAME_PROCESSORS` measures another layout).
- A poll that finds nothing yields the processor (`T_POLL_YIELD`, on for
  this title; `MW2_POLL_YIELD`), and a wait keeps the objects it names on
  the stack (every title).
- The scene rule (`renderer_scene.cpp`, every title) draws the scene
  smaller only when the chip was at work for 85% of a window's own time or
  more, and measures the room for the step back up against the frames' own
  period where the chip had time to spare. Before, The Giant went down to
  58% while its chip's time a frame went from 6.6 ms at 84% to 6.3 at 58%.
- The `performance:` line gives the slowest hundredth of frames (the
  play's 1% low, `adaptive::Tally`).

**The Thor, The Giant at 120** (one run each, caches warm from the run
before but for the first; mean of the seconds of play after the first ten,
1% low of the play's frames):

| | mean | 1% low | longest | seconds at 115+ | scene, mean (least) |
|---|---|---|---|---|---|
| before (Bo3Fps, first visit) | 107.0 | | 118 ms | 30% | 68% (58) |
| old core layout, new scene rule | 109.7 | 25.8 | 97 ms | 45% | 73% (58) |
| new layout | 112.0 | 34.0 | 81 ms | 66% | 90% (64) |
| new layout and the poll's yield | 114.6 | 59.5 | 56 ms | 80% | 91% (58) |

With both, the threads stood ready with no core 18 to 40% of the time for
20 to 59% before. The scene's step back up against the frames' own period
came after these runs and is not in them. Shadows of Evil with both on its first visit (pipelines
compiled in play): 99.3, 1% low 26.5, the longest 120 ms; its long frames
were the renderer's thread standing up to 32 ms for one pipeline
(`building pipelines (1)`) and the title presenting 30 to 45 ms late.

**The game's timing with the changes** (Windows, the same build, 120
against 60): the server frame 49.99 against 50.02 ms (multiplayer), 50.09
against 50.14 (Shadows of Evil); the KN-44 fires 21 rounds in about two
seconds at both; a reload is back to 30 within one dump (0.26 s) of the
other; a one-second sidestep moves the minimap 11 px at both.

**The Thor with every change, caches warm** (`68f1dbf` and the scene's step
back up; the mean of the seconds of play after the first ten; 1% low of
the play's frames from the `performance:` line, and in brackets as
Bo3Modes counts it from `MW2_FRAME_LOG`, world frames from 5 s after the
first, gaps under a second, loading hitches included; android `4c809bd`
alone, Bo3Modes' runs that day, in the last column):

| | mean | 1% low | longest | seconds at 115+ | scene, mean (least) | android alone |
|---|---|---|---|---|---|---|
| Shadows of Evil, two runs | 104.0, 103.7 | 32.1, 35.9 (22.3, 24.0) | 88, 117 ms | 23%, 12% | 89%, 88% (70) | 102.4 to 105.3, 1% low 16.7 to 17.3 |
| Shadows of Evil, no poll yield | 101.2 | 37.8 (23.4) | 85 ms | 12% | 90% (76) | |
| The Giant | 114.5 | 64.5 (29.4) | 66 ms | 68% | 90% (64) | 109.1, 1% low 20.9 |
| mp_spire TDM, two runs | 117.8, 118.8 | 45.6, 61.0 (34.2, 41.6) | 89, 82 ms | 90%, 96% | 91%, 90% (58) | 110.7 |
| mp_spire, ten minutes | 118.8 over 662 s | 85.1 (69.9) | 65 ms | 99% | 98% (58) | |

In the ten minutes the hottest zone read 93 to 95 C and no clock was held
down (the prime core's limit 3187 MHz, the performance cores' 2803, the
chip's 680). No underrun in any run; 7 "mixer is finishing its frames late"
lines in all. Shadows of Evil is the one still short: 3,840 draws a frame,
the frames waited for the processor 52% of the time and the chip 16%, the
threads at main 66, ring consumer 65, JQ Workers 64, 57, 49, 3_Server 58,
2_Backend 51 (% of a core), with 3.7 MB of constants copied a frame.

The other titles on this build (`tools/visualqa`, the Thor; FinalSuite's
runs of `15a8a62` beside them): `mw3-bots` passed at 117.5 (117.4),
`aw-shadows` 118.5 (117.9 to 118.2), `cod4-campaign` 118.0 (118.0),
`mw2-campaign` 115.6 and 116.4 (117.1), its scene whole in every run, so
the scene rule is not what differs there; the wait list is the one change
it shares, and one run of `15a8a62` does not say whether a frame a second
is that or the run.

**The Retroid Pocket Flip 2 at 60** (the same build, first runs, the
pipelines compiled in play): Shadows of Evil 58.5 (83% of the seconds at
57 or more, 1% low 20.1), The Giant 59.7 (96%, 24.2), mp_spire 60.2 (95%,
28.3); the scene still steps down there (58 to 68% of its width on
average), its chip being what is late. No underrun.

## The spinning job worker (27 November 2026, later)

**Where Shadows of Evil's processor time went** (`simpleperf`, 8 s at
2 kHz in play on the Thor, before): the four performance cores (cpu 3 to
6) 77% busy, the prime core (cpu 7) 42% and all of it the ring consumer's,
the three efficiency cores 23%. JQ Worker 2 took 6,886 samples, 6,436 of
them in the kernel and 366 in `sched_yield`, against 450 in the game's
code: it spins on `SwitchToThread` (`NtYieldExecution`) while jobs are
queued that only other workers may take (sub_82146A48, round sub_82146978:
a nonzero count at 64(r25) sends it back to the queues after a yield, and
only a zero count to its event). The host's `sched_yield` returns at once
where nothing else waits on that core, so the spin held a performance core
where the threads with work stood ready a fifth to a third of the time.
The ring consumer itself is 44% of the prime core: not what holds a frame.

**What changed** (`kernel::Yield`, kernel/objects.cpp): a guest thread that
yields again within 50 us of its last yield sleeps `T_YIELD_SLEEP_US` (100
for this title on Android; `MW2_YIELD_SLEEP_US`) instead, and the title's
polls that find nothing yield the same way (`T_POLL_YIELD` 2). Not on
Windows, where a sleep is a millisecond: the multiplayer came at 92.5
there with it against 101.7 without. JQ Worker 2 is 800 samples now.

| Shadows of Evil, the Thor at 120, warm | mean | 1% low |
|---|---|---|
| plain yields (`MW2_YIELD_SLEEP_US=0`), two runs | 94.7, 92.5 | 39.3, 45.8 |
| the job worker sleeping, two runs | 101.6, 99.2 | 50.8, 49.7 |
| the polls sleeping too, two runs | 103.6, 104.8 | 61.6, 60.5 |
| the same build without them (interleaved), two runs | 103.9, 100.9 | 53.7, 53.1 |

Tried and dropped: the title's threads let onto the prime core beside the
ring consumer (96.4 and 87.7, the ring consumer pushed off it), 3_Server
held to the performance cores (`MW2_FRAME_PROCESSORS=0x2d`, 101.6: no
change). The Thor's zones started each of these runs at 69 to 82 C and the
same build read 87 to 104 over the slot before, so only runs side by side
are compared.

**The Thor with every change** (`MW2_REPORT` per second after the first
ten; 1% low from the `performance:` line; warm: caches from the run before,
first: shader and pipeline caches deleted):

| | mean | 1% low | longest | seconds at 115+ | scene |
|---|---|---|---|---|---|
| Shadows of Evil, warm, two runs | 100.5, 106.0 | 57.4, 59.7 | 70, 63 ms | 16, 30% | 93, 89% |
| Shadows of Evil, first | 105.6 | 51.7 | 62 ms | 26% | 87% |
| The Giant, warm, two runs | 117.4, 113.4 | 64.1, 46.4 | 52, 72 ms | 82, 69% | 77, 91% |
| The Giant, first | 111.2 | 38.4 | 65 ms | 51% | 91% |
| mp_spire TDM, warm / first | 117.5 / 119.0 | 45.4 / 63.0 | 115 / 43 ms | 89 / 96% | 92 / 89% |
| Combine (mp_sector) TDM, warm / first | 118.6 / 119.0 | 53.4 / 63.4 | 59 / 39 ms | 93 / 97% | 93 / 94% |
| Combine, ten minutes | 118.8 over 664 s | 86.1 | 79 ms | 99% | 98% |

In the ten minutes the hottest zone read 93 to 95 C, the chip's limit
stayed at 680 MHz and the prime core's at 3187; no underrun in any run.
The timing at 120 against 60 with the sleeps (Windows, forced on): the
server frame 50.4 against 50.0 ms on average.

**What still holds Shadows of Evil:** the title's own threads. A first
visit's long frames were the renderer standing up to 32 ms for one
pipeline (`MW2_PIPELINE_WAIT_MS`) and the title presenting 40 to 65 ms
late in the first seconds after the spawn; warm, the longest presents are
25 ms late and nothing waits for a pipeline. In play the frames wait for
the processor about 40% of the time; Main is 60% of a performance core,
the JQ Workers 46 to 50%, 3_Server 56% (a third of it on the efficiency
cores), 2_Backend 53%, the performance cores 71% busy and the game's code
flat (its hottest function, sub_82493D58, 3.5% of its samples; its memcpy,
sub_82A08D60, 2%; the outlined atomics `__aarch64_cas*` 3%). The Giant is
held by the chip instead: the scene at 77 to 91% of its width and the
frames waiting for the processor 5 to 24% of the time.

## The cost of the code itself (27 November 2026, evening)

With nothing in the game's logic standing out, these tried to make the same
code cheaper, or to put it where it waits less. Each was Shadows of Evil,
warm, on the Thor at 120, interleaved with the plain build in one slot.
The plain build's seven runs came at 100.4 to 106.7 (103.6 on average) with
a 1% low of 41 to 59 (53), so a change has to beat that spread to count.
None did, and none is in the code:

| Tried | runs: mean (1% low) |
|---|---|
| A recorded profile for the game library (PGO): an instrumented library on the Thor played Shadows of Evil and The Giant (zombies) and Combine and mp_spire (multiplayer), its counts written every 5 s by a thread of its own (the app's `_exit` writes none), merged with the NDK's `llvm-profdata`, every function of a checked file matched | 105.6 (58), 104.3 (61), 104.0 (60), 101.7 (59) |
| LSE atomics compiled in (`-march=armv8-a+lse -mno-outline-atomics`) instead of the outlined `__aarch64_cas*` | 102.2 (56) |
| The title's thread priorities (`KeSetBasePriorityThread`, ignored here) as nice values: -4 - 2 x the increment | 98.7 (54), 103.0 (59) |
| The command recorder allowed onto the fastest core with the ring consumer | 97.7 (58) |

The profile left each thread's share of a core where it was (Main 62 to
63%, the busiest workers 58 to 65%, the ring consumer 63 to 67%), which says
the code was not what limited it: frames still waited on the processor
about as often, and Main stood ready to run with no core for it 20% of the
time. Black Ops III sets increments 16 and 17 (saturated) on its audio and
streaming threads, 0 on the two busiest workers and MAXLONG on its job
threads, so honouring them only lowered the workers below Main. The game
library's calls to each other go through the dynamic linker's table on
purpose (every `sub_X` can be hooked by a newer app, cmake/game_library.cmake);
`@plt` is 4 to 6% of the guest threads' samples, the price of that.

**The Giant's chip time** (`MW2_TIME_PASSES` from 120 s, 4.7 ms a frame by
timestamps, the scene at 70 to 76% of its width): the 880x720 2_10_10_10
scene pass 2.51 ms (53%, 2244 draws a frame), the 1280x720 passes after it
0.74 ms, copies, resolves and clears between passes 0.42 ms, an 800x800
depth pass 0.24 ms; nothing else above 0.12 ms. By vertices
(`MW2_SHADER_STATS`) the heaviest shaders are depth-only (a one-instruction
pixel shader): the first, 125 instructions and 12 registers a vertex with
the binning variant just as long, ran 5.9 of 18.1 billion vertices in the
run (about 350,000 a frame). In this run the frames waited for the chip 10%
of the time and for the processor 20%: The Giant is now held by the
processor twice as often as by the chip, which still makes up its time by
drawing the scene smaller.

**The Flip 2 at 60** with this branch: Shadows of Evil 59.8 (96% of seconds
at 57 or more, 1% low 21.9, longest 134 ms), The Giant 59.8 (97%, 26.0,
86 ms), Combine 60.3 (98%, 29.7, 227 ms), no underrun; its `cpu:` line
`cores 80 the fastest, 70 the title's, 0F the background's (by capacity)`,
one prime, three performance and four efficiency cores.

## Main's core and the generated code (27 November 2026, night)

Shadows of Evil, warm, Thor at 120, one slot, interleaved (the plain
build's spread is 100.4 to 106.7):

| Layout (`MW2_CORES_*`, runtime/platform.cpp) | mean (1% low) |
|---|---|
| as before: ring consumer on the fastest and the performance cores, Main with the title's | 103.9 (24, caches warming), 102.3 (54) |
| Main alone on the fastest core, the ring consumer on the performance cores | 102.3 (36) |
| Main on the fastest core, the ring consumer still allowed there | 86.4 (43) |
| Main on the fastest core and cpu6, the title's other threads on cpu3-5 | 103.1 (52) |
| the host's memcpy for the title's (below) | 101.8 (54) |
| that, and the frame's stack accesses not volatile (below) | 100.1 (50) |

None is past the spread. Main was applied its cores as it entered the
title's code in these runs, and the DPC and audio workers it starts then
took the fastest core with it (`Cpus_allowed_list` 7): Main alone there
stood ready with no core 39% of the time. Main got its cores at the 1200th
frame afterwards (`platform::PlaceMainThread`); measured in the next
section, and not kept.

**What the generated code costs** (simpleperf by symbol, Shadows of Evil
on the Flip 2 at 60, 20 s; counters are not readable): Main's samples were
61% guest code, 22% kernel, 9% `@plt` (each guest call reaches `sub_X`
through the dynamic linker's table, cmake/game_library.cmake), 6% outlined
atomics; its hottest guest function was the CRT's memcpy (14%: byte-swapped
8-byte loads and stores, its condition registers kept in the context),
then the job queue's push and pop (sub_82145D90/82145F00: a 64-bit
`ldarx`/`stdcx.` loop between `lwsync`s, each a `dmb ish`). The workers
and the server are 69 to 78% guest code, a third of it sub_82493D58 and
sub_82493B20 (VMX128 maths through SIMDe). Every guest load and store is
`volatile`, so a value spilled to the guest stack and read back goes
through memory: 22% of the accesses are at r1. Made plain (a
`plain_stack_accesses` recompiler option, tried and not kept) the code
was 12% larger and the frame rate the same. The host's memcpy for the
guest's took 5.4% of Main's samples where the guest's was 14.3%, and
Shadows of Evil played as before; measured on four maps in the next
section, and not kept.

What holds Shadows of Evil under 115: the frames wait for the processor
57 to 62% of the time and for the chip 14 to 30%; the four performance
cores are full (Main 61 to 66% of a core, the two busiest workers 58 to
69%, the server 54 to 61%, the ring consumer 60 to 80% on the fastest),
and the backend, the server's second thread and Main each stand ready
with no core 15 to 34% of the time. Making Main's own code cheaper (the
memcpy) did not move the frame rate, so Main is not the one chain the
frame waits on: it waits on the job workers, which share the same four
cores. Past about 104 needs either less work across all of the game's
threads (a fifth of every guest thread's time is the kernel and the call
table) or a fifth fast core.

## Where BO3 ends up on the Thor at 120 (28 November 2026)

The last round: the three changes still open measured against the plain
build, the final table, and what is left for the owner to decide.
Everything warm (a first run per map and package thrown away), the Thor at
120, `MW2_FPS_LIMIT=120`, each change run between plain runs.

**The three changes** (mean (1% low, the log's slowest hundredth)):

| | Shadows of Evil | The Giant | Combine | mp_spire |
|---|---|---|---|---|
| plain build | 101.6 (48.7), 104.4 (57.1), 103.7 (61.7), 99.3 (58.8), 97.8 (52.5) | 111.9 (62.9), 115.5 (70.3) | 118.9 (61.5), 119.1 (64.9) | 118.9 (62.6) |
| Main alone on the fastest core from the 1200th frame, the ring consumer on cpu3-6 (`MW2_CORES_MAIN=0x80 MW2_CORES_RING=0x78`) | 101.3 (37.2), 104.7 (40.5) | | | |
| the host's memcpy for the title's (`T_Memcpy`) | 98.9 (56.9), 103.4 (59.7) | 114.3 (69.1), 115.2 (66.3) | 119.0 (64.1); one run stalled (below) | 118.9 (60.1), 119.0 (61.9) |
| the game library built `-O3 -fno-plt` | 97.5 (57.7), 108.0 (55.9), 100.5 (60.1) | | | |

None is kept. Main on the fastest core is the same mean with worse lows
(the 99th percentile frame 23.6 ms where the plain build's is 13.7 to
15.9). The host's memcpy is inside the plain build's spread on every map,
and in one of its Combine runs the world stopped after 14 seconds of play
(`STALL: no world frame since 60.671 s`, the main thread in
`NtWaitForSingleObjectEx` from sub_826F0400, every job worker idle in its
wait; the stall report then took a SIGILL in libbo3.so). The next host
memcpy run and four plain ones did not stall, so the cause is not known,
but nothing it gains is worth the doubt: `T_Memcpy` and
runtime/guest_memcpy.cpp are gone. `-fno-plt` still leaves a `.plt` of
187 KB (from 294 KB) and the three runs spread 97.5 to 108.0, the widest
yet, averaging 102.0 against the plain build's 101.4. The `MW2_CORES_*`
masks stay as a measuring switch; unset, threads are placed as before.

**The Flip 2 at 60** with this branch (host memcpy then, which is no
worse): Shadows of Evil, warm, 60.3 frames a second, 94% of the seconds at
57 or more, 1% low 29.6, longest frame 109 ms; with the `-fno-plt` library
60.3, 96%, 29.0, 89 ms. No underruns.

**The Thor at 120, final** (the plain build: bo3-thor120 as committed,
game library `-O3`, no profile; runs from the table above):

| | runs | mean | 1% low | seconds at 115+ | longest frame |
|---|---|---|---|---|---|
| Shadows of Evil | 5 | 101.4 (97.8 to 104.4) | 48.7 to 61.7 | 12 to 27% | 63 to 161 ms |
| The Giant | 2 | 113.7 (111.9, 115.5) | 62.9, 70.3 | 61%, 77% | 57, 52 ms |
| Combine | 2 | 119.0 (118.9, 119.1) | 61.5, 64.9 | 96%, 97% | 69 ms |
| mp_spire | 1 | 118.9 | 62.6 | 96% | 85 ms |
| Combine, 10 minutes | 1 | 119.7 | 89.7 | 99% | 77 ms |

What each map can do: Combine and mp_spire hold 115 nearly every second
and 120 over ten minutes; their lows in a three-minute run are the first
seconds after the spawn. The Giant is at the line, 112 to 116 depending on
the run, drawn at 73 to 80% of full width to keep up (the chip as well as
the processor). Shadows of Evil is 98 to 104 and does not reach 115 with
anything tried.

**What limits Shadows of Evil**, from these runs: the frames wait for the
processor 35 to 74% of the time and for the chip 15 to 32%. In play the
game's threads take 63 to 64% of a core for Main, 61 to 68% for the ring
consumer, 57 to 65% for each of the two busiest job workers, 46 to 49% for
the server, 35 to 41% for another worker, 17 to 19% for the recorder and
about 42% for the rest: some 4.1 cores' worth, on the Thor's four fast
cores (one fastest, three performance). Ready with no core free: two
threads 24 to 27% of the time, Main 19 to 20%, the server 16%. Moving Main
(the last round and this one), making its memcpy cheaper, a profile for
the whole library, LSE atomics and `-fno-plt` all left the mean where it
was, so no one thread is the frame's chain: the work of all of them has to
get smaller, or there has to be a fifth fast core, which the Thor does not
have.

**Capping where 115 does not hold** (Shadows of Evil, same slots):

| | mean | seconds at the cap (95%+ of it) | 1% low | 99th percentile frame | frame-to-frame change | frame time deviation |
|---|---|---|---|---|---|---|
| uncapped | 99.3, 97.8 | (12 to 15% at 115+) | 58.8, 52.5 | 15.0, 15.9 ms | 1.50, 1.57 ms | 4.6, 4.9 ms |
| cap 100 | 100.3, 98.9 | 98%, 86% | 60.0, 62.6 | 13.7, 14.1 ms | 1.80, 1.84 ms | 8.9, 8.9 ms (one 0.7 s hitch each) |
| cap 90 | 90.2, 90.4 | 96%, 100% | 47.6, 59.5 | 15.0, 14.9 ms | 1.74, 1.81 ms | 3.8, 3.5 ms |

(The last three columns from the frame log, `MW2_FRAME_LOG`, world frames
from 5 s in.) Neither cap is steadier. The display stays at 120 Hz: the
surface votes for 100 or 90 and the Thor keeps 120 (`the display runs at
120.0000 Hz`), so a capped frame is shown for one blank or two in turn (at
100: four of 8.3 ms and one of 16.7 ms every 50 ms) and the frame-to-frame
change is larger capped than not. The cap at 100 buys a slightly better 1%
low and 99th percentile; at 90 nothing over uncapped. The one cap that
would be even on this panel is 60, the adaptive governor's next step,
which gives up 40 frames a second.

**What is left, with a rough cost** (estimates, none measured):

- *Less work in the job workers*: a third of their guest time is two
  VMX128 maths functions run through SIMDe, sub_82493D58 and sub_82493B20.
  Hand-written NEON hooks for the two, checked bit for bit against the
  recompiled ones: about two days. If it halves those two, the two busiest
  workers lose about a sixth of their time; the frame rate gain is
  unknown, perhaps a few frames, since every thread shares the same cores.
- *Less kernel time*: a fifth of each guest thread's time is the kernel
  (waits, yields, the sleeps that replace spinning). Fewer syscalls per job
  (a short user-space spin before a futex wait, batched wakes): one to two
  days, uncertain gain, and the spinning is what the sleep was added to
  stop.
- *Merging threads*: the ring consumer (61 to 68%) and the recorder (17 to
  19%) are separate; folding the recorder into the ring consumer saves the
  hand-off but not the work. Several days, a rendering risk on every
  title, and the total load would still be over four cores.
- *A lower target for Shadows of Evil*: free to do. Measured above, 90 or
  100 on the Thor's 120 Hz panel is not steadier; 60 is, at a large cost
  in smoothness. Leaving it uncapped at about 100 is the better of the
  three unless the panel can be put at 90 or 100 Hz, which was not found.
- *Not worth more time*: Main's core, the profile for the library, LSE
  atomics, `-fno-plt`, plain stack accesses, the host memcpy, the title's
  thread priorities: each measured, none past the spread.

Decision for the owner: ship 120 as it is (the campaign's Combine and
multiplayer's mp_spire at 115 to 120, The Giant at about 114, Shadows of Evil at
about 100), or spend about two days on the workers' maths for an unknown
gain in Shadows of Evil.

## Reservations at 64 KB (28 November 2026)

Black Ops III wrote past the end of what it reserved: two bytes, 2 and 3
past the 704 KB reservation the console library's heap is made in
(sub_826DEE20, from 826DF16C in the zombies, 826EC7B4 in the multiplayer;
the writer sub_826DEAB8), into the lowest bytes of whatever lay behind it --
in Shadows of Evil the "Stream" thread's stack block, which that thread
reaches only with its stack full. The heap counts its blocks from 64 KB
boundaries; the console reserves at multiples of 64 KB when a reservation
asks for large pages (0x20000000), as all of this title's do, and the
kernel here reserved at multiples of 4 KB. `NtAllocateVirtualMemory` now
reserves at 64 KB for this title (`runtime/kernel/memory.cpp`;
`kernel_memory_bo3_test` checks it, and `kernel_memory_test` that the other
titles' reservations are still packed at 4 KB).

`MW2_RESERVE_GUARD` on Windows, the game from the disc's files with the
title update and the packs, the same input each pair (`=4096` is the old
4 KB reservation, `=1` the new):

| Run | 4 KB | 64 KB |
|---|---|---|
| Shadows of Evil, 360 s, round 1 to `Game Over` and the report | 2 bytes, 2 to 3 past the 704 KB reservation | nothing past any reservation |
| The Giant, 400 s, its film skipped, round 1 to `Game Over` | the same 2 bytes | nothing |
| Combine, TDM with 3 bots a side, 300 s of the match | the same 2 bytes | nothing |

No commit ran past its reservation in any of the six.

**The Thor at 120** (debug apps `com.bo3.recomp.hg` built from this
checkout with and without the change -- they differ only in `libbo3.so`
and `libbo3zm.so` -- one game package, game library `-O3`, no profile;
Shadows of Evil, 165 s with the 120 runs' input, a warm run thrown away, then
without, with, with, without): without 105.1 (1% low 44.3) and 105.8
(57.5); with 107.5 (60.3) and 103.7 (47.1). The same within the spread
of the plain build's runs; the frame log's averages 104.1 and 104.4
without, 105.4 and 102.5 with.

**Every title?** The kernel's rule is the same for all of them: a
reservation that asks for large pages is placed and sized at 64 KB, one
that does not at 4 KB (so Xenia's `NtAllocateVirtualMemory` models it,
`xboxkrnl_memory.cc`). The guard's logs of Modern Warfare 3 (`london`) and
Advanced Warfare (`seoul`) show that theirs ask for large pages too
(types 60002000 and 20002000; Advanced Warfare's include 4 KB ones, which
the console would make 64 KB), and neither wrote past one at 4 KB in
200 s. So 64 KB for the large-page ones in every title is the accurate
answer, but the other titles show no fault that it fixes, their layouts
would move, and each would want its own guard and phone runs; it is not
changed here.

## The texture reads, and what is left of Shadows of Evil (30 November 2026)

The AYN Thor at 120, a debug app built on the device, warm, runs
interleaved in one slot. The standing player goes down about 45 s after the
spawn in Shadows of Evil (`god` by `MW2_CONSOLE` changes nothing), so its
window is the 37 s from 3 s after the spawn; The Giant's is 70 s.

**The texture reads** (`MW2_TEXTURE_PARTS=0 MW2_TEXTURE_SAME_BYTES=0`
against the build as it is; frames a second, seconds under 108, the
slowest hundredth of the frame log's world frames, the renderer's thread):

| | reads as before | as built |
|---|---|---|
| Shadows of Evil, three runs | 96.8, 95.9, 93.0; 36, 36, 36 of 36; 60.1, 60.5, 56.4; 7.3 to 7.5 ms | 102.3, 102.1, 102.2; 34, 35, 35; 64.8, 65.5, 64.5; 5.1 to 5.2 ms |
| The Giant, two runs | 113.8, 116.2; 11, 9 of 69; 68.1, 71.3; 6.0 to 8.0 ms | 117.2, 117.7; 4, 6; 57.7, 74.0; 4.7 to 5.7 ms |

That is where Shadows of Evil stood on 28 November (98 to 104): the whole
reads were a regression since.

**The chip's time by pass** (`MW2_TIME_PASSES=64 MW2_TIME_PASSES_EACH=1`,
Shadows of Evil, 6.89 ms a frame over 3648 frames, the scene stepping
between 100 and 70% of its width): the 880x720 2_10_10_10 scene's first
pass 3.98 ms (58%, 2791 draws a frame), its second 0.48 ms (264 draws),
copies, resolves, clears and uploads between passes 0.43 ms, the 800x800
shadow pass 0.25 ms (1212 draws), nothing else over 0.20 ms.

**The scene's size against the frame rate** (`MW2_SCENE_SHARE=58` and
`MW2_SCENE_DYNAMIC=0`, one run each): at 58% of its width the chip takes
5.44 ms a frame (the scene's first pass 2.59) and the run comes at 102.9;
at all of it 7.45 ms (4.49) and 102.5. Two milliseconds of the chip buy
under one frame a second: the frames wait for the processor, as on 28
November, and the `performance:` line's "waited for the graphics chip 48%
of the time" counts windows with the chip over 85% of the period, which it
is at 7 to 8 ms without being what holds the frame. The renderer's thread
is 5.1 to 5.5 ms a frame (4,300 to 4,600 draws); a second with 4,600 draws
comes about four frames a second under one with 4,400.

**Tried and not kept:** the scene rule (renderer_scene.cpp) steps down
after one window of ten frames with the chip late, which in Shadows of Evil
drew the scene at 80 to 86% of its width on average for those 102 frames a
second. Asking for three such windows in a row kept it at 100% in three
runs (97.1, 101.5, 97.9 with 4,615, 4,314 and 4,628 draws a frame, the
chip at 7.6 to 8.1 ms) and left The Giant stepping (73 and 85%, 117.2 and
117.7). At equal draw counts that is one to three frames a second under
the rule as it is, in three runs, so it is not shown to be free and the
rule is unchanged; it was not run on another device.

**The Zombies menu at 60** in the owner's video is the Battery saver
preset, taken by a stray step in the app's own Graphics page and put back
27 s later (CHANGELOG, `MenuPush`); the menu itself ran at 119 frames a
second for 90 s.

Open: nothing reasonable was found for Shadows of Evil's processor time;
the two estimates of 28 November (the workers' VMX128 maths, fewer
syscalls a job) stand.

## Open

- The zombies once ended in `Could not load default asset '' for asset type
  'rawfile'` (db_registry.cpp:3171) during play, and two copies loading the
  front end at the same moment once both read rubbish (`MT_GetSize: max
  allocation exceeded`, unusable shaders); a single copy idle at `Press A`
  for two minutes once faulted in sub_8235C440 on a table pointer of -1.
  Not reproduced on demand, and not seen in the forty runs of 26 November;
  all look like the title reading memory another thread has not finished
  with.
- A start that hung in the driver, in a process nothing could end: each of
  the five such processes was started within minutes of an nvlddmkm 153,
  and those followed the target dumps (`MW2_DUMP_TARGETS`), which copied
  16_16_16_16_FLOAT surfaces into a buffer of half their size. The dump is
  sized by the format now. A fault inside a library is also left to the
  library on Windows: the driver handles one of its own when it cannot make
  a device, and the runtime used to end the process there.
- A window covered by others presents four frames a second and the game
  slows with it.
- On Windows The Giant and Shadows of Evil were played to round 1 and
  round 2, Der Eisendrache to round 1; on the phones all three to round 1.
  Zetsubou No Shima, Gorod Krovi and Revelations are not on this PC.
- The thin streak from a zombie's head (above) is still there. It can be
  caught on Windows: one 300 s Shadows of Evil run with `MW2_FLASH_LONE=6
  MW2_FLASH_FRAMES=5 MW2_FLASH_DRAWS=1` kept it in frame 6741, 118 s in, a
  yellow line from the nearer zombie's eyes to the left edge, absent in
  6740 (and, 8 frames later, a black wedge over the sky for one frame).
  `tools/flash_draws.py` could not name the draw: the mark fell on 6740
  (the lone frame is the one before the newest), so 6741 was the last frame
  kept, and the tool needs two on each side. Not fixed.
- Not released publicly yet. Its code is in the four public mirrors, but its
  game data (`bo3/`, `ppc_bo3*`) is not. Its
  own repository, `yassinsolim/bo3-recomp`, is private until the owner
  releases it. Its first public release is v0.1.1 (a v0.1.0 was published
  inside the private repository on 27 November for the owner to review).
  The README (`README-BO3.md`) and the notes (`docs/releases/bo3-v0.1.1.txt`)
  are on the branch `bo3-refresh`.
  Its Thor gate (29 November, on android 98bdd13): the release-signed
  `.b3r` app, freshly installed with the disc and the `4156091D` folder,
  built the game on the phone in 486.9 s and started to the title; the
  debug `.b3r` of the same code (built in 493.5 s) played Shadows of Evil at
  103.5, The Giant at 114.1 and Team Deathmatch on Combine at 118.3 frames a
  second (from 73 °C after the two builds), each in the match at mid-run.
