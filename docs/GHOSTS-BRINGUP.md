# Call of Duty: Ghosts: bring-up

Infinity Ward's game of 2013 on the IW6 engine, its Xbox 360 build (title
`415608FC`). This is the log of what was found, what was done and what has
been seen to work. A statement is **verified** (run, with what was seen),
**derived** (read out of the discs or the executables, not run) or **open**.

Released on 1 December 2026 (v0.1.0): `tools/release/release.py` names it
in `GAMES`, its mirror is `yassinsolim/ghosts-recomp`
([README-GHOSTS.md](../README-GHOSTS.md)), and that mirror is squashed (one
commit for each sync: this game's bring-up history is not public). Nothing from the discs is in the repository: `ghosts/`,
`ppc_ghosts/`, `ppc_ghosts_mp/` and the switch tables are git-ignored and
refused by `tools/check_no_game_files.py`. The evidence named below (pictures
and logs) is kept by the project, outside the repository.

## The two discs

Both images are 8,738,846,720 bytes (XGD3), read with `tools/xdvdfs.py` and
never written to. The XDVDFS partition of each starts at `0x2080000`.
Neither a title update nor downloadable content of this title was at hand.

| | Disc 1, Game Disc | Disc 2, Install Disc |
|---|---|---|
| Files | 649 entries, 8.17 GB: 146 in `$SystemUpdate/`, the rest in the root and `english/` | 237 entries, 2.55 GB |
| Fastfiles (`.ff`) | 374, 2.22 GB: `code_post_gfx`, `common`, `ui` and their `_mp` twins; the campaign's 19 level zones (`prologue`, `deer_hunt`, `nml`, `enemyhq`, `homecoming`, `flood`, `cornered`, `oilrocks`, `jungle_ghosts`, `clockwork`, `black_ice`, `ship_graveyard`, `factory`, `las_vegas`, `carrier`, `satfarm`, `satfarm_b`, `loki`, `skyway`) with their `_tr` transient zones; 14 multiplayer maps (`mp_chasm`, `mp_dart`, `mp_fahrenheit`, `mp_flooded`, `mp_frag`, `mp_hashima`, `mp_lonestar`, `mp_prisonbreak`, `mp_skeleton`, `mp_snow`, `mp_sovereign`, `mp_strikezone`, `mp_warhawk`, `mp_zebra`), each with `_load` and `_path`; Extinction's `mp_alien_town` with `common_alien_mp`; `common_bots_mp`; the character room and some 200 small body and head zones | `code_post_gfx`, `common`, `ui`, `ui_install` and their patches, in English and eight other languages |
| Image and sound packs (`.pak`) | 103, 5.75 GB | `imagefile1.pak`, `soundfile1.pak` and a `soundfile1` for each language |
| Movies | 21 `.bik` (the logos and the 18 mission previews), 35 MB | `startup.bik`, `default.bik`, `black.bik` |
| Executables | `default.xex` (8,540,160 bytes), `default_mp.xex` (9,752,576) | `default.xex`, the same file as the game disc's |
| Content packages | none | `content/0000000000000000/415608FC/00000002/8C7CB7BEC20F69AFB35D9D2461CD7C528BD1714141` (2,099,101,696 bytes) |

The game disc has English only. The install disc has `english`, `french`,
`german`, `italian`, `polish`, `portuguese`, `russian`, `spanish` and
`spanishna`, each with its `code_post_gfx`, `common`, `ui`, `ui_install` and
`soundfile1.pak`: the menus' text and a first sound pack, not the levels'
speech.

The executables (`tools/xexinfo.py`, `tools/xexdump.py`):

| | `default.xex` | `default_mp.xex` |
|---|---|---|
| Original name | `default.pe` | `default_mp.pe` |
| SHA-256 | `3e6f27984e295394abb16d9e24662c73162ccc98c09161e5fcfa39a2c9c363f0` | `342ac383bdcee178666c5f1cab39e32b51744bf2e8d06c5a6741da45164b8c1c` |
| Title id | `415608FC` (AV-2300) | the same |
| Media id | `18c73c857ff5daf9881c78dd3cc5a411` | the same |
| Version, base version | `00000005`, `00000005` | the same |
| Image base, size | `82000000`, `24E0000` (38.7 MB) | `82000000`, `24B0000` (38.5 MB) |
| Entry point | `825B6D48` | `826CF8A8` |
| `.text` | `820E0000`, `58C214` bytes | `820F0000`, `69B26C` bytes |
| Other code sections | `.interpr`, `BINK`, `RADCODE`, `.code` | the same |
| Compression, encryption | raw blocks, retail key | the same |
| Static libraries (XDK 2.0.21250.64) | XGRAPHC, XAPILIB, XBOXKRNL, XAUDIO2, XAPOBA, XNET, XONLINE, XHV2, XPARTY, XMCORE, D3D9LTCG; LIBCMT 2.0.11886.4 | the same |
| Imports | `xam.xex`, `xboxkrnl.exe`: 238 functions | 243 functions |

PowerPC (Xenon), big-endian, as every Xbox 360 executable. They are the
disc's own builds, no title update: version and base version are the same.
`tools/check_ghosts_xex.py` accepts the two by SHA-256 and nothing else.

### What the install disc is

**Verified** on Windows (the run below mounts the package and plays a movie
out of it). As Advanced Warfare's ([AW-BRINGUP.md](AW-BRINGUP.md)): an
installer (the campaign's own executable, started with `ui_install.ff`) and
one content package, which the console copies to
`Content\0000000000000000\415608FC\00000002\`. The package is a read-only
STFS container (`PIRS`, content type `00000002`, "Installed Content";
`tools/stfs.py`): the marker `dlc1.id` (one byte), `imagefile4.pak` (458 MB)
and 63 `.bik`, the campaign's loading movies (`prologue_load.bik` ... one a
level) and its in-level screens. So the install gives the campaign's loading
movies and one pack of streamed images; every level's fastfile is on the
game disc.

The executables know two markers, `%s:\dlc%d.id` and `%s:\key%d.id` (the
strings in the image). The package is found, mounted as `dlc1:` and listed
by the runtime's installed-content device, as Advanced Warfare's two are
(`runtime/kernel/content.cpp`); the one thing of its own is that `dlc<n>.id`
marks the install disc's package here, where Advanced Warfare's is
`dlcinstall<n>.id` and `dlc<n>.id` a map pack (`content_route.h`, under
`GHOSTS_TITLE`). **Open**: what `key<n>.id` and a second `dlc<n>.id` are
(the map packs, by their names); none is at hand.

## Recompiling

XenonRecomp at the pinned commit with `patches/xenonrecomp-mw2.patch`,
`config/GHOSTS.toml` and `config/GHOSTSMP.toml`, `MW2_TITLE=ghosts` /
`ghostsmp` (`tools/title.py`), executables in `ghosts/tu0/`. **Verified** on
this PC:

| | campaign | multiplayer |
|---|---|---|
| Functions the recompiler wrote | 46,688 | 52,032 |
| Source files | 188 | 209 |
| Jump tables | 182 (178 from XenonAnalyse, 4 from `tools/intext_switch_tables.py`, Bink's) | 218 (214 and 4) |
| Switch-case errors, first run | 580 | 652 |
| Leaf-function extents (`tools/fixbounds.py`) | 27 | 33 |
| Extents from `tools/ctr_branch_extents.py` | 3 | 4 |
| Switch-case errors now | 0 | 0 |
| Instructions the recompiler does not know | 412 (stepped over) | 412 |
| Imports the runtime has, of those asked for | 222 of 238 | 224 of 243 |

- The eight register helpers, `setjmp` and `longjmp` by
  `tools/port_hooks.py --version tu0` from MW2's disc executable: each
  matches once with MW2's size.
- The two words in front of a function with an exception handler are data
  (`invalid_instructions`): the handlers are the two addresses that most
  often stand eight bytes before a function `.pdata` describes (265 and 61
  times in the campaign, 290 and 62 in the multiplayer).
- The instructions the pinned recompiler has no case for are nine of
  Advanced Warfare's twelve, at the same counts: `vminsw` (296), `vsubuwm`
  (72), `vminuh`, `vmaxuh` (12 each), `vsububm`, `vcmpgtsb` (6 each),
  `lvehx` (4), `vaddsws`, `bdnzt` (2 each); and one `vupkd3d128` of half
  floats. 413 `[[midasm_hook]]` entries in each configuration, written by
  `tools/extra_instructions.py`, calling
  `runtime/recomp/ppc_extra_instructions.cpp`'s functions, which Advanced
  Warfare's tests cover.
- The stubbed imports (`tools/gen_kernel_stubs.py`): `KeSetCurrentProcessType`,
  `MmMapIoSpace`, `NetDll_accept`, `NetDll_listen`, `NetDll_shutdown`,
  `RtlCaptureContext`, `RtlUnwind`, `__C_specific_handler`,
  `XNetLogonGetMachineID`, the two `XamBackgroundDownloadItemGet*Status`,
  `XamShowKeyboardUI`, `XamShowMarketplaceDownloadItemsUI`, the three
  `XeKeys*`; the multiplayer also `XMsgCompleteIORequest`,
  `XamShowGameVoiceChannelUI`, `XamShowMarketplaceUI`. None was reached in
  the campaign's runs below. So the kernel needed nothing beyond what
  Advanced Warfare's executables had it learn.

## How it is built: as Advanced Warfare

Advanced Warfare's Xbox 360 build is a later build of this code. Laid beside
its campaign executable (for each function, the function here whose
instructions' kinds, in order, are nearest), `Com_Error`, `Cbuf_AddText`,
`luaL_error`, D3D9's present, arena wait and flip packet writer, Bink's four
and the save commit's two are instruction for instruction the same (1.00),
and the device structure has the present interval and the progress block at
the same offsets (14000, 11024). So a Ghosts build defines `AW_TITLE` (and
`AW_TITLE_MP`) and takes everything the runtime does for that title: the
kernel's variables, the installed-content device and its folder listing,
the XAudio2 callback's argument, PM4 opcode `0x56`, the exposure's
write-back, the languages' folders, the frame's processors. `GHOSTS_TITLE`
(and `GHOSTS_TITLE_MP`) beside it says what is its own
(`CMakeLists.txt`: `MW2_TITLE=ghosts` and `ghostsmp`, `MW2_IS_GHOSTS`):

- **`runtime/title.h`**: a block for each executable, before Advanced
  Warfare's; the comments there say how each entry was found. The title id
  and the network tag (`GH1`).
- **The install package's marker** (above).
- **The streamed images' move** (`runtime/image_move.cpp`): this
  executable's function is Modern Warfare 2's by size and bytes
  (`tools/port_hooks.py`), one draw a move, where Advanced Warfare's draws an
  overlapping move in pieces. **Derived**, not told apart by a run.

- **Bots** (`runtime/aw_bots.cpp`, `T_MatchRules_Get`): the lobby's match
  rules hold Game Setup's bots in the same five bytes as Advanced Warfare's,
  but the defaults are written by the function that returns the block, not
  by a leaf of their own; `MW2_BOTS` is put in after a call that wrote them.
- **The installer and the app** (`runtime/install/install.cpp`, the app's
  `Title.isGhosts`): the title id, the package's folder and its one name.

Entered since, each as Advanced Warfare's (`runtime/title.h`, the two
blocks):

- **A first run's profile** (campaign, `T_SAFE_AREA_FRESH_PROFILE`): the
  same three commands; Start then goes to the main menu, past Brightness and
  Margins.
- **The field of view** (`runtime/field_of_view.cpp`, `MW2_FOV`). The
  multiplayer as Advanced Warfare's multiplayer (`T_CG_ViewFov`,
  `T_CG_CullZoom`, `T_CG_SetViewFov`, `T_AimAssist_FovScale`, whose state is
  its first argument here). The campaign as Advanced Warfare's campaign: its
  `CG_SetViewFov` writes the angle back into `cg_fov`, so the two tangents
  are scaled; the cg is behind a pointer here (`T_DATA_CgPtr`). The app
  gives the multiplayer `MW2_FOV` and the campaign `cg_fov`, as it does for
  Advanced Warfare.
- **The view turned by an angle** (`runtime/mouse_look.cpp`: a finger, the
  gyroscope, the mouse): `T_AimAssist_UpdateInput` in both; the campaign's
  aim assist states are behind a pointer (`T_DATA_AimAssistStatePtr`).
  `T_AimAssist_TurnByStick` is not entered (the campaign's candidate,
  `sub_82117E78`, reads the stick at other offsets than Advanced Warfare's;
  not worked out).
- **Unlocks** (`runtime/aw_unlock_all.cpp`, `MW2_UNLOCK_ALL`): the
  multiplayer's check of a row of `mp/unlocktable.csv`,
  `T_Unlock_RowUnlocked` and `T_Unlock_RowUnlockedForController`, which
  answer 1 for an item that can be used (the other way round from Advanced
  Warfare's), and what squad points buy, which the menus read from the
  player's data (the third "Since" below). Ghosts has no supply drops.

Not entered yet: the server's timeouts, the weapon timing's trace.

## What has been seen to work

### Windows (llvm-mingw, RTX 5080, `ghosts.exe game\default.xex game`)

The game disc's files in a folder (7.5 GB), the install disc's package
beside it as it comes off the disc (`MW2_DLC_DIR`).

| | State | Evidence |
|---|---|---|
| The campaign starts on the first build: the logos (Bink), the title screen with "Press START", 60 presents a second, no unimplemented import, no unknown GPU opcode | **verified** | `pc-first-boot-sheet.png`, `pc-first-boot.log` |
| The install package is mounted (`content: ... is the install disc's package 1: given to Ghosts campaign`, `mounted dlc1:`) | **verified** | the same log |
| A first run's two screens, then the main menu (Campaign, Multiplayer, Squads): Start, a direction on Brightness, A, a direction each way on Margins, A, as Advanced Warfare's | **verified** | `pc-menu-sheet.png`, `pc-menu.log` |
| A level: Ghost Stories by `MW2_CONSOLE="50:devmap prologue"`: the loading movie out of the install package (`prologue_load.bik`), then the level's opening scene, drawn right | **verified**, 60 presents a second in the movie | `pc-prologue-sheet.png`, `pc-prologue.log` |
| Ghost Stories played (Start, Campaign, the save notice, then `devmap prologue`; 400 s): "Saving...", the opening scene, the pad walks the hill; a checkpoint is committed and written (`content: a checkpoint was committed; writing it to the save device`); 59 to 60 presents a second in the level; no unimplemented import, no unknown GPU opcode | **verified** | `pc-prologue-played-sheet.png`, `pc-prologue-played.log` |
| `devmap` before Start has been pressed stops at "Unable to Write to Default Save Device" (no device chosen yet) | **verified**; A on it was not tried | an earlier `pc-prologue-played` run, not kept |
| The multiplayer's menu (Xbox LIVE, Local Play, System Link, Options); Xbox LIVE and System Link say "You must have an active network connection" with no network chosen | **verified**, 60 presents a second | `pc-mp-boot-sheet.png`, `pc-mp-boot.log` |
| Multiplayer with bots, no network: Local Play, Join Game, Continue, Start Match with `MW2_BOTS=6`: the lobby shows Friendly Bots 3 and Enemy Bots 3, Regular; Team Deathmatch on Prison Break loads, the player spawns, walks and fires, bots kill and are killed (14 to 5 at 6:49 left, a kill camera, the scoreboard with three bots a side); 56 to 60 presents a second in play | **verified** (260 s) | `pc-mp-local-bots-sheet.png`, `pc-mp-local-bots.log` |
| Two copies' windows open at once: the second showed no frame ("the window took no frame in 250 ms") and did not end by itself | seen once, cause **open**; runs since are one at a time | |
| Sound | the mixer runs (frames submitted, none dropped); this PC had no playback device, by ear **open** | the logs' `audio:` lines |

### Android (`com.ghosts.recomp`, the `ghosts` flavour)

Written as Advanced Warfare's (two discs: `Title.isGhosts` is `isAw` too):
the flavour and the kit's entry (`android/app/build.gradle.kts`), its
resources (`android/app/src/ghosts`, Advanced Warfare's wording with this
game's sizes), the icon (`tools/app_icons.py`), `cmake/android.cmake`,
`android/game`, and `setup\setup.cmd -Game ghosts -Iso <game disc>
-InstallIso <install disc>` (`setup/setup.ps1`: the one package into the
git-ignored `ghosts\install`). `config/abi/ghosts` and `ghostsmp` record the
recompiled trees. The app takes no map packs (`Dlc.offered`).

| | State |
|---|---|
| The game code for arm64 (`libghostsgame.so` 100 MB, `libghostsmpgame.so` 115 MB; NDK 28, `MW2_SPLIT=game`) | **verified**: both build |
| `setup.ps1 -Game ghosts -Iso <game disc> -InstallIso <install disc> -Build android -Dev -Suffix .gh -NoInstall` | **verified** on this PC: both executables checked, recompiled to the counts above with the checked recompiler, the game code built and packaged (`out\ghosts-game.gh.apk`, 66.8 MB) and the app built (`out\ghosts.gh-debug.apk`, 15.3 MB) in 5 minutes 44 seconds; the game code's statement is the one `config/abi` records. Nothing was installed |
| The app on a phone | **verified** on both, below |
| `setup/setup.sh --game ghosts` | **open**: not written (nothing here can run it; the phones and this PC use `setup.ps1`) |

#### On the phones (30 November 2026, `com.ghosts.recomp.gh`, the default preset)

Driven by `adb` touches on the app's own buttons; pictures and logs in
`private-captures\ghosts\` (`flip-*`, `thor-*`).

| | Retroid Pocket Flip 2 (Snapdragon 870, Adreno 650, Turnip 27.0.0-R2, 60 Hz) | AYN Thor (QCS8550, Adreno 740, 120 Hz) |
|---|---|---|
| Setup | The phone had 8.6 GB free and an image is 8.7 GB, so no image went on it. The game disc's files, less the levels and maps not played (5.7 GB), were pushed into the app's `files/game` and the install disc's package into `files/dlc`, where the app's "Copied" way and `setup.ps1` put them; the app then read "Ready". **Not the app's own two-disc setup** | Both images pushed to `Download/gp-ghosts`. The app's first screen found the game disc, one tap on **Use this file** took both (the install disc beside it) and read "Ready to play" in five seconds: played from the images, the package read out of the install disc's image (`thor-setup-*.png`, `thor-campaign.log`) |
| First run, main menu | Brightness, Margins, the main menu: 60 | the same: 119 |
| Ghost Stories from New Game (the loading movie out of the package, the hill walked, a checkpoint written) | 59.7 over 60 s of play, slowest two seconds 50.1; the sun's shadows came on and went off again | 118.6 over 60 s, slowest two seconds 104.6; Resume Game loads the checkpoint |
| Local Play, Team Deathmatch on Prison Break, 3 bots a side (`MW2_BOTS=6` in the debug build's `options.txt`) | 59.9 over 121 s, slowest two seconds 58.0; the bots score | 117.6 over 120 s, slowest two seconds 99.3 (this run with the entries above: `fov: the view is 85 degrees`, `unlock:` and the look's turns in the log) |
| A finger's look through `mouse_look.cpp` | not run with the entries (the stick's fallback turned the view) | **verified** in the match and in Ghost Stories (`MW2_TRACE_LOOK`: `look: yaw ... added ...`) |

Seen on the way:

- **A multiplayer without one of its files starts itself for ever.** With
  `mp_character_room_heads.ff` missing (my trimmed push) the multiplayer
  ends in `Com_Error: MENU_CONTENT_NOT_AVAILABLE`, sets that text as launch
  data and starts `default_mp.xex` again; the app hands over, the error
  comes again: some thirty starts, a black screen at 0 FPS, until the app
  is stopped. With the files there it does not happen. **Open**: the app
  should stop after the second such start and say what is missing.
- The setup's "Ready to play" tells the player to uninstall the build tools,
  which a kit's app never installed (Advanced Warfare's wording).
- Two `adb` swipes at once (the stick held, a look swipe) arrive as one
  pointer that jumps: the log has a turn of some 79 degrees taken back the
  next frame. An artefact of the test, not looked into further.

On Windows, with the same entries: a fresh profile's Start goes to the main
menu (`menus: a first run`), and Ghost Stories with `MW2_FOV=100` is drawn
wider (`pc-campaign-fov100-vs-65-sheet.png`).

## Since (30 November 2026, Windows; evidence `pc3-*`, `wsl-setup-sh.log`)

- **A multiplayer without one of its files no longer starts itself for
  ever.** **Verified** with `mp_character_room_heads.ff` taken out of a copy
  of the game folder: the first start ends on `MENU_CONTENT_NOT_AVAILABLE`
  and asks for `default_mp.xex` again; started with that launch data, the
  second ends with `the title reported a dirty disc: started after the error
  ..., it ended on the same error 1 s later; the last fastfile it asked for
  that is not among the game's files: mp_character_room_heads.ff` and is not
  started again (`pc3-trim-run1.log`, `pc3-trim-run2.log`;
  `kernel/dirty_disc.cpp`, `OnSameErrorAgain`). The app's dirty-disc dialog
  reads that line as any other (`DirtyDiscTest`); **open**: seen on a phone,
  and the Windows player's start (`mw2-mp.exe` without arguments), which
  stops at the shader notice here.
- **Two windows.** The cause is not this title's and not found to be this
  code's. A run that showed no frame was inside NVIDIA's driver (`nvoglv64`,
  Vulkan 1.4.325; stacks taken with lldb): spinning in
  `vkCreateSwapchainKHR` (the first one, or the one made when the window is
  shown) or waiting for a lock of the driver's in a present. It comes and
  goes while other agents' game windows start and end on the same desktop:
  one run alone hung with the unchanged build, and at other minutes two
  copies of the unchanged build ran side by side at 60 presents a second
  (`pc3-two-old-*`). Not the cause: OBS's
  capture layer (turned off, the same), a suspended copy beside it (ran),
  the window's place, making the swapchain only once the window is shown
  (hung in the present instead). What is this code's: such a run did not end
  at its deadline. It now ends 15 s after the shutdown began (**verified**:
  `exiting: the shutdown did not finish in 15 s`, exit code 3); a hang in the
  first swapchain comes before the deadline's clock starts, and stays.
  `MW2_WINDOW_AT=<x>,<y>` places a window, and the stall report names the
  swapchain's step.
- **Xbox LIVE through the relay** (`MW2_NETWORK=server`,
  `mw3.yassin.app:3074`). The title's lobby is the older one's, as Modern
  Warfare 3's and not as Advanced Warfare's: no logon over HTTPS, one stream
  to port 1023 of the title server (`online/demonware.h`), then
  `playlists.aggr`, `social.cfg`, the time, `mpdata` (none yet) and its party
  sessions by XSession. **Verified**, one copy: Xbox LIVE opens (Find Match,
  Create a Soldier, Barracks, Private Match), a first run chooses a squad
  member and a loadout (the confirmation's answer is No until Up is
  pressed), Find Match lists Standard, then Team Deathmatch and Free-for-all
  (`relay/playlists_ghosts.info`; a playlist straight under TOP opened an
  empty list), and Team Deathmatch opens the public lobby: "Waiting for 1
  more player", "No games found", the map vote, 1/12 players
  (`pc3-net-findmatch-lobby-sheet.png`, `pc3-net-fm1.log`). The second copy,
  the match and the private match are below.
- **`setup/setup.sh --game ghosts`**: **verified** under WSL (Ubuntu 24.04, a
  fresh clone, both images, `--dev --suffix .gh --sdk /opt/android-sdk
  --no-install --yes --jobs 8`): 7 min 4 s, 188 and 209 files, 182 and 218
  jump tables, 412 errors each, the ABI records `setup.ps1`'s build has
  (ghosts `36942b8cbf30`, ghostsmp `7f095a7bf0c4`), both APKs. Its APKs were
  not put on a phone.

## Since, second (30 November 2026; evidence `pc4-*`, `flip4-*`)

- **The phone, this build** (Retroid Pocket Flip 2, the trimmed push as
  before, `com.ghosts.recomp.gh`, default preset): a first run's Start goes
  to the main menu at 60 (`flip4-menu.png`); Ghost Stories from New Game,
  the loading movie, the hill walked: 59.8 over 121 s, slowest two seconds
  50.1 (`flip4-ghost-stories-played.png`, `flip4-campaign.log`); Local Play,
  Team Deathmatch on Prison Break with 3 bots a side: 59.9 over 302 s,
  slowest two seconds 56.1 (`flip4-mp-local-bots.png`,
  `flip4-mp-local-bots.log`). The app's multiplayer is networked as it
  comes: Xbox LIVE opened on the phone through the relay too.
- **The missing file on a phone.** With `mp_character_room_heads.ff` left
  out of the push the multiplayer still started itself for ever
  (`flip4-mp-missing-loop.log`, 36 starts): the launch data the app was
  handed had no error in it. The title's other threads run on after
  `XamLoaderLaunchTitle`, and one of them leaves the launch data again
  before the process ends; on Windows the process ended first. What is left
  after the title has gone is no longer kept (`kernel/misc.cpp`; the log has
  `XamLoaderSetLaunchData: 1000 bytes after the title left, not kept`).
  **Verified** on the Flip 2: the second start ends with `the title
  reported a dirty disc: started after the error ..., it ended on the same
  error 2 s later; the last fastfile ... mp_character_room_heads.ff`, the
  app is back on its first screen with "The game could not read your disc
  image" (`flip4-mp-missing-file-dialog.png`, `flip4-mp-missing-file.log`),
  and with the file pushed the multiplayer starts.
- **Find Match, two copies.** The title finds public matches with the
  lobby's older matchmaking service (21), not by `XSessionSearch`: a host
  lists its session (task 1), updates it (2), unlists it (3), and a player
  asks for sessions (16). They were answered with nothing, so each copy sat
  alone in a lobby of its own ("No games found"). The session is Advanced
  Warfare's with no context before a task's arguments, the title's part not
  a blob of its own and two unsigned words at its end
  (`online/demonware.cpp`). And a host is silent while its level's shaders
  compile: the copy that joined left with "Lost connection to Host/Server.
  Connection timed out." (`EXE_ERR_SERVER_TIMEOUT`) while the host's loading
  screen stood; `cl_timeout` is 10 s and `cl_connectTimeout` 40, as the
  server's two, and both sides are now as patient in a match as while
  connecting (`aw_server.cpp`, `title.h`). **Verified**, two copies on this
  PC through `mw3.yassin.app`: the second finds the first's lobby (`dw: the
  search found 1 sessions`), Team Deathmatch on Stonehaven loads on both,
  both spawn, walk and fire and the scoreboard of each names both, one a
  team (`pc4-net-findmatch-scoreboard.png`,
  `pc4-net-findmatch-scoreboard-large.png`, `pc4-net-findmatch-a.log`, `-b`);
  59 frames a second on each by the dumped frames' times. A lobby of two
  starts its match at once. `mpdata` is kept between runs (`dw: kept
  mpdata`): the squad is chosen once.
- **A private match.** **Verified**: the host opens Private Match and the
  friends screen (`xshowfriendslist`), chooses the other copy
  (`MW2_LAN_ACCEPT=1`) and invites it; that copy joins the lobby (2/12
  players, "Waiting for host", `pc4-net-private-lobby.png`), the host
  starts, Team Deathmatch on Prison Break, both on each scoreboard
  (`pc4-net-private-match-scoreboard.png`); 59 frames a second on the host,
  43 on the other in its first seconds. `xpartyjoin` with what the host's
  log names did nothing.
- **Unlocks under Xbox LIVE: open.** A private match, as Local Play, lists
  every weapon without a lock by itself. In the public menu's Create a
  Soldier a new profile's weapons carry a price in squad points (FAD 5,
  AK-12 6, ...) with 0 points to spend, and that is the same with
  `MW2_UNLOCK_ALL=1` as with `0`
  (`pc4-net-live-unlock0-above-unlock1-below.png`): the row check that is
  hooked answers ranks, and what a squad member has bought is in the
  player's data, which nothing here answers yet.
- **Extinction and Squads are the multiplayer started with a byte of the
  launch data.** The campaign's main menu leaves version 10 in the first
  word, the controller with bit 4 in byte 905 and a 1 in byte 981 for
  Extinction or in byte 982 for Squads (its sub_8221E280 and the three
  beside it; none for Multiplayer). **Verified** on Windows with
  `MW2_LAUNCH_DATA` so made, no network: byte 981 opens the Extinction menu
  (Xbox LIVE, Local Play, System Link, Options), byte 982 Squads' Local Play
  sign-in (`pc4-mode-menus-extinction-above-squads-below.png`).
  **Extinction, played**: Local Play, the lobby names Point of Contact,
  Start Match loads `mp_alien_town`; the player walks, searches a box and
  fires for some two minutes at 58 frames a second, no unimplemented import,
  no error (`pc4-extinction-played.png`, `pc4-extinction.log`). Walked
  blind: no hive was drilled and no alien met. **Squads: open** beyond its
  sign-in screen (`pc4-squads-signin.png`); no round was played. On the
  phones the app's Multiplayer entry gives no such byte, so the two are
  reached through the campaign's menu only (Extinction is not listed there
  on a new profile).
- A run that hung in the graphics driver (15:12) had stayed as a process
  without a window for more than an hour; it was from before the 15 s
  watchdog.

## Since, third (30 November 2026, Windows; evidence `pc5-*`)

- **Unlocks: what squad points buy.** A purchase is a challenge of the
  squad member's, `ch_<item>_purchase`, whose state the menus read from the
  player's data with the Lua `GetPlayerDataEx` (`squadMembers`, the member,
  `challengeState`, the challenge): 0 not bought, 2 bought (the starting
  loadout's rifle reads 2). With `MW2_UNLOCK_ALL` on, a state under 2 is
  answered 2 after the title's own answer (`T_Squad_Lua_GetPlayerData`,
  `T_Squad_Lua_GetPlayerDataEx`; the rule is `awunlock::SquadPurchase`,
  checked by `tests/aw_unlock_items_test.cpp`). In memory, nothing written;
  the rank locks were already answered by the unlock table's row check.
  **Verified** through `mw3.yassin.app`, one copy, new profiles at rank 1
  with 0 squad points:
  - `0`: the assault rifles cost 5 to 9 points
    (`pc5-net-unlock0-fresh-prices.png`) and the perks have their rank
    padlocks.
  - on: no price on any rifle, submachine gun, shotgun or attachment
    (`pc5-net-unlock1-fresh-no-prices.png`), no padlock on a perk
    (`pc5-net-perks-unlock0-above-unlock1-below.png`); the ARX-160 (9
    points) and a Red Dot Sight chosen for Loadout 1 with 0 points
    (`pc5-net-unlock1-arx160-chosen-0-points.png`).
  - `0` again, the same profile: the loadout still holds the ARX-160
    (`pc5-net-unlock0-after-on-loadout-kept.png`), the other rifles have
    their prices again (`pc5-net-unlock0-after-on-prices-back.png`), the
    stats say `ch_arx160_purchase` 0 (the trace), and `mpdata` is the same
    byte for byte after that run.
  - Without a network Local Play lists everything by itself: the ARX-160
    chosen and spawned with on Prison Break
    (`pc5-offline-arx160-list-and-chosen.png`,
    `pc5-offline-arx160-spawned.png`), 59 frames a second.

  **Not unlocked** then (done in the fourth "Since"): the other nine squad
  members (3 points each, the member's `inUse`;
  `pc5-net-unlock1-squad-member-still-costs.png`).
  **Not seen**: a public match with such a loadout (it wants a second
  copy), a profile with purchases of its own, the phones.
- **Squads, local.** Its Local Play is Safeguard on Prison Break. Three
  matches started (one from the lobby, two more after their Match Summary):
  the enemies come, a shot scores (+10), the player is downed each time and
  the match ends in its Match Summary with no kill; 58 to 59 frames a
  second, no unimplemented import, no error
  (`pc5-squads-safeguard-round2.png`,
  `pc5-squads-safeguard-hit-and-downed.png`,
  `pc5-squads-safeguard-match-summary.png`, `pc5-squads.log`). Played by a
  script that sees a frame every two seconds: **no round was survived**.
  The sign-in screen wants A (join) and A again (continue).
- **Extinction, a hive.** Point of Contact, Local Play, alone: the drill
  picked up (hold X), carried to the first hive and planted at its marker
  (the right trigger: "Press RT to plant the drill here"), Drill Progress
  with the challenge shown, aliens attack and are shot, the hive is
  destroyed: the Round Score panel (Drill Protection 450, Score Earned 750,
  Bonus Money 800), "Challenge Complete! 1 Skill Point awarded", $500
  become $950 and the drill can be picked up again
  (`pc5-extinction-drill-picked-up.png`,
  `pc5-extinction-drill-planted-drilling.png`,
  `pc5-extinction-fight-and-round-score.png`,
  `pc5-extinction-hive-destroyed-drill-free.png`, `pc5-extinction.log`).
  56.6 frames a second over the fight's 63 s by the dumped frames' times,
  the slowest second 32; no unimplemented import, no error.
- The driver's hang at the first swapchain (above) came in five starts of
  six at one time of this session and in none later. Two copies ended from
  outside while in it stayed as processes that cannot be ended.

## Since, fourth (30 November 2026; evidence `pc6-*`, `flip6-*`)

- **Unlocks: the other nine squad members.** The menus read whether a
  member is the player's from his data (`squadMembers`, the member,
  `inUse`). With `MW2_UNLOCK_ALL` on, a member who is not reads as his once
  the title says he has one at all: the question is asked again of each of
  the ten, so a new profile's first run (Welcome, the first member, the
  starting loadout) is left as it is (`awunlock::SquadMemberInUse`,
  `aw_unlock_all.cpp`'s `SquadHasMember`). In memory, nothing written.
  **Verified** through `mw3.yassin.app`, one copy, a new profile at rank 1
  with 0 squad points:
  - on: the first run as the title has it; then the list has all ten lit
    and no price (`pc6-net-unlock1-fresh-members-no-price-0-points.png`);
    the second member chosen, his starting loadout picked (the title's own
    screen for a member without one), his six loadouts open
    (`pc6-net-unlock1-second-member-usable-0-points.png`).
  - `0`, the same profile: the nine are grey again, the second costs 3
    Squad Points and A on him says "Insufficient Squad Points"
    (`pc6-net-unlock0-after-on-member-costs-3-again.png`,
    `pc6-net-unlock0-after-on-insufficient-points.png`); the title says
    `inUse` false for him (the trace), and `mpdata` is the same byte for
    byte after that run. The loadout he was given stays in the data, as a
    weapon chosen with the switch on does.

  **Not seen**: a match played as such a member.
- **Squads, local: what a round is.** Safeguard's round 1 is its "Loot
  Round": twenty seconds with crates marked and no enemy. **Verified**: the
  timer runs out, the crates go, the counter turns to ROUND 2 with the
  player unharmed (`pc6-squads-safeguard-round1-ends-round2.png`), in each
  of three matches; 56.8 frames a second over 105 s by the dumped frames'
  times. Round 2 is the first with enemies (they shoot and rush): one or
  two kills a match with the starting pistol, then downed
  (`pc6-squads-safeguard-round2-downed.png`), played by a script that sees
  two frames a second. The lobby's Friendly Bots (set to 3) put nobody
  beside the player, and after a match the lobby has no bot rows.
  **Open**: round 2 survived.
- **The phone** (Retroid Pocket Flip 2, this build, the trimmed push with
  Extinction's and Prison Break's zones, `com.ghosts.recomp.gh`, default
  preset, 60 Hz). The debug build's `options.txt` takes `MW2_LAUNCH_DATA`
  (the mode's byte) and `MW2_INPUT_LIVE`, so the pad was a script and the
  app's Multiplayer entry opened the mode.
  - **Extinction**: Solo Match (the phone is signed in through the relay),
    Point of Contact; the drill picked up, planted at the first hive, the
    aliens fought, the hive destroyed with the Round Score panel (Drill
    Protection 450, Score Earned 794, Bonus Money 800) and the drill free
    again; killed by the aliens some seconds later ("You made it to Hive
    1"). A first try was killed before the hive went. 59.8 frames a second
    over 302 s of play, the slowest two seconds 54.0; no unimplemented
    import (`flip6-extinction-drill-picked-up.png`,
    `flip6-extinction-drill-planted.png`,
    `flip6-extinction-hive-destroyed-round-score.png`,
    `flip6-extinction-fight-sheet.png`, `flip6-extinction.log`).
  - **Squads**: Local Play, Safeguard on Prison Break: the loot round,
    round 2's enemies, one kill, downed, "You survived to round 2!" and the
    Match Summary; 60.0 frames a second over 60 s, the slowest two seconds
    59.0 (`flip6-squads-menu.png`, `flip6-squads-safeguard-enemies.png`,
    `flip6-squads-safeguard-survived-to-round-2.png`, `flip6-squads.log`).

## Since, fifth (1 December 2026: merged into `android`; evidence `m7-*`)

The branch is merged into `android`, and the game has a mirror of its own
to be (`yassinsolim/ghosts-recomp`, private; [README-GHOSTS.md](../README-GHOSTS.md),
`docs/releases/ghosts-v0.1.0.txt`, `android-release-ghosts.yml`). The game
code is what `config/abi` records (ghosts `36942b8cbf30`, ghostsmp
`7f095a7bf0c4`), built by `setup.ps1` from the two images in 14 min 27 s
from nothing.

- **The app's EXTINCTION, SQUADS entry** (`MainActivity.kt`, `pickMode`):
  the two modes are offered under Play options and start the multiplayer
  with the launch data the campaign's menu leaves (above), so neither is
  reached through the campaign's menu, where Extinction is not listed on a
  new profile. **Verified** on the Flip 2: the entry, the choice, the
  Extinction menu (`m7-flip-launcher-extinction-squads-entry.png`,
  `m7-flip-mode-picker.png`, `m7-flip-extinction-menu.png`).
- **Extinction with bots asked for stayed black.** With `MW2_BOTS=6` (the
  app's BOTS entry on) the multiplayer started for Extinction drew nothing:
  60 presents a second of black, no fastfile asked for after the server's
  thread, and its Quit did nothing (`m7-flip-extinction-black.log`). Without
  the bots it starts. The bots' five bytes are no longer written into the
  match rules of a run started for Extinction or Squads (`aw_bots.cpp`,
  `OtherMode`). **Verified** on the Thor: `MW2_BOTS=6` and Extinction's
  launch data, the Extinction menu at 119 and a match played
  (`m7-thor-extinction-menu-with-bots-option.png`). Squads with bots asked
  for was not tried before or after.
- **The campaign without one of its files still started itself for ever**
  (84 starts on the Thor, after a push that left `english\` empty;
  `m7-thor-loop.log`). The title puts a letter before the error's text only
  every other time: started after `eMENU_CONTENT_NOT_AVAILABLE` it leaves
  the text behind a zero, and the run after that the letter again, so the
  two were never the same. They are compared with or without the letter now
  (`kernel/dirty_disc.cpp`, `kernel_files_test`). **Verified** on the Thor
  with `english\` moved away: the second start says `the title reported a
  dirty disc: started after the error "MENU_CONTENT_NOT_AVAILABLE", it ended
  on the same error 1 s later; the last fastfile ...
  english\eng_code_post_gfx_mp.ff` and the app is back on its first screen
  (`m7-thor-missing-file.log`).
- **The two phones, the merged build** (`com.ghosts.recomp.gh`, the default
  preset, the game's files and the install disc's package pushed into the
  app's folders; a scripted pad). The Thor's Extinction run is of the build
  with the two fixes above, the rest of the build before them.

  | | Retroid Pocket Flip 2 (60 Hz) | AYN Thor (120 Hz) |
  |---|---|---|
  | Main menu | 60 | 119 |
  | Ghost Stories from New Game (the loading movie, the hill walked, a checkpoint written) | 59.9 over 121 s, slowest two seconds 53.0 | 118.4 over 60 s, 106.6 |
  | Local Play, Team Deathmatch on Prison Break, 3 bots a side | 59.9 over 181 s, 55.7 | 118.0 over 181 s, 96.5 |
  | Extinction, Local Play, Point of Contact: the drill planted, the hive drilled, killed by the aliens ("You made it to Hive 1"), the Match Summary | 60.0 over 121 s, 57.3 | 117.7 over 120 s, 77.3 |

  No unimplemented import in any run; Turnip 27.0.0-R2 on both. On the
  Flip 2 `imagefile4.pak` was left out of the game folder for room (the
  phone had 8.5 GB free; the install disc's package has a file of that
  name and size): the log has it asked for and not found on the disc, and
  nothing was seen missing in the three modes.
- **Not run**: the app's own build of the game code on a phone (the game
  package was built on this PC each time), Squads on the Thor.

## Since, sixth (1 December 2026: the release-signed app on the AYN Thor; screenshots and recordings kept off the repository)

- **The app's own setup and build, as a player.** `com.ghosts.recomp.gl`,
  the release variant signed with the release key (certificate
  `3aad5c3b…`), both images in Download: Choose the .iso file, the Files
  app's Downloads, the game disc; the app found the install disc beside it
  ("Use this file"); Build the game; notifications allowed. **Ready to
  play** 7 minutes after the first tap: the build 366 s
  (`game-build-report.txt`: recompile 20.8 s + 24.4 s, compile 145.5 s +
  174.5 s, 395 files, 8 compilers, 10 GB free at least, battery 31 °C, no
  thermal status). The toolchain package already on the phone (version 3)
  was used, so its download was not exercised.
- **Played on what was built**, by touch: the title screen, the main menu,
  Campaign, New Game, Regular: Ghost Stories' movie and the hill walked at
  119; the launcher's Bots set to 6, Multiplayer, Local Play, Start Match:
  Team Deathmatch on Prison Break with 3 bots a side scoring, at 119.
- **The visual suite's scenarios** (`tools/visualqa/scenarios.py`:
  `ghosts-campaign`, `ghosts-bots`, `ghosts-extinction`), on the Thor:
  all three PASS; 118.6, 117.6 and 117.3 frames a second over 159, 178 and
  178 s of play. The Flip 2 is not run (no room for the images).
- **The mirror** is one commit for each sync (`"squashed"` in
  `tools/release/unreleased.json`): its first history named this PC's
  folders and the owner's discs.

## Open, in order

1. The phones: done (above). Left there: the Flip 2 with the app's own
   two-disc setup (it needs 18 GB free, or a memory card), a finger's look
   on the Flip 2, sound by ear, a long session's heat.
2. Two recompilers. The trees were first made with the recompiler built in
   the main checkout's `XenonRecomp\`, which is not this checkout's
   (`setup.ps1` refuses it); the pinned, patched one writes other code for
   the same counts (the tree's SHA-256 differs). `config/abi` records the
   second, which setup uses. The Windows runs in the table are of the first
   tree; the level and the bot match were run again on the second
   (`pc2-prologue-played-*`, `pc2-mp-local-bots-*`).
3. Unlocks: done but for a public match with a bought-free weapon or squad
   member and a profile with purchases of its own. The server's patience, a
   network (System Link). Squads: Safeguard's first round with enemies
   (round 2) survived; a hive destroyed on a phone without going down after
   it.
4. A level from its menu entry to its end, Resume Game, a second level.
5. The other languages (the install disc's folders), sound by ear.
6. The first release's gates (docs/android-releases.md): the release-signed
   app and the visual suite on the Thor are done (above); the Flip 2's.
