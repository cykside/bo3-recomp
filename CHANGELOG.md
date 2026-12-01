# Changelog

All notable changes to the Modern Warfare 2 Android native recompilation project will be documented in this file.

## [Unreleased]

- **A game left in the background stops, unless other players are in it.**
  Every title went on rendering frames nobody saw behind another app:
  Modern Warfare 3's multiplayer at 240% of an AYN Thor's processor, more
  than in play. The app's pause is now a gate the title's threads are held
  at until it comes back (`runtime/pause_gate.h`, `pause_gate_test`): its
  frame loop at `VdSwap`, the mixer, the ring consumer, the blank timer and
  every wait of the title's that runs out of time (1.2%); the sound stream
  is paused, not closed ([docs/android.md](docs/android.md#staying-alive-in-the-background-gameservicekt)).
  A game that has taken a packet from another copy in the last five
  seconds (`kernel::OthersHeard`) is not held, so the others keep their
  match: it goes on at ten frames a second, unheard
  ([docs/multiplayer.md](docs/multiplayer.md#a-phone-that-goes-to-the-background)).
  The `MW2_STUTTERS` stall watchdog leaves that time out, so a game left in
  the background no longer logs a `STALL` and dumps every thread's stack;
  its timing starts again when the app comes back
  (`runtime/stall_watch.h`, `stall_watch_test`).
- **Visual QA: a level's fade-in and the zombies' Game Over are notes.**
  Black that lies between 2 s before and 15 s after a level came into play
  (each `in play at` of the log) is the level's opening fade, said and not
  failed (Shadows of Evil opens on 5.4 s of it); black later in play, or
  still there after those 15 s, fails as before. In Black Ops III's zombies
  the first `dw: kept stats_zm` line in play marks the game's end (the idle
  scripted player went down); a frozen picture or a stall after it is the
  Game Over screen, the After Action Report and the lobby, and a note
  (`tools/visualqa`, `tests/visualqa_test.py`, docs/visualqa.md).
- **The relay's live counts and Discord messages.** `--stats-port` answers
  `GET /stats` with, for each released game, the players connected, the
  sessions listed and the most at once today and yesterday, sampled every
  30 s and nothing else: no id, address or name (`relay/src/stats.rs`; the
  per-address limit the reports used is shared, `limits.rs`). For
  yassin.app/ports' Live players. `relay/notify/relay_notify.py` posts the
  daily peaks and first-time milestones to a Discord webhook
  ([docs/relay.md](docs/relay.md)).
- **Call of Duty: Ghosts** (Xbox 360, its two discs): the campaign, the
  multiplayer with bots, Extinction and Squads, built as Advanced Warfare is
  ([docs/GHOSTS-BRINGUP.md](docs/GHOSTS-BRINGUP.md)). The app's **EXTINCTION,
  SQUADS** entry starts the multiplayer in either mode with the launch data
  the campaign's menu leaves for it, so neither has to be unlocked first.
  For a first release: README-GHOSTS.md, the v0.1.0 notes, the release
  workflow, the issue forms' option, updates from `yassinsolim/ghosts-recomp`.
- **The online code says less that was read out of the games.** Nothing a
  player sees changes; the lobby stand-in answers the same bytes
  (`tests/demonware_test.cpp`, and a replay of every request the titles were
  seen to send). Its comments no longer name the publisher's classes or the
  executables' addresses, and its trace prints a service's number, not a
  name. The Live service id, Black Ops' archive name and the logon's host
  are what the title itself asks for, not written in the source.
  `tools/xexdump.py` takes the console's key from `XEX_RETAIL_KEY`,
  `XEX_RETAIL_KEY_FILE` or the recompiler's source that the build clones,
  and no longer carries it.
- **A game without one of its files no longer starts itself for ever.** A
  title that ends on an error, is started again and ends on the same error
  within three minutes is said to have a dirty disc, with the last fastfile
  it asked for and did not find, and is not started a third time
  (`kernel/dirty_disc.cpp`, `OnSameErrorAgain`; `kernel_files_test`,
  `DirtyDiscTest`). What a title's other threads leave as launch data after
  it has started its other executable is not kept (`kernel/misc.cpp`).
- **Windows: a run whose window thread does not come back from the graphics
  driver still ends**, 15 seconds after the shutdown began (`main.cpp`);
  `MW2_WINDOW_AT=<x>,<y>` places the window, and the stall report names the
  swapchain's step.
- **Black Ops' app finds its updates**: the update check looked for an asset
  named after Modern Warfare 2 and never offered one (`MainActivity.kt`).
- **MediaTek Mali phones no longer crash once the picture reaches the
  screen (SIGBUS on "vulkan present wait").** Advanced Warfare multiplayer
  on a Mali-G615 r44p1 (C0099/C0102), Modern Warfare 3 on a Mali-G52 with
  PanVK (C0093) and Call of Duty 4 on the same (C0084) all died with SIGBUS
  BUS_ADRALN, pc 0xffffffffffffffff, the frame below being the present wait
  thread's `blr` into `vkWaitForPresentKHR` (libawmp17.so+0x1b7e4c,
  libmw3.so+0x31a7c8 in the released builds). Android's Vulkan loader makes
  every swapchain itself and does not know VK_KHR_present_wait, so it passes
  a driver's present wait through and the driver is handed a swapchain that
  is not its own. On Android the presenter now never enables present wait
  and follows VK_GOOGLE_display_timing, which the loader keeps
  (`runtime/gpu/vulkan/present_clock.h`, `tests/present_clock_test.cpp`);
  the log says when a driver listed it. Not run on a MediaTek phone: the
  K56's driver (Mali-G57 r41p0) does not list present wait, and there AW
  ran on with display timing as before.
- **Advanced Warfare's log says what exposure the title is given.** Every
  3,600th luminance write-back logs its mean, range and NaN count
  (`renderer: the scene's luminance as written back`), for the dark and
  grey late-campaign pictures on MediaTek Mali (aw-recomp #9, #19, C0081),
  where a wrong luminance would make a wrong exposure. On the K56, Throttle
  in three runs: 0.06 or 44,659 at the first write (the level still
  loading), then means 20.7 and 25.8 (0 to 212) in the canyon, its picture
  right; Terminus 216 at its first; no NaN.
- **Advanced Warfare's luminance read-back has its barrier to the host.**
  The copy of the scene's 16x16 luminance that the title's exposure reads
  is followed by a transfer-to-host barrier, as the Vulkan specification
  asks of a buffer the processor reads after the fence
  (`runtime/gpu/vulkan/host_read.h`, `tests/host_read_test.cpp`; the frame
  read-back of the diagnostics takes the same). On a Mali with a command
  stream frontend (the MediaTek phones' G615, G720, G925) the GPU's caches
  are cleaned by commands the Vulkan driver puts where it is asked, and
  without the barrier the title may be given a stale or zero luminance: an
  exposure opened all the way, like the grey wash of Throttle's canyon on a
  Mali-G720 (C0081), or one kept from a bright scene in a dark one. A
  candidate for aw-recomp #9/#19 and C0081/C0108, not seen fixed: the K56
  (Mali-G57, a job manager Mali) draws Throttle's canyon and city and
  Captured's mech section right with or without it, and gives the title
  the luminance the Thor does (canyon means 11-30 against 3-27, the
  cutscene before it 94-144 against 141-147, the mech 0.9-2.3 against
  0.7-3.5); the Thor's canyon is the same picture with it.
- **The performance readout shows no stray quotation marks.** In German,
  Spanish, Indonesian, Italian, Japanese, Korean, Polish, Portuguese
  (Brazil), Russian, Turkish and Chinese (simplified) the battery's charging
  text and the "held to" line's "(auto)" showed a quotation mark on each side
  (`" (charging, 80%)"` read `"(charging, 80%)"`), because the translations
  escaped the quotes inside text Android already takes literally. English,
  French and Arabic were right and are unchanged. `LocaleResourcesTest` now
  fails a translation with a `\"` just inside the `"..."` wrapping.
- **"CoD recompilation build tools" keeps its quotation marks in English.**
  The setup's last screen and the build screen's done text named the tools
  without them: Android drops a string's unescaped `"`, which the thirteen
  translations escape and English did not.
- **A small graphics chip: Advanced Warfare's smaller frame and the scene's
  own rows (measured on a Skyth K56: Unisoc T620, Mali-G57 with one shader
  core, driver r41p0; one run each way of the same build unless said).**
  Two changes, a small chip's or a Mali's alone, and one switch:
  - *Advanced Warfare draws the small chip's 960x540 frame and 768x432 scene*
    (`MW2_SMALL_GPU`, `MW2_RENDER`): the frame is put into the sizes the
    title hands `R_SetVidConfig`, as the scene already was
    (`T_R_SetVidConfigOfSizes`), and its menus and HUD lay out in it. The
    title's two full-screen passes after the scene were 23.5 ms of the
    chip's 52 a frame at 1280x720. Seoul's drop pod: 17.9 frames a second
    and 57.3 ms at the console's frame, 21.5 and 46.7 at 960x540.
    `MW2_RENDER=1280x720` keeps the console's.
  - *A frame held for two blanks can be presented once* (`MW2_HOLD_COPIES=0`,
    off by default): at a limit of 30 on a 60 Hz screen every frame is
    copied into the window and presented twice. Presented once, with the
    next frame waiting for the blanks the system's Choreographer announces,
    the K56 ran more frames but showed each later, the renderer a frame
    further ahead of the screen (three runs each, with the second copy and
    without): Call of Duty 4's The Bog 28.4 and 30.6 frames a second, 63
    and 64 ms from the renderer's finish to the screen; Modern Warfare 3's
    Black Tuesday 24.3 and 28.1, 76 and 92 ms; Modern Warfare 2's S.S.D.D.
    20.9 and 23.6, 90 and 106 ms; Advanced Warfare's Seoul 21.3 and 22.4,
    87 and 109 ms. Holding the renderer back as the full queue had (the
    frame taken only once its blanks and its copy were done) gave the
    frames back too, so the second copy stays.
  - *The scene's passes cover the scene's rows in Modern Warfare 2 and 3*
    (tight passes, a Mali's): both set the scene's stencil once a frame with
    a rectangle over all 1,728 rows of the surface, which counted as a draw
    and made every pass over the scene's surfaces load and store 1,448 rows
    for the 432 the scene has. It is now drawn over the rows anything else
    reaches, as a clearing rectangle is. Presented once: Modern Warfare 3
    26.9 to 27.5 frames a second, 38.2 to 37.2 ms; Modern Warfare 2 23.3 to
    24.4, 44.0 to 41.7. With the second copy, the default (three runs each
    against the release before): Modern Warfare 3 23.8 to 24.3, Modern
    Warfare 2 20.8 to 20.9, within the runs' spread.

  Measured and left out: textures sampled three levels coarser
  (`MW2_MIP_BIAS`, a measurement switch) took 0.3 ms off Call of Duty 4's
  33.8 and 0.8 off Modern Warfare 3's 41.9, so a smaller texture format
  (ETC2, ASTC, 16-bit) would give nothing back; `MW2_RELAXED_PIXELS` made
  no difference in Advanced Warfare either (46.1 against 46.7 ms); a depth
  attachment neither loaded nor stored in the passes that do not use it was
  0.4 ms in Call of Duty 4 and is not kept; the sun's shadows are already
  off on this chip (`MW2_ADAPTIVE`). Advanced Warfare without its depth of
  field (`MW2_DOF=0`) is 6 ms a frame less at the console's frame and
  `r_postfx_enable 0` 9 more, both another picture and neither a default.
  Every shader of seven titles (7,760, each in 1,024 forms) translates to
  the same bytes as before.
- **Everything unlocked, in every game** (`MW2_UNLOCK_ALL`, now on unless it
  is `0`; [docs/unlocks.md](docs/unlocks.md)). The app's Settings has one
  "Unlock everything" switch for every game, on by default, on its last tab
  (MULTIPLAYER, or UNLOCKS in a game without bots), and writes `1` or `0` for
  every title's run; the Windows setup writes `MW2_UNLOCK_ALL=1` into `.env`
  and Modern Warfare 2's launcher has EVERYTHING UNLOCKED on PROFILES. New
  here: Modern Warfare 2's campaign and Special Ops (every mission, the
  Museum, every Special Ops group) and Modern Warfare 3's campaign and Special
  Ops (every mission and every Survival map) open through the title's own
  level unlock cheat and a raised read of the rank, with nothing written to
  the profile; a Survival match's script reads the raised rank as well, and
  what it writes back as experience has the raise taken off. Modern Warfare
  2's multiplayer has the unlock table's check answered (Create a Class, a
  rank 70 weapon and the last camouflage at rank 1, carried in a match and in
  a two-copy match through the relay). Modern Warfare 3's multiplayer no longer tells the title's own
  bookkeeping "unlocked", so a title or emblem earned with the switch on is
  still recorded and nothing is marked as new or unlocked in the stats.
- **Setup carries on after "Allow from this source".** A player who turned the
  switch on in Settings, when Android asked about the build tools, came back
  to "The build tools were not installed" (Android had ended the question and
  reported the session as aborted, "User rejected permissions") or to
  "Waiting for your answer" with no question on the screen, and had to tap
  Retry or Show Android's question again (seen in two of the games on the
  Retroid Pocket Flip 2, Android 13). The app now asks Android's
  question again by itself, once, when it finds the permission given that was
  not when it asked (`ToolchainInstall.kt`, `ToolchainInstallTest`).
- **Advanced Warfare has a Depth of field switch** (Settings → Graphics →
  Advanced, and the game's Menu → Graphics; on by default, the console's
  picture). Aiming down a sight blurs what is near the player (the title's
  own depth of field), and players asked for a way to turn it off. Off is
  `MW2_DOF=0`, the title's `r_dof_enable 0`, said at its first present and
  again live whenever the switch is changed (`live::SetDepthOfField`, the
  switch the runtime already had); it is part of Custom and the presets
  put it back on. Seen on Windows in a bots match (Retreat, the Balanced
  class's Bal-27 with its hybrid sight): with the switch on, the rock
  beside the sight is soft when aiming and sharp from the hip; with
  `MW2_DOF=0` the aimed picture is sharp and the hip picture is the same
  as before ([docs/AW-BRINGUP.md](docs/AW-BRINGUP.md#depth-of-field-switch)).
  Modern Warfare 2, Modern Warfare 3 and Call of Duty 4 have the dvar in
  their executables as well; the switch was checked in Advanced Warfare
  only, so it is offered there only.

### Changed
- **A small graphics chip is offered frame-rate limits of 20 and 25.**
  Where the game is drawn for a small chip (Small graphics chip mode, Auto:
  a Mali of one or two shader cores), Settings and the game's menu offer 20
  and 25 beside 30, 60 and faster; Auto stays the default and still stops
  at 30. Measured on the K56 (60 Hz), one run each, frames a second and
  frames late in about 95 s: The Bog 28.0 and 165 under 30, 25.6 and 34
  under 25, 20.2 and 19 under 20 (D3D's interval of three); Black Tuesday
  23.6 under 30, 25.1 under 25, 15.9 under 20; S.S.D.D. 20.3, 22.1, 14.1.
  Under 20 a frame that misses its third blank waits for a fourth, so 20
  suits only Call of Duty 4 there; an Auto that could go down to 20 held
  all three titles at 14 to 20 and is not taken. The other chips are
  offered what they were (`FrameRates.kt`, `FrameRatesTest`).
- **A small Mali draws Call of Duty 4's models coarser sooner, a Mali's
  depth pass and lit pass agree, and 20 frames a second is a pacing of the
  console's (measured on the K56).** Call of Duty 4 has the PC game's
  `r_lodScaleRigid` and `r_lodScaleSkinned`; the runtime finds the two and
  writes `MW2_LOD_BIAS` into them, and a small graphics chip is given 3
  where nothing asks for more (`runtime/model_detail.cpp`): The Bog's
  opening view went from 4,600 draws and 37.3 ms of the chip a frame to
  34.1 ms, 25.8 to 29.4 frames a second (one run each; 28.2 at 2). The
  vertex modules' position was decorated with number 0, which is
  RelaxedPrecision, where Invariant (18) was meant: a Mali's module now says
  Invariant, and the black holes in the fronds of The Bog's palms at their
  middle meshes are gone; the other forms keep the word they had, byte for
  byte. `MW2_FPS_LIMIT=20` is paced as 30 is,
  by D3D's present interval (three) and the window holding each frame for
  three blanks, for a device that does not reach 30
  (`tests/frame_rate_test.cpp`). Not
  taken: limits on samplers' anisotropy and mip filtering and a mip bias
  (no change on the K56: 35.1 ms either way), leaving out the two dozen
  points a frame that write nothing (33.8 ms against 34.1), and
  `MW2_UNTESTED_PROGRAMS=1` again (34.7 ms against 35.3, and the black
  behind the grass). None of the three titles draws a shadow map on the
  K56 with the sun's shadows off ([switches.md](docs/switches.md)).
- **A Mali is drawn for as a tile-based chip (measured on a Skyth K56:
  Unisoc T620, Mali-G57 with one shader core, driver r41p0).** A rendering
  instance covers the part of its surfaces the draws reach, not all 2,048
  rows of them, and a resolve's clear is of those rows (`MW2_TIGHT_PASSES`);
  a draw that writes no colour stays in the instance open over its depth
  surface (`MW2_DEPTH_ONLY_STAYS`: Modern Warfare 3 went from 27 instances a
  frame over the scene's surfaces to 4); and the scene may step down to 42%
  of its width while the chip is half a frame and more behind at 58%
  (`MW2_SCENE_FLOOR`). The three are a Mali's defaults and off elsewhere,
  where the commands are what they were. A pixel program built without the
  alpha test for draws with the test off (`MW2_UNTESTED_PROGRAMS=1`) is
  there to be asked for and off everywhere: on the K56 it drew Call of Duty
  4's The Bog black behind the grass along the horizon. Measured on the K56
  at the level's opening view against the code before (three runs of the old
  code each, two or three of this): Modern Warfare 3's Black Tuesday from 7.8
  to 13.7 frames a second, Call of Duty 4's The Bog from 14.1 to 17.5
  ([switches.md](docs/switches.md)).
- **A small Mali is given a smaller frame, and every Mali a shorter way to
  the screen (measured on the K56).** The frame went to the window by a
  copy, a compute pass over the copy for the display's colour table, and a
  stretched copy into the swapchain: 6.4 to 7.9 ms and 3 ms of every frame
  on the K56's one shader core, the time `MW2_TIME_PASSES` could not name.
  On a Mali the frame is now drawn through the table into the window's
  image in one rendering instance (`MW2_FRAME_DRAWN`, 1.9 ms), the swapchain
  is the frame's size and the compositor scales it (`MW2_WINDOW_FRAME`), and
  the barriers around what shaders sample name the fragment stage alone
  until a vertex program samples a texture (`MW2_FRAGMENT_READS`). A Mali of
  one or two shader cores, by the kernel's count, is drawn for as a small
  chip (`MW2_SMALL_GPU`, and Small graphics chip mode in Settings: auto, on,
  off, in 14 languages): Call of Duty 4, Modern Warfare 3 and Modern Warfare
  2 draw a 960x540 frame, menus and HUD in it, and a 768x432 scene, so each
  of the title's own full-screen passes is 56% of the pixels (Call of Duty
  4's, three draws, went from 12.4 to 7.1 ms). `MW2_RENDER` takes a frame of
  the console's shape in Call of Duty 4 and Modern Warfare 3 for it.
  A Mali's pixel shaders read their draw's record as texels, as an Adreno's
  under Turnip do (`MW2_PIXEL_TEXELS`: 5 ms of a 43 ms frame there).
  `MW2_RELAXED_PIXELS=1` marks pixel programs' colour arithmetic
  `RelaxedPrecision` and is off everywhere: it changed nothing the K56's
  chip took. Elsewhere than on a Mali the commands, the shaders and the
  swapchain are what they were ([switches.md](docs/switches.md)).
- **On a chip with two big cores the title's threads may use every core.**
  They were held to the two with the renderer's, which were both full while
  six little cores idled: the renderer's thread took 57 ms a frame in Call of
  Duty 4 on the K56 and takes 24 (`runtime/platform.cpp`). A chip with more
  than two performance cores is laid out as before.
- **`MW2_TIME_PASSES` says what ended each rendering instance** and counts
  the draws by alpha test, and names the marks at a resolve's start and a
  submission's end apart.
- **Each game's app has an icon and a name of its own on the home screen.**
  The icons were one emblem in a different accent, hard to tell apart in a
  row. Now each is that emblem made the game's own (`tools/app_icons.py`; no
  game art, logo or font): its colour on the ring and the gunmetal, its old
  mark small above, and its short name on a plate across the ring in
  Oxanium ExtraBold (SIL OFL 1.1), with a monochrome layer for Android 13's
  themed icons. The name under it is the
  short one (`MW3 Port`, `MW2 Port`, `CoD4 Port`, `AW Port`, `BO3 Port`; a
  build under another package `MW3 (.vq)`), and the app itself still shows
  the full title (`game_title`: the notification, the update's download,
  the reports) ([android.md](docs/android.md#the-guided-setup-setupkt-setupactivitykt)).

### Fixed
- **Call of Duty 4's first visit to The Bog no longer stands still on a
  small Mali** (`runtime/gpu/vulkan/shader_translator.cpp`). The water's
  pixel program has three of the sequencer's own loops, which went through
  the dispatcher; a K56's Mali-G57 took 87 to 114 s over that pipeline, and
  with one creation at a time every pipeline after it waited, so the frame's
  surfaces were skipped and the picture stood still, grey or dark red with
  smeared HUD text, from about 70 s of a run with no pipeline cache (every
  such K56 run since MaliPerf2, 0 of the cached ones). Such loops are now
  structured loops: 250 ms. The log names any pipeline draws still wait for
  at exit, and once per pipeline (`runtime/said_once.h`) one a draw asked
  for whose shaders were not loaded, not once per frame.
- **The renderer's thread reads far less texture memory again**
  (`runtime/gpu/vulkan/texture_cache.cpp`). Two things. Since every
  rewritten texture is read where a frame first binds it, the read of only
  the pages written was never taken: the 2 MB model lighting volume was
  read, swapped and staged whole every frame in every title (no run of the
  release suite logged a part read). The bind's read now takes the written
  pages' boxes, as a segment's end did (`MW2_TEXTURE_PARTS=0` reads whole).
  And a fetch constant whose bytes an image is already held of, at another
  address, takes that image instead of a second read, decode and upload: a
  compacting image pool gives a texture a new address at every move
  (`MW2_TEXTURE_SAME_BYTES=0` uploads as before). On the AYN Thor
  (`visualqa.py suite <scenario> --frame-log`, the same `.vq` app with
  `--switch MW2_TEXTURE_PARTS=0` and without, order alternated; frames a
  second of play, seconds under 108 of the seconds played, the slowest
  hundredth of the frame log's world frames, the renderer's thread; every
  run PASS with the same notes both ways):

  | | whole reads | part reads |
  |---|---|---|
  | Modern Warfare 2, S.S.D.D. | 114.2, 17 of 85, 40.3, 4.96 ms | 117.8, 1, 41.1, 4.09 ms |
  | Modern Warfare 3, Black Tuesday | 114.1, 15 of 76, 31.3, 6.02 ms | 116.8, 2, 34.9, 4.59 ms |
  | Call of Duty 4, The Bog | 118.0, 0 of 85, 38.6, 4.79 ms | 118.6, 0, 38.7, 3.44 ms |
  | Advanced Warfare, Induction | 117.7, 1 of 140, 27.9, 4.36 ms | 117.8, 2, 28.8, 3.78 ms |

  (3,700 to 14,000 part reads a run; the same-bytes rule was on in both
  columns, 216 fetch constants in The Bog.)
- **A thumb rolling off "down" onto "right" in the in-game menu changes no
  setting** (`GameMenu.kt`, `MenuPush`). The Graphics page's rows wrap from
  the last to Preset, where one step right of Automatic is Battery saver: 30
  frames a second with the display in its 60 Hz mode. The Thor's owner's
  video shows that in the Zombies menu: the focus runs down the page, lands
  on Preset, which reads Battery saver, and goes back up; the game's counter
  is at 30 and the Thor's own at 60 for 27 s until Preset is put back (his
  log has the same `MW2_FPS_LIMIT=30`). That is what looked like a menu held
  at 60: the same menu ran at 119 for 90 s here. That the step right was a
  rolling thumb is read from the video, not known. A push across now counts
  only while the pad points neither up nor down, hat, stick or keys
  (`MenuPushTest`).
- **A game played from its .iso file no longer loses the file and restarts
  itself without end.** On the owner's AYN Thor, World at War 0.1.1-test kept
  opening and closing. Its runs had no `MW2_DISC_IMAGE` and no `disc image:`
  line, so D:\ was the game folder of two executables. Each run ended
  "Could not find zone 'D:\code_post_gfx.ff'", started itself again to show
  that, and failed at once ("Could not load default asset '$white'"). The
  game folder, the disc images and the chosen image were keys of the shared
  preferences, which the launcher's process and the game's both write whole
  (`MODE_MULTI_PROCESS`), so one process's copy could put back an older file.
  They now live in `files/install-place.properties` (`InstallPlace.kt`):
  every change is read, made and renamed into place under a lock that every
  process takes. They move there once, out of the preferences. The image
  last played from is kept when the setting is emptied. A game folder of
  executables alone with no image set takes the image again
  (`DiscRecovery.kt`): first the image it was played from or chosen, then
  one in that image's folder or in a Download folder, and from the launcher
  any image of this game down the storage that is the whole supported disc.
  When none is found, the run is not started and the player gets "Choose
  the .iso file". Unit tests cover writes from another process and the game
  folder check (`InstallPlaceTest`, `DiscRecoveryTest`).
- **Building the game code on the phone works when the phone's language is
  Arabic (C0069).** A Galaxy S25 Ultra (SM-S938B,
  Android 17) in Arabic failed every build of Advanced Warfare 0.1.11 in
  XenonRecomp with `toml::v3::ex::parse_error: could not determine value
  type`. The jump tables the app adds to the switch-tables file
  (`InTextTables.kt`, Advanced Warfare and Call of Duty 4 among the titles)
  wrote the register with `%d` in the phone's
  language, so the file said `r = ٣`; Persian and Hindi with Devanagari
  digits do the same. They are written in ASCII digits now, as are the build
  report's times (`٢٦٫٠ s`) and the other text the app writes for programs
  (SHA-256 names, console folder names, the default player name's tag). The
  native side calls no `setlocale`. `MachineTextLocaleTest` writes each under
  Arabic, Persian, Hindi (Devanagari) and German. On the Retroid Pocket
  Flip 2 with the system language set to Arabic, an app built from this
  change built both of Advanced Warfare's libraries from nothing in 711 s
  (the four added tables say `r = 8`, `19`, `20`, `10`).
- **A thread's stack that the unwinder cannot finish no longer ends the run
  (C0062), untested on the phone.** A motorola XT2611-1 (Snapdragon SM8845,
  Android 17) died twice of SIGILL (si_code 2, ILL_ILLOPN) in MW3 0.1.16 at
  `libmw3.so+0x55604c`, the `autia1716` with which the NDK's libunwind checks
  a frame's signed return address. It happened as level sp_intro loaded,
  while the stall watch wrote every thread's stack from SIGUSR1. A processor
  with FEAT_FPAC traps a check that fails; without it the walk goes on with
  a bad address. The fault handler's own walk then took the same SIGILL with
  SIGILL blocked, which killed the process before its report. A walk now runs
  under `runtime/unwind_guard.h`: a SIGILL, SIGSEGV or SIGBUS inside it ends
  the walk (the frames so far are printed, with a line saying it ended), and
  the run goes on. Every title's runtime has it. Checked with
  `unwind-guard-test` on the PC, and in qemu-aarch64 `-cpu max`, where the NDK
  r28 libunwind re-checking an already-checked return address takes this
  SIGILL at its `autia1716`.
- **The driver self-test waits for its frame before reading it back, so a
  Mali's own driver passes it.** The test's render pass had no dependency
  from its colour writes to the copy after it, and the copy then read the
  image before a tiler had stored its tiles: every pixel came back black
  (#000000 or #020000), the clear colour too, on every Mali in the players'
  logs (G57, G77, G715, G925), while the game drew on the K56's driver and a
  G715 player played at 60 FPS on his, and the app told them that no driver
  had passed. Seen on a Skyth
  K56 (Mali-G57 MC1, r41p0): 9135b0d2 fails the test with six black pixels,
  this change passes it with all six right
  (`runtime/gpu/vulkan/selftest.cpp`: a subpass dependency to the transfer
  and a barrier from the copy to the host).
- **exit() from a driver or the title ends the run with a report instead of
  a crash in Android's audio library (C0057), untested on the phone.** A
  Retroid Pocket 4 Pro (Mali-G77, Android 13) on its own Vulkan driver died
  of SIGSEGV on a binder thread in `libaudioclient_aidl_conversion.so`,
  reading the audio-format table at address 0x1c8: bucket 57 of 97 in a
  table whose buckets were gone, which is what C++ leaves after the table's
  destructor. Only exit() runs those destructors, and it runs them while
  every other thread carries on; the runtime never calls it (it ends with
  `_exit`, the app kills its process), and the same log has the Mali
  compiler's instruction-selection dump ending `In function:
  __start__position_shader` (LLVM's `Cannot select` error), which LLVM up
  to release 10 follows with exit(1) (abort() from 11 on; which one this
  driver has is not known). Now every audio
  stream that opens, and a second later, registers a handler that runs
  before those destructors: exit() from anywhere logs "exit() was called"
  with the caller's backtrace and the end-of-run reports, and the process
  ends with exit code 6 without destructors (`exit_guard.h`,
  `android/audio.cpp`; the guest's KeBugCheck and HalReturnToFirmware end
  with 6 too, not 4 and 0). The run still ends; what changes is that it no
  longer crashes in the audio library, and the log names who ended it. An
  error the audio stream reports after it was closed no longer reopens it.
  Checked with `exit-guard-test` on the PC, not on a phone.
- **A game with no network chosen listens on the loopback only, and Windows
  no longer asks about it.** With `MW2_NETWORK` unset or `none`, every
  title's sockets were bound to the address it asked for, 0.0.0.0 (Call of
  Duty 4's multiplayer: UDP 31000, 31001 and 31013), so Windows Firewall
  asked about each new build that started, and the network could reach the
  packet parsers of a game that had chosen none. Only Modern Warfare 3's and
  Advanced Warfare's multiplayer kept them on 127.0.0.1; now every title
  does, and drops what it sends anywhere else, as they did: system link
  with `none` stays on the machine, as documented. lan, server and steam
  are unchanged (`NetDll_bind`, `NetDll_sendto`,
  [multiplayer.md](docs/multiplayer.md)). Call of Duty 4's multiplayer on the
  PC, from a new path with no firewall rule: 127.0.0.1 only, no prompt, a
  System Link game created and Backlot loaded; through the relay, a second
  copy listed the first's System Link game, joined, and both spawned in one
  Team Deathmatch.
- **A fix for the Mali-G610 black screen, untested on a Mali phone
  (aw-recomp #2).** A Mali-G610 at driver r32p1 (Dimensity 8100) aborted the
  whole process, "LLVM ERROR: Cannot select ... In function
  __start__position_shader", building the vertex program 798D0AC0CE591FE9
  that Advanced Warfare, Modern Warfare 2 and Modern Warfare 3 share; the
  black screen and "not responding" the player described fit that abort.
  The program sets r0.x to the largest float and exports the square root of
  its negative to the position: a NaN the game makes on purpose to throw the
  vertex away, which Mesa's dump of the module shows folded to a constant
  `(nan, nan, nan, nan)`. On a Mali (vendor 0x13B5) the vertex shaders now
  turn a position with a NaN in any component into one far outside the clip
  volume before the window transform, tested on the bits so that no
  fast-math rule can drop the test (`shader::Translate`'s `finitePosition`,
  `vk::pipeline::FinitePosition`; `MW2_FINITE_POSITION=0|1` says otherwise,
  either way; `translate-shader --finite-position`, and the `vertex` variant of
  `tools/malioc_shaders.py`, give a Mali's module). Every other GPU gets the
  modules it had, word for word: every captured vertex shader of Modern
  Warfare 2, Call of Duty 4, Advanced Warfare, Black Ops III and World at War
  translates to the same SPIR-V as before with the option off
  (`vertex-position` test for the option itself). Nobody here has a
  Mali-G610: what was checked is the module and PC runs with the option forced
  on, not a phone.
- **A failed driver self-test names every pixel that was wrong**, not the
  first (`selftest.cpp`). A Galaxy A35's own Mali-G68 driver (r38p1) failed
  "white blended over red came out #000000" and the log could not say whether
  the other five checks passed.
- **Call of Duty 4: no white bushes, rocks and water at the start of
  Blackout (cod4-recomp #2).** The console does not run an instruction whose
  predicate fails, and the shader translator, which runs every instruction
  and suppresses its writes, still let a predicated scalar `setp` write the
  predicate. The title's sun shadow has one in the half that reads the far
  cascade, so the near cascade's pixels went on into the blend between the
  two and some came out several times too bright. The predicate is now
  stored under the instruction's condition like any other write
  (`StorePredicate`, `predicated-setp-test`). Seen on the PC (RTX 5080) at
  Blackout's start before and after; F.N.G.'s first room is unchanged. Of the
  captured programs only Call of Duty 4's pixel shaders with such a `setp`
  translate to another module
  ([shaders.md](docs/shaders.md#predication)).
- **Advanced Warfare: the rail guns at the end of Armada turn under a finger
  (C0020).** Looking by touch turns the view by an angle, and the level's
  script turns those guns by the rate the right stick is turning the view at
  (the title keeps it beside its aim assist, `sub_82106260`), not by the
  view: the view's angles counted the swipes and the guns stood still, so the
  mission could not be finished without a stick. In the campaign a finger's
  (and the gyroscope's) turn is now on the right stick as well; the function
  that works that rate out runs with it (`T_AimAssist_TurnByStick`,
  `runtime/mouse_look.cpp`), the angles it turned are put back, and the rest
  of the aim assist has a stick at rest, so the view turns by the finger's
  angle alone as before. A stick the player is holding over (a controller's,
  the on-screen one) is left as it is. That stick is scaled for the guns
  (full at 20 degrees a second of swipe): by the view's 260 a whole screen's
  swipe moved them a degree or two. Played to the section's end by touch
  turns alone, both cargo ships, on Windows (`MW2_TOUCH_LOOK=1`, from the
  `rail_gun` start point) and on the Flip 2 by fingers on the glass
  (`adb shell input`); on foot the same swipes turn the view by the same
  angle as the published build on the Flip (25.957 degrees for 2 cm, 2.739
  down the sights), and `MW2_TRACE_LOOK` says what the stick would have
  added and had put back. Every other executable compiles the touched files
  to the objects it had (compared with the commit before, Windows and
  Android, as the two multiplayer executables and Modern Warfare 3).
- **A movie's sound under a busy processor on Android (aw-recomp#6).** Bink's
  sound thread (the title names it "Bink Snd") feeds a movie's sound to
  XAudio2, which plays silence where it is late, and it ran as an ordinary
  game thread beside the frame threads on the performance cores. A player's
  Snapdragon 730G (two fast cores) heard the mission movies break up while
  the level loaded behind them, and normal sound in play. The thread
  now gets Android's audio priority, as XAudio2's own do
  (`kernel::NameThread`, `android::perf::RaiseAudioPriority`). Measured on
  the AYN Thor with the title held to two cores (`MW2_CORES_*=0x18`),
  Seoul's loading movie: the thread at -16, no gap in the movie's sound
  before or after, 112.2 and 110.1 frames a second; the Thor did not
  reproduce the break-up itself, so the 730G is not yet confirmed.
- **A disc read error ("dirty disc") is said instead of closing the app
  without a word (C0033, C0035, C0050).** A title that cannot read part of
  its disc reports a dirty disc and quits; the app closed about two seconds
  later with nothing on screen, and players blamed the graphics driver. Now
  the launcher reads the last run's log when it comes back and, for a run
  that logged `the title reported a dirty disc`, says once that the game
  could not read part of the .iso file, that the image is damaged,
  incomplete or not a copy of the supported disc, that it is not the driver,
  what to do (make the image again from your own disc; the supported disc's
  size; the size of the player's file), with View log and Choose another
  file, in 14 languages and for every game (`DirtyDisc.kt`). The setup
  holds a picked image to the supported disc before the build
  (`DiscCheck.kt`): its size against the whole image's and that of its game
  partition alone, and that every file of the disc lies inside it (an image
  cut short says by how much); one that differs is warned about with what
  was checked, and can be used anyway. An image of the whole disc's size is
  then compared with the supported disc's SHA-256 in the background, with
  progress on the setup's screen; the dirty-disc message says when an image
  was found identical, as the image is then not the cause
  ([android.md](docs/android.md#a-disc-read-error-dirty-disc)).
- **A cut-short image is a dirty disc for Call of Duty 4 as well.** Its
  engine does not ask the console for the error screen: a missing zone is
  `Com_Error` ("Could not find zone"), the message is left as launch data
  and the title starts its own executable again, which the app took for the
  other executable and ran as a new run. That run, the newest in the log,
  said nothing of the disc, and the screen stayed black. The image's reader
  now keeps the files its directories name whose data lies past the end of
  the copy (`Source::CutOff`, `ReadVolume::CutOff`); a title that is refused
  one and then ends on an error this way gets the same line in the log and
  its run ends, instead of starting again (`runtime/kernel/dirty_disc.h`).
- **Black Ops: dead soldiers lie down instead of standing in their bind
  pose.** The title asks whether a pose has a ragdoll with a signed
  "handle > 0", and the handle is the ragdoll body's address, in memory
  from `NtAllocateVirtualMemory`: below 0x80000000 on the console, in the
  general heap above it here, so the ragdoll never posed the skeleton.
  Black Ops' virtual memory is now at 0x40000000, as the console's is; the
  other titles keep their heap
  ([docs/BO1-BRINGUP.md](docs/BO1-BRINGUP.md)).
- **Rumble on the phone's vibrator follows the shot and holds through
  sustained fire (C0031).** The title sets the motors every frame. The app
  started a new 160 ms vibration for every change (24 for one M4 shot in
  Call of Duty 4's The Bog on the Retroid Pocket Flip 2, each one replaced
  17 ms in), and nothing while a speed held: a 1.5 s burst holds the heavy
  motor at full speed for 1.5 s, and the phone vibrated for its first
  160 ms and was still for the next 1.36 s. Now a rise starts at once, rest
  stops at once, a fall is applied at most every 50 ms (8 vibrations for
  that shot), and a held speed is renewed every 120 ms: the burst vibrates
  for its whole 1.9 s on the Flip 2. A pause cancels it (`RumbleMotor.kt`,
  `RumbleMotorTest`). The same in v0.1.14: the title's own rumble did not
  change between v0.1.14 and v0.1.15 (`MW2_RUMBLE_TRACE=1` logs every
  `XamInputSetState`; the same 12 shots traced with both builds' game code
  are the same frames and speeds, [gameplay.md](docs/gameplay.md#controllers)).
- **Black Ops III no longer writes past the end of a reservation.** Its
  console library's heap counts its blocks from 64 KB boundaries and wrote
  two bytes past its 704 KB reservation, into whatever lay behind it (in
  Shadows of Evil a thread's stack block). The console reserves at
  multiples of 64 KB when a reservation asks for large pages, as all of
  this title's do, and so does the kernel now for this title; the other
  titles keep 4 KB. `MW2_RESERVE_GUARD` sees nothing written past any
  reservation in Shadows of Evil, The Giant or a match on Combine, where
  it saw the two bytes in each before (`kernel_memory_bo3_test`;
  [docs/BO3-BRINGUP.md](docs/BO3-BRINGUP.md)).
- **The held weapon no longer vanishes for a few frames on a first visit
  while its new shaders compile.** As its lighting changes (Advanced
  Warfare's Solar, walking into the shade) every part of the weapon and
  arms takes a new vertex and pixel shader at once, seven pipelines, more
  than the compile workers, so their draws were skipped for one to five
  frames. Under "Compile shaders in the background" an object drawn the
  frame before is now drawn with the shaders, pipeline, pixel constants and
  textures it had until its own pipeline is built, with no wait
  (`State::drawn`, `NoStandIn`; `MW2_STAND_IN=0` is the old way). With
  the new shaders' pixel constants and textures the old pair drew the
  weapon black, then cyan, so it reads those of its last frame (every
  texture slot it sampled). On an AYN Thor, fresh installs,
  `aw-shadows`, five runs: no weapon part skipped, no black or cyan frame
  in the frame strips, 117.8–118.4 frames a second (v0.1.15: 117.6), the
  longest frame 77–111 ms (102), but for the suite's run, failed on pacing
  by four 250 ms waits for the window to take a frame (none in any other
  run; the rerun passed). The visualqa suite passes otherwise on both
  phones; the Flip 2's longest frames over v0.1.15 (`cod4-campaign`) are
  the title presenting late with the renderer idle, 76–79 ms on repeats.
  What each object was drawn with is written one draw after the other, a
  frame's, and read only by a draw whose pipeline is compiling
  (`DrawnBefore`): kept in one table that every draw looked up and
  rewrote, it cost Modern Warfare 2 and 3 a frame a second and more on
  the AYN Thor, whose renderer thread is busy all the time
  (`mw2-campaign`, 5,500 draws a frame in play). On the Thor, v0.1.15
  against this, four runs each in turn: `mw2-campaign` 115.2–115.6 frames
  a second against 114.5–115.0 (114.4 and 114.7 with the table),
  `mw3-campaign` 116.2–116.5 against 115.9–116.1 (114.9 twice with the
  table); with nothing kept at all `mw2-campaign` ran 115.1 and 115.5
  between two runs of this at 115.1 and 115.0. The Flip 2 holds 60 in
  both ([docs/rendering.md](docs/rendering.md#pipelines)).
- **Modern Warfare 2 and 3: the glow has its soft edge.** The glow is the
  bright parts of the scene at a quarter size, blurred twice by a pixel
  shader that reads the copy before it through a fetch that linearises.
  The console undoes its own piecewise gamma curve there; the sRGB view
  that stood in for it returned the dark values, which are most of a
  glow, at a third to four fifths (0.93 and 0.82 of the light of the two
  copies measured in `roadkill`). These two titles now sample the copy as
  it is stored and undo the console's curve in the shader
  (`bindings::kPiecewiseReadBack`): the glow round a
  sunlit wall is up to 8 of 255 brighter, 7% of that frame brighter by 1
  or more. Call of Duty 4 and Advanced Warfare bind no such copy and their
  shaders are the same words as before. The curve's numbers are in one
  place for both directions, with a test (`ctest`'s `pwl-gamma`;
  [docs/rendering.md](docs/rendering.md#gamma)). Only the pixel shaders
  that read such a copy undo the curve, in the slot they read it in
  (seven in `roadkill`, two in `trainer`; `bindings::ReadBackProgram`):
  undone after every fetch of every pixel shader, as it first was, the
  two titles' shaders were 17.5% longer (the 1,656 of `trainer`), their
  pipelines took half as long again to compile (`mw2-campaign` on a fresh
  install: 14.0 s to 20.3 s on the AYN Thor, 26.9 s to 38.5 s on the
  Retroid Pocket Flip 2) and the graphics chip a tenth longer a frame (4.7
  to 5.2 ms, 10.7 to 11.3 ms); the Thor's release-gate runs were 113.4 and
  113.6 frames a second against v0.1.15's 115.5 and 115.4. Now every
  other shader is the one v0.1.15 had, bit for bit; on the
  Flip 2 `mw2-campaign` compiles in 27.7 s at 10.9 ms a frame, and a
  second start has them from the shader cache. The glow keeps what
  it gained: of the light of the bright parts, the second blur holds 0.78
  (0.56 through the sRGB view; `trainer` on Windows, the three copies of
  a frame dumped by `MW2_DUMP_RESOLVES`).
- **`setup\setup.cmd` with nobody at the keyboard no longer stops at its
  first question.** Started without `-Yes` from a scheduled task, another
  program or `powershell -NonInteractive`, the script took the run for an
  interactive one and ended in "You cannot call a method on a null-valued
  expression" (every game). Its questions now take their defaults when
  there is nothing to read, as with `-Yes`; answers piped in are still
  read (`tests/setup_noninteractive_test.py`). `setup/setup.sh` already
  looked for a terminal.
- **Advanced Warfare with the title update: Xbox Live said "The Call of
  Duty: Advanced Warfare service is not available at this time".** The
  updated multiplayer asks for its playlists and settings under other
  names than the disc's (`playlists_tu20.aggr`, `social_tu20.cfg`) and
  reads another version of the playlist file, which counts its recipes and
  must hold at least one; the stand-in for the publisher's servers
  answered only the disc's. Every player with the map packs was affected,
  since they shipped. On Windows through the relay, two copies with title
  update 17: Find Match lists the playlists, the second copy finds the
  first's lobby, and a Team Deathmatch on Solar starts for both; the
  disc's multiplayer does the same as before, and Local Play and Exo
  Zombies in System Link with bots are unchanged. Exo Zombies' own Xbox
  Live menu now opens too, but its Find Match lists the multiplayer's
  playlists: play Exo Zombies with others through System Link. The
  runtime only: no rebuild (`tests/demonware_test.cpp`, twice;
  [docs/AW-BRINGUP.md](docs/AW-BRINGUP.md), "Xbox Live with the title
  update").
- **Advanced Warfare's multiplayer with the title update stopped at "unknown
  function" (C0022).** The Exo Zombies bots' script (C0016) was loaded in
  every game type, and it calls into the zombies' own scripts, which only
  Exo Zombies loads; the game links a script as it loads, so the virtual
  lobby behind the menus ended with "unknown function" and the title
  started again showing it. The script is now loaded in the zombies game
  type alone (`runtime/aw_game_type.h`, `tests/aw_game_type_test.cpp`). On
  Windows with title update 17 and the owner's packs: Local Play's lobby
  stopped at the error before, and with the change opens, a Team
  Deathmatch on Retreat starts, and in Exo Zombies (System Link, three
  bots) the bots still buy weapons. The runtime only: no rebuild.
- **Characters were lit from the wrong side; the game code is rebuilt once
  on update.** The recompiler packed animated models' normals and tangents
  with two axes swapped after the games skin them on the processor (and
  its unpack added the fourth component to 3.0 where Xenia adds 1.0), so
  the light seemed to come from the wrong side: in Call of Duty 4's first
  level Gaz, facing a lit window, had his back lit. The pack now matches
  its unpack and Xenia's tests. This changes the game code of Modern
  Warfare 2, Modern Warfare 3, Call of Duty 4, Advanced Warfare and Black
  Ops III, so the app builds it again once after the update, with build
  tools 3 (`toolchain-v3`, the recompiler with the fix)
  ([docs/building.md](docs/building.md#local-changes-to-xenonrecomp);
  before and after on the AYN Thor:
  [docs/rendering.md](docs/rendering.md#characters-normals-the-2_10_10_10-pack)).
  The release tool's gate 4 now refuses build tools made from another
  recompiler patch or commit than the apps'
  (`tests/release_toolchain_test.py`).
- **A game window behind another ran at half its rate on Windows 11**, where
  a covered window's process loses the 1 ms timer: the process now asks to
  keep it (`runtime/platform.cpp`). Every title: Modern Warfare 3's campaign
  built before the change presented 31 to 33 frames a second in its menus
  behind another window, and 60 once the same request was made for that
  process from outside (two runs each way).
- **World at War's multiplayer lost the match it hosted with no network**
  (`EXE_LOSTCONNECTION`): its link reads as up, as Call of Duty 4's does
  (`runtime/kernel/net.cpp`).
- **Black Ops: the screen no longer goes black at a hit (private).** The
  title halves a picture by resolving a surface drawn with one sample a
  pixel as a multisampled one (4x at half the pitch): the graded scene, for
  the blur a first hit lays over the screen, and every frame the surface
  its glow starts from. A surface here is an image per sample count, so the
  resolve found none and was skipped ("resolve of a surface never drawn
  into", 6,720 times in the owner's Thor log), and the blur was of a
  texture nothing had written: Kino der Toten went black for about a second
  at the first hit and faded back as the blur did, with or without
  pipelines compiling. Such a resolve is now a half-size copy of the
  surface that is there (`runtime/gpu/vulkan/renderer_resolve.cpp`). On
  Windows and on the AYN Thor: the hit is the red blur and the room stays
  visible (the Thor's Kino run skipped one resolve where the owner's log
  has 6,720) ([docs/BO1-BRINGUP.md](docs/BO1-BRINGUP.md)).
- **Setup and the installer accept the same Modern Warfare 3 disc.** The app's
  check of a disc took both packagings of the campaign executable
  (`d90bc8d9…`, executable version 22, the bring-up's, and `e94de720…`, the
  USA/Europe disc's, version 2), but the installer in the runtime takes the
  one it was built with, and a test app built without `MW3_XEX_SHA256` fell
  back to `d90bc8d9…` while a release is built with `e94de720…`: a player
  whose disc passed setup's check was refused with "not a disc this build was
  made from". CMake now falls back to `e94de720…` (the release's), and the
  app's check takes the one the build installs (`MW3_XEX_SHA256`, else
  `mw3/tu0`, else the release's), so a disc of the other packaging is refused
  by setup with its version and the one supported. ctest's `xex-hashes`
  (`tests/xex_hashes_test.cmake`) holds the hashes of every game in
  CMakeLists.txt, the app's kit, the release workflow and
  `update_test_apks.sh` together; `KitDiscsTest` has the discs each game's
  setup accepts.

### Added
- **A notice when a mode needs Xbox LIVE and the run is not on it.** The
  title's request to sign the first controller in is answered with why the
  player is not on Xbox LIVE (no network chosen, a network that did not
  start, or one that carries no Xbox LIVE for the game): a screen on Windows
  and Linux, a line over the game on Android
  ([docs/multiplayer.md](docs/multiplayer.md#the-notice-when-a-run-cannot-go-online)).
- **Advanced Warfare: a voice language in Settings (C0023).** Settings →
  Voice language offers the install disc's Spanish (Spain and Latin
  America), French, German, Italian, Brazilian Portuguese, Polish and
  Russian: the story films and the game's menus in that language. The
  squad's battle chatter, the levels' text, the radio during missions and
  multiplayer stay English, as the discs have them only in English, and the
  setting says so. The installer now copies the install disc's language
  folders (about 7 MB each); a game installed before that gets them copied
  from the install disc when a language is chosen, with nothing
  reinstalled. Seen on the AYN Thor told Spanish: Seoul's film in Spanish,
  the menus in Spanish, the drop pod's radio in English, 119.8 frames a
  second against 120.0 told English in the same scene
  ([docs/languages.md](docs/languages.md)).
- **The release tool keeps a game that is not released out of the public
  repositories.** Its files are named in a list the filter drops with them,
  its lines in shared files are marked and taken out, a commit message that
  names it is replaced, and `sync` refuses a mirror in which a path, a
  message or a text still names it
  ([docs/android-releases.md](docs/android-releases.md#games-that-are-not-released),
  `tests/release_unreleased_test.py`).
- **A player's own driver that does not run the game is put to them.** When
  the driver in use is the player's choice and the catalog calls it broken
  for the chip and game (Qualcomm's V@0800.71 on a Snapdragon 8 Elite in
  Advanced Warfare, which crashed in `libllvm-qgl.so` at every start), or
  its last two runs in a row crashed inside the driver's files or before
  their first frame at the driver's start-up steps, the launcher's next
  start asks once: the driver, what happened, the driver recommended for
  the phone, **Use recommended** (the app selects and tests it; the
  player's stays installed), **Keep mine** (not asked again for that
  version) and **Log**. The choice is never switched without the player.
  Runs are judged from Android's record of each end (the tombstone's
  frames, Android 12 on) and the run's own start-up steps and fault report
  in `game.log`; a crash in the game's code does not count
  (`DriverRescue.kt`, `DriverRescueTest` from three players' crashes;
  `MW2_DEBUG_CRASH_IN_DRIVER=1` crashes a run inside the driver to check
  it; docs/android.md, section 6).
- **Exo Zombies bots buy weapons and ammo** (AW title update 17): a script
  of the port's own sends each bot to a weapon station it can afford and
  presses use, so the game's own `wallbuythink` takes its points and gives
  the weapon or refills its ammo; at a station whose trigger its paths do
  not reach (Outbreak's M182 SPR) it uses the station as a press would.
  `MW2_ZOMBIE_BOTS=0` turns it off. Seen with the app's Bots in System Link,
  on Windows and on an AYN Thor to round 3, at 119.6 frames a second against
  119.8 without it; bots do not join Local Play (docs/AW-BRINGUP.md).
- **The app chooses the graphics driver, proves it, and falls back.** Each
  app carries a catalog of drivers with a pinned SHA-256 each
  (`android/drivers/catalog.json`, checked by `tools/driver_catalog.py`),
  reads the phone's chip, takes the best ranked driver for it and the game
  (the copy it carries, or a download, asked for first on mobile data) and
  runs a self-test in a process of its own before using it: the device made
  as a run makes it and a frame drawn off screen and compared, with shaders
  that ask of the driver nothing the renderer's own do not (K11MCH1's
  Turnip v26.0.0 R7 and R8, which run the games, had crashed on a vertex
  shader no game builds; ctest's `selftest-shaders`). A driver that
  fails is written down and the next is tried. A run whose renderer cannot
  start on an app-chosen driver switches to the next and starts again; a
  run that presents frames of one colour for a minute or of moving speckle
  for twenty seconds asks the player ("Is the picture wrong?") and never
  switches by itself. A driver the player chose is kept. The watch's rules
  were measured on 19,006 looks at 102 recordings of the five games: no
  recording is accused wherever the watch begins, and the worst twenty
  seconds hold 6 speckle looks where 32 are wanted
  (`tools/frame_watch_calibrate.py`, `FrameWatchTest`, ctest's
  `picture-probe`; docs/android.md, section 6).
- **Drivers from anywhere.** Settings → Graphics driver takes a zip from a
  file, from an `https://` link, or shared from another app, lists the
  catalog's other drivers for the chip with a download each, warns with the
  SHA-256 before unpacking one the catalog does not know, and self-tests
  whatever arrives. Qualcomm's repackaged drivers are linked to, never
  carried or chosen by the app.
- **Compile all shaders at boot shows how far it is.** The compile before
  the first frame was minutes of a black screen with nothing on it (1,064
  pipelines one at a time on a Galaxy A35's Mali-G68, mw2 #4), which looked
  like a freeze. A card over the screen now counts them with a bar, and says
  whether it is a one-time wait or one that comes back at every start; the
  "no picture yet" message waits while it goes on (`BootCompile.kt`,
  tested in `BootCompileTest`).
- **A Mali keeps its pipeline cache between runs from driver r38 on.** It
  was used within a run only on every Mali, so every start compiled every
  shader again. The reason given in October ("known driver deadlocks") came
  from a change that also removed the lock every creation waited on, and no
  log has shown a reloaded cache failing on a Mali; drivers older than r38
  still keep it within the run unless Settings → Keep pipeline cache between
  runs is on, and `MW2_PERSIST_PIPELINE_CACHE=0` refuses it under any. A
  cache read back now reaches the driver only when the driver's own
  `VkPipelineCacheHeaderVersionOne` names this device and its
  pipelineCacheUUID, besides the runtime's header
  (`runtime/gpu/vulkan/pipeline_cache_rules.h`, tested in
  `tests/pipeline_cache_test.cpp`). A Mali is still given one pipeline
  creation at a time under every driver.
- **Aim when firing (touch)** (off to begin with; Settings → Controls and the
  game's menu, Touch look and gyroscope; asked for by a player who plays with
  touch only and has no third thumb for Aim). The on-screen Fire button also
  aims: pressing it holds the left trigger at once and the right trigger
  after a delay that lets the sights come up (**Aim before the shot**, 200 ms
  to begin with, 0 to 500 ms); letting go of Fire lets go of both. A tap on
  Fire shorter than the delay still shoots (the right trigger is held for at
  least 70 ms, then both go up). Aim already held or toggled on when Fire goes
  down: Fire is what it was, the sights are the player's. Dragging the thumb
  on Fire to look keeps working; a controller, and the tap on the look area,
  are untouched, and the Aim button lights while Fire holds it. The rules are
  in `AimWhenFiring.kt` (`AimWhenFiringTest`), measured on a Retroid Pocket
  Flip 2 in Call of Duty 4's campaign by `tools/aim_fire.py` (Aim at 14 to 24
  ms after the finger, the first shot at 214 to 224 ms, both let go with the
  finger; the sights there take about 240 ms to come up,
  [docs/android.md](docs/android.md#aim-when-firing-touch)); `MW2_TRACE_LOOK=1`
  now also logs `trigger:` lines (what the game's poll saw of the triggers)
  and the time of each `look:` line.
- **Floating movement stick and auto-sprint for touch** (both off to begin
  with; Settings → Controls and the game's menu, Touch look and gyroscope;
  asked for in an issue on the Advanced Warfare repository and by the same
  player as Aim when firing). **Floating movement stick**: the movement stick
  is put down wherever the left thumb first touches the left side of the
  screen where no button is, and the push is measured from there, as
  Call of Duty: Mobile's is (the right half is the look area already, so it is
  the left stick that floats); the base is drawn under the thumb and not at
  all while nothing touches it. **Auto-sprint**: the stick held at 90% of its
  radius or more for 300 ms presses the game's sprint, the left stick's click,
  for the player, and pulling it back below 70% or lifting the thumb lets go;
  the Run button lights while the stick holds it. The rules are in
  `MoveStick.kt` (`MoveStickTest`); `tools/move_stick.py` checks them on a
  phone, and `MW2_TRACE_LOOK=1` now also logs `stick:` lines (the left
  stick's push and its click as the game's poll saw them).
- **Invert looking left and right, and up and down, for touch and the
  gyroscope.** The one switch ("Invert looking up and down", touch only)
  is two: **Invert looking left and right** and **Invert looking up and
  down**, each applied to a finger on the look area and to the gyroscope,
  under Settings → Controls and in the game's menu. Whoever had the old
  switch on has Invert up and down on (their touch look is as it was; the
  gyroscope follows it now). A third switch, **Controller: invert the right
  stick left and right** (off to begin with), is for a physical controller:
  Modern Warfare 2 and 3, Call of Duty 4, Advanced Warfare and Black Ops III
  each have their own invert option for up and down and none for left and
  right, so up and down is left to the game's own option, and the setting
  says so. The signs are in `LookInvert.kt`, tested in `LookInvertTest`.
- **The app in thirteen more languages.** All five apps follow the phone's
  language: Spanish, Portuguese (Brazil), French, German, Italian, Russian,
  Polish, Turkish, Arabic (right to left), Simplified Chinese, Japanese,
  Korean and Indonesian, besides English (`values-<locale>/` in main and in
  each game's flavour). The performance card, the console command dialog,
  the TU6 download and a few install and driver messages, which were written
  in code, are string resources now. `LocaleResourcesTest` checks that every
  translation keeps its English's format placeholders and formats with its
  arguments. The setup screen's buttons grow with a longer label.
- **Black Ops III in the phone's language.** Its disc, title update 5 and
  Compatibility Packs hold nine languages; the runtime now tells the title
  the dashboard language and locale it is given (`MW2_LANGUAGE`,
  `MW2_LOCALE`), and the BO3 app gives the phone's: German, French, Italian,
  Spanish (Spain, or the Americas'), Portuguese (Brazil), Polish and Russian.
  The other four games' discs hold one language, English
  ([docs/languages.md](docs/languages.md)).
- **Black Ops III is set up like the other four games.** Its app's one
  large button, **SET UP THE GAME**, leads through four steps: the disc's
  `.iso`; the player's title update 5 and Compatibility Packs 1 and 2,
  chosen as the console's folder `4156091D` (each package checked, and what
  is still missing or is no Black Ops III package said by name on the
  screen); the build; the optional map packs. It replaces the old install
  screen (still under **Repair / rebuild**). The app has the others' Log as
  a file, Report a problem (the form of `yassinsolim/bo3-recomp`), the
  Discord entry, the update check against that repository's releases, and
  performance reports (the relay takes `bo3` and the mode `zombies`).
- **Our Discord server.** Help, news and requests have a place now:
  [yassin.app/discord](https://yassin.app/discord). Each of the four
  READMEs has a Discord badge at the top and a line under Official
  downloads (bugs still go to GitHub, with the log attached: LOG -> SHARE),
  the issue forms have an "Ask on Discord" link beside the FAQs, and the app
  has **JOIN OUR DISCORD** under Help and settings (all four games), which
  opens the server's link.
- **Releases are announced on Discord.** When a release is published, a
  short message goes to the server's Releases channel: the game, the
  version, whether the game code is built again, the headline changes from
  the notes and the link
  (`.github/workflows/announce-release.yml`, `tools/release/announce.py`).
  `release.py announce --dry-run` prints the message and sends nothing
  ([docs/android-releases.md](docs/android-releases.md#the-discord-announcement)).
- **Anonymous performance reports, if you say yes (all four games on
  Android).** So the settings can be tuned for chips nobody on the project
  owns, the app can send a short report after each session: the phone model,
  chip, graphics chip and driver, Android, app and game version, the game,
  mode and map, the minutes played, the average FPS and 1% low, whether the
  graphics chip or the processor held it back, the graphics settings in use,
  how hot the phone got, and a random number that changes every month.
  Nothing else, and nothing at all unless you turn it on: the app asks once,
  after your first session, on one screen that lists every field and shows an
  example, and only once the server is there to take reports. **Settings,
  Network, Performance reports** has the switch and **Reports sent**, every
  report that left the phone. The server keeps no IP address, deletes
  reports after 12 months, and publishes medians for groups of at least five
  phones at `mw3.yassin.app/perf` ([PRIVACY.md](PRIVACY.md),
  [docs/perf-reports.md](docs/perf-reports.md)).
- **The relay can take those reports** (`--perf-port`, `--perf-db`;
  `relay/src/perf.rs`): `POST /perf`, `GET /perf/summary`, a page at `/perf`,
  SQLite beside it, a rate limit for each address held in memory only, a
  2,048-byte cap. `relay/perf-setup.sh` puts Caddy in front of it and takes
  it away again.

- **Players are told they can remove the build tools.** The setup's
  Ready to play screen, the build-finished message and the four READMEs
  say that **CoD recompilation build tools** can be uninstalled once the
  game is built, only when no port is building (all four share it), and that
  a later update needing a rebuild downloads it again and has Android ask
  to install it.

### Changed
- **A black screen says why in the log.** Ten seconds without a new frame
  on screen (then 20, 40, 80...) writes a `stall:` line naming where the
  frame is held: the title not swapping, the ring consumer stuck in one
  batch, a pipeline the driver is still compiling, or the window thread
  waiting on the driver. Asked by a Retroid Pocket 4 Pro (Mali-G77) whose
  campaign never showed a frame.
- **Phones whose little cores are clocked near their big ones keep the game
  on the big ones.** The cores were sorted by clock, and a Dimensity 1100's
  2.0 GHz Cortex-A55s, 77% of its A78s' 2.6, counted as performance cores:
  the game's threads ran on the four little cores alone. They are sorted by
  the kernel's capacity now, and the log's `cpu:` line says which went where.
- **The public mirrors take Black Ops III's source.** `release.py sync`
  refused every mirror once `bo3` was merged into `android`, for any path
  naming the game. The owner decided Black Ops III goes public, so its code,
  configuration and docs are now mirrored like Advanced Warfare's were
  before its first release; its game folders (`bo3/`, `ppc_bo3*`) are
  dropped by the filter and refused by `tools/check_no_game_files.py` and
  the history check
  ([docs/android-releases.md](docs/android-releases.md#what-must-not-reach-the-public-repositories)).
- **The release's driver gate knows the project's own Turnip.** Since the
  API 29 Turnip went into the apps (`turnip_api29.zip`, for Android 10 and
  the Adreno 8xx), `release.py`'s gate 3 refused every draft: it held every
  driver package to the community Turnip's SHA-256. It now wants both: the
  community one by its SHA-256, the project's by the Mesa commit
  `android/build_turnip.sh` pins (its `meta.json`), and no other
  ([docs/android-releases.md](docs/android-releases.md#the-automated-procedure)).
- **Looking by touch turns the view by your finger, not by a stick (all
  four games on Android).** A player without a controller wrote that "the
  screen sensitivity is bad" and that he did not like "relying on a
  joystick touch control". The look area sent the finger's speed as the
  right stick, smoothed, and the game then treated it as a stick: measured
  in Call of Duty 4, a swipe of 2 cm turned the view between nothing and
  3.4 degrees by how fast it was made, and a slow one not at all. Now the
  whole right half of the screen, beside the buttons, turns the view by
  how far the finger moves: 13 degrees for a centimetre to begin with
  (about half a turn across the screen), the same slow or as a flick and
  at 30 or 60 frames a second, 26.0 degrees for 2 cm on an AYN Thor and a
  Retroid Pocket Flip 2 in every one of the four games, with no dead zone
  and no smoothing. The game takes it as an angle, the way the PC builds
  take the mouse; a sight's zoom slows it as it slows a controller.
  - **Settings**, on the app's start screen (**Settings → Controls**) and
    in a game (**Menu → Touch look and gyroscope**), each felt on the next
    swipe: the sensitivity in degrees a centimetre, up and down as a share
    of sideways, a share while Aim is held, inverting up and down.
  - **Firing while you look**: keep your thumb on **Fire** and drag it; it
    turns the view as the look area does. So do the other buttons on that
    side. **Tap the look area to fire** is an option.
  - **Gyroscope aiming**, off unless you turn it on: turning the phone
    turns the view, always or only while you aim, with its own
    sensitivity. Not yet played with a phone in hand.
  - The right stick that stood in the middle of the look area is hidden
    (**Edit controls** brings it back; the rest of a layout you arranged
    is kept), and the buttons on that side no longer lie over one another
    or run off a 16:9 screen. The look area is the half of the screen it
    is on; drag it across the middle in **Edit controls** for the left.
  - The old "Look sensitivity" sliders and "Look smoothing" are gone:
    they set the stick. Controllers are unchanged. No game code is built
    again. `MW2_TRACE_LOOK=1` logs the view as it turns and
    `tools/touch_look.py` measures it on a phone
    ([docs/android.md](docs/android.md#looking-by-touch)).
- **A bug report's game-code line lists every library, and what each was
  built for.** It named only the disc's campaign and multiplayer, so a log
  could not show whether Advanced Warfare's title-update multiplayer
  (`libawmp17game.so`) was built. It now lists it too (built on this device,
  `MISSING`, or `not needed (no title update added)`), and for every library
  the first twelve digits of the statement it was built for, with whether
  this app takes it or a rebuild is due.
- **The release's update gate is the player's.** The previous published APK
  builds the game code on the device and the release-signed new APK goes
  over it with `pm install -r` from a file on the device; the old
  `adb install -r` check stays as its pre-check
  ([docs/android-releases.md](docs/android-releases.md#the-update-as-a-player-does-it),
  `release.py published-apk`).
- **Setting the game up is one button (all four games on Android).** A new
  player asked which came first, "Build the game code" or "Install the game
  files", and whether the multiplayer was installed by itself: the launcher
  had both as entries of equal weight, in the reverse of the order they are
  done in, beside a Play button that could start nothing yet. Now the large
  button is **SET UP THE GAME** until the game can be played, and opens by
  itself the first time. It leads through numbered screens, each with one
  sentence and one button:
  1. **Pick your disc image**: the `.iso` is found on the device, chosen in
     the Files app, or tapped in a folder. It is checked before anything is
     built, and what is wrong is said in a sentence ("This is Modern Warfare
     3. This app is for Modern Warfare 2.", a disc with the multiplayer cut
     out, a version the app does not support, a cloud file that is not on
     the device). Advanced Warfare asks for its second disc in the same step.
  2. **Build the game**: one button builds the campaign and the multiplayer
     together, with one progress bar and the minutes left. It carries on in
     the background with a notification, and after a restart or a failure
     from where it stopped; a failure is one sentence, **Retry**, and
     **Share log** under it.
  3. **Optional: add your DLC**, skipped with one button.

  Then **PLAY**. The game plays from the `.iso` where it lies, so nothing is
  copied. An app updated over an older version with the game already set up
  opens on the main screen as before, with nothing to do again.
- **The main screen is Play, one line of status and three small groups.**
  "Ready - campaign and multiplayer installed" under **PLAY**; *Play options*
  (Multiplayer, Bots), *Extras* (Add DLC, Mods) and *Help and settings*
  (Graphics driver, Settings, Log, Report a problem, Check for updates,
  Repair / rebuild, Quit). The separate build and install screens are under
  **Repair / rebuild**, for another disc image, copying the files into the
  app or building again. The "TWO STEPS TO PLAY" text with its PC commands
  is gone from the app; PC setup is in each README's advanced section.
- **The first run shows how to open the menu.** One screen over the game:
  Menu at the top right (Select and Start together on a controller), where
  the settings are, how to quit. **OK** closes it, **Don't show again**
  closes it for good.
- **Log → Share sends a file.** `<game>-log-<version>-<date>.txt`, through
  the share list, which a bug report's form takes as an attachment; it went
  as up to 200,000 characters of text, more than an issue can hold. "Copy
  the end of the log" is there for chat apps. **Report a problem** on the
  main screen opens the report form with the game, the app's version and the
  device filled in.

### Docs
- **tools/visualqa: Solar's honeycomb is not a lattice of blocks.** The
  block check counted the wall's round holes and a rack of pipes, a block's
  size from further off, in up to 23 frames of a run of `aw-shadows` on the
  AYN Thor, on `8b7d1a6` as on `fff0519`. A frame's rectangles now have to
  fill 0.86 of their boxes in the middle one (a round hole fills 0.81 to
  0.85, the recorded lattices 0.87 to 1.00); the labelled set is 14 of 14
  caught and 24 of 24 passed with a run of that wall added
  ([visualqa.md](docs/visualqa.md)).
- **docs/AW-BRINGUP.md: the bright frame in Induction's pod** is the title's
  own screens gone for a frame, seen on Windows too when the display paces
  the title at 240 Hz and never at the console's 60; the constant behind it
  is not found. A tester's rectangle in a dash in the air is the slide's
  sprite under another name, which the hook already sizes.
- Issues on the four public repositories are now filed with a form: a bug report (game, app version, device, what happened, steps, the log, an optional screenshot or video) and a performance report (device, game, map or mode, the FPS seen, settings, the log). The log is required, and the form says how to get it (LOG, then SHARE, in the app; after a crash, open the app again first, the last run's log is kept). Blank issues are off, and the issue page links each game's README FAQ. The old text that sent players to the PC launcher's REPORT A BUG is gone (`.github/ISSUE_TEMPLATE/`).
- The four READMEs now have an "Official downloads" section: the only official APKs are on each project's GitHub releases page, re-uploaded APKs and game downloads are not ours, and the game is always built from your own disc.

### Fixed
- **Android records the thread that crashed, not the next watched write.**
  The last fault handler put the system's handlers back for the whole
  process and let the fault happen again, and in that window another
  thread's write to a page the GPU watch keeps read-only (hundreds a second
  while a level loads) went to the system as the crash: a Snapdragon 8
  Elite's AW 0.1.6 log (case C0009) had Qualcomm's shader compiler crash
  on a pipeline worker, the runtime's report of it, and Android's record of
  a SEGV_ACCERR at a page boundary on the title's Database thread. The
  handler now calls the system's from the crashing thread with its siginfo
  and context, and leaves the runtime's installed for the others
  (`runtime/signal_forward.h`, ctest's `signal-forward`). On a Retroid
  Pocket Flip 2, a harness with a crashing thread and a thread writing to a
  watched page: Android named the writing thread 10 times out of 10 the old
  way, the crashing one 8 out of 8 this way.
- **Setup says why a disc image was refused.** `GameBuild.takeFromImage`
  swallowed every exception, so an image that could not be read (moved,
  deleted, its permission taken back, a failing card, no space left while
  the executables were kept) was told with the sentence for a disc of
  another region or edition (a Snapdragon 695 player's AW log, case
  C0015, where the image had most likely become unreadable). The kinds are
  now typed (`DiscRefusal`) and each has its own sentence in the setup's
  disc step and in Repair / rebuild, in the 14 languages: the image is gone
  (pick it again), its permission is (the same, and it says so), it fails
  while it is read, there is no room for the executables (it says how much
  is needed), it is no disc image of this game, an executable of the
  disc's has a version this app has no game code for (it says the version
  found and the ones supported, `versions` in the build kit,
  `android/app/build.gradle.kts`), and an executable of the supported
  version that is not the disc's bytes. The class and message of what was
  thrown go to the setup log's report (`game-build-report.txt`, which Share
  log carries). `DiscRefusalTest`.
- **"The surface will not take an identity transform; the picture may be
  rotated" no longer follows every swapchain remade on a phone held
  landscape.** The presenter does take identity there and the compositor
  turns the frame, which it says once; the warning was the `else` of that
  once and so came at every rotation and resize after the first (an HONOR
  LGN-NX1's log, Snapdragon 695, had it at each of its new surfaces, and the
  log reader listed it among the errors). It is now said only where the
  surface refuses identity (`runtime/gpu/vulkan/surface_transform.h`,
  ctest's `surface-transform`).
- **An Adreno 8xx (Snapdragon 8 Elite) gets the community A8xx Turnip a
  player plays with, in place of the project's own Mesa build.** A player
  on an 8 Elite said the driver the 0.1.6 update brought "doesn't work
  properly" and The412Banner's Turnip v27.0.0-20261121 A8xx does. Unpatched
  Mesa does not yet read the 8 Elite generation's SnapAlloc window buffers
  (Mesa MR 44464, open: a corrupted picture) nor invalidate bindless
  descriptors the a8xx way; the A8xx build carries both fixes. It is
  downloaded and hash-checked by `android/fetch_deps.sh` and
  `setup/setup.ps1` (`turnip_a8xx.zip`, GPL-3.0 as a whole, THIRD_PARTY.md),
  checked by the release's gate 3, and chosen by
  `DriverStore.bundledAssetFor` (`DriverStoreTest`); the project's build
  stays for Android 10 and the 6xx and 7xx keep R2. A player on the
  bundled driver is moved to it; one who picked another keeps theirs. Not
  run on an Adreno 8xx by us
  ([android.md](docs/android.md#snapdragon-8-elite-adreno-830-and-other-adreno-8xx)).
- **Snapdragon 8 Elite (Adreno 830) and the other Adreno 8xx get the
  project's own Turnip.** Qualcomm's driver V@0800.71 crashed in its shader
  compiler (`libllvm-qgl.so`) building one of Advanced Warfare's pipelines
  soon after start-up; the translated shaders are valid and match ones
  the same driver compiles, so nothing in them was changed. The bundled
  driver on an Adreno 8xx is now Mesa `483aff363be` built by
  `android/build_turnip.sh` (it has the a8xx fixes the community R2 lacks)
  in place of R2, chosen by `DriverStore.bundledAssetFor`
  (`DriverStoreTest`). Not yet run on an Adreno 8xx
  ([android.md](docs/android.md#snapdragon-8-elite-adreno-830-and-other-adreno-8xx)).
- **A controller on a phone is player 1, and its progress is saved.** With
  one controller, Modern Warfare 2 and 3, Call of Duty 4 and Advanced
  Warfare could treat it as a second player: "You are not signed in to a
  profile. You will not be able to save your progress", YES did nothing, and
  nothing was saved (six reports). The app gave pad slots to every device
  with gamepad bits in the order Android listed them, and to any device id
  that sent a pad event, and never noticed a device leaving: a Bluetooth pad
  that slept came back under a new id as the second controller. Now
  (`PadSlots.kt`, tested in `PadSlotsTest`) the touch controls, a built-in
  pad and the first physical pad pressed are all player 1; a slot goes only
  to a real pad (an A button or a stick, not virtual) on its first press; the
  app listens for devices added, removed and changed, and a pad back under a
  new id gets its old slot again. Each pad's name, id and slot is a `pad:`
  line in the log. A second pad that the title asks to sign in now is signed
  in on YES (Android draws no sign-in screen: the controller signs in as the
  first free profile, or "Player 2"), so its progress is saved too; the
  Android input path now tells the sign-in code which controller pressed.
- **Setup builds Modern Warfare 2's Windows game.** `setup\setup.cmd -Game mw2`
  refused `-Build pc`, and the configure it would have run could not have
  built it: the disc's version (`tu0`) was set only in the environment, which
  CMake does not read, so the desktop default `tu6` refused the disc's tree
  ("not a TU6 multiplayer tree"), and `-DMW3_LINK_PROBE=ON`, which CMake
  refuses for Modern Warfare 2, was passed for every game. The configure now
  gets `-DMW2_VERSION=tu0` for Modern Warfare 2, and `MW3_RECOMP_ONLY` and
  `MW3_LINK_PROBE` for the other three games only. Modern Warfare 2's Windows
  game is built into `out\pc-mw2` (`mw2.exe`, `mw2mp.exe`, `Campaign.cmd`,
  `Multiplayer.cmd`, its log `mw2.log`), apart from Modern Warfare 3's
  `out\pc`, since two discs in one game folder would mix. `-Dlc` with
  `-Game mw2` no longer always stops (it compared an undefined `$Version`).
  The last lines say how split screen is started, and the phone's step only
  for an Android build. Checked from a fresh clone with
  `setup\setup.cmd -Game <game> -Iso <disc> -Build pc -Yes`: each game's
  Campaign.cmd and Multiplayer.cmd reach their menus, and split screen with
  a second controller reaches a Team Deathmatch in two views.
- **Imported drivers no longer crash at start on Android 11.** Every app's
  library exported libadrenotools' function pointers under the names of the
  linker's own functions (`android_get_exported_namespace` and three more),
  and on a Realme 5 Pro (Adreno 616) a system library called our variable
  and crashed in `vkCreateInstance` with any driver imported. Those
  archives are now linked with `--exclude-libs` into every title's library
  and into `libhook_impl.so` (`cmake/android.cmake`); `readelf` finds none
  of the names exported any more.
- **Snapdragons on Android 10 and 11 get the bundled Turnip.** The app knew
  a Snapdragon only by `Build.SOC_MANUFACTURER`, which Android 12 added;
  below it `QualcommSoc` reads `Build.HARDWARE`, `Build.BOARD` and the
  OpenGL ES renderer (`QualcommSocTest`, with real phones' values). Android
  10 is given a Turnip of its own, Mesa `483aff363be` built for API 29 by
  `android/build_turnip.sh` (every community build needs Android 11's
  libc); Android 11 and later keep v27.0.0-R2. A player who had already
  chosen a driver finds the bundled one in the list, and the black screen's
  message offers it in place of an imported driver that failed. Untested
  on an Android 10 or 11 phone (docs/android.md, "Older Snapdragons").
- **Bots (Modern Warfare 3, Modern Warfare 2, Call of Duty 4): a bot no
  longer hangs in the air for minutes.** A bot that jumped to get past
  something could stay where the jump ended, 40 units over the floor and
  unable to move a unit whatever it pressed, until something killed it
  (seen on Dome, Seatown and Terminal, on the PC and the Flip 2). A bot that
  has not moved at all for three seconds, one of which it pressed to move,
  is now put back where it last walked freely and takes another way; the
  log says `was wedged at ... back to ...`. Measured with six bots on three
  Modern Warfare 3 and five Modern Warfare 2 maps: the bots walk between
  points, chase and change floors without path data
  (`runtime/bots.cpp`, docs/multiplayer.md).
- **Advanced Warfare: the drop pod's screens no longer vanish for a frame.**
  In Induction's pod the screens over the window went and the window showed
  washed white for one frame, a few times a descent (14 times in 150 s at
  250 frames a second on Windows, twice at 60, and on the phones). The
  command processor reads a frame's commands while the title already writes
  the next frame into the textures it rewrites, and such a texture was read
  again at the end of each segment that binds it, by then half the next
  frame's. Every rewritten texture, in every title, is now read where a
  frame first binds it, as Black Ops III's model lighting table already was
  (`MW2_TEXTURES_AT_BIND=0` for the old reads; `MW2_TABLE_AT_BIND` is gone):
  none in six runs on Windows at 60 and 250 frames a second
  (`runtime/gpu/vulkan/texture_cache.cpp`, docs/textures.md).
- **Android (Turnip): a frame slot no longer draws from vertex data it
  copied laps ago.** Where there is no shadow of guest memory each of the
  three frame slots keeps its own copy of the vertex data the title has not
  written, and brings it up to date from the pages the watch says were
  written. The watch refuses a run of such pages as a whole when one of
  them is written too often, and the slot then left the whole run as it
  was, the pages another slot's frame had already had watched again with
  it; the next run's stamp passed them as current. One frame in three then
  drew a model's indices over another's vertices until the title wrote the
  page again. Those pages are now copied (`Refresh`,
  `runtime/gpu/vulkan/renderer_arena.cpp`). With every kept window compared
  against guest memory at its draw: 2 to 25 stale windows a match of
  Advanced Warfare before (Windows with `MW2_NO_SHADOW=1`; 4 on a Retroid
  Pocket Flip 2), none after; 60.0 frames a second on the Flip 2 as before.
  A tester's Advanced Warfare weapon drawn as dark triangles every third
  frame is what this looks like; his fault itself was not reproduced
  (docs/AW-BRINGUP.md).
- **Advanced Warfare: a slide's blur covers the picture at any field of
  view.** A tester at 110 degrees had a blurred rectangle in the middle of
  the screen after a slide, and guessed the blur had not stretched with the
  view. So it is: the title blurs the picture's edges in a slide with a
  sprite ten units ahead of the eye that is sized for its 65 degrees, and at
  110 the sprite's own edges were inside the picture, some 530 by 300 of
  1280 by 720. The runtime now makes that sprite as much larger as the view
  is wider whenever its effect is played (`T_FX_PlayOnTag`,
  `runtime/field_of_view.cpp`), in both multiplayers (seen on Windows and a
  Retroid Pocket Flip 2) and in the campaign (not yet seen in play), so the
  edges of the whole picture are blurred as on the console
  ([gameplay.md](docs/gameplay.md#field-of-view)). The earlier runs that
  did not find it looked at dodges, whose effects have no such sprite.
- **Advanced Warfare: the field of view lasts through a death.** A tester set
  110 in the game menu and had 65 again after every respawn: the app sent
  the title's `cg_fov`, which its scripts put back at each spawn. The
  setting is now the runtime's (`MW2_FOV`, `runtime/field_of_view.cpp`), as
  in Modern Warfare 3's multiplayer, in both builds of the multiplayer
  (the campaign reads the switch as well, and the app keeps `cg_fov`
  there); turning from the hip keeps the console's speed at any view.
  The campaign scales the view's tangents rather than its angle, which that
  executable writes back into its own settings (docs/gameplay.md).
- **The PC launcher's REPORT A BUG opens the right repository.** It sent
  every game's report to `PaulCombal/mw2-recompiled`, the upstream project's
  tracker. It now opens the bug report form of the game's own repository
  (`yassinsolim/mw3-recomp`, `mw2-recomp`, `cod4-recomp` or `aw-recomp`, by the
  build's title), with the game, the version and the machine filled in, and
  the report file is named for the game. The form's Log box stays empty so
  GitHub requires it; the launcher's message says which file to drag into it
  and where it was saved, and names the right issues page when no browser
  opens (`launcher/report.cpp`, `launcher/main.cpp`).
- **Advanced Warfare: the campaign no longer calls your map packs corrupt,
  and a package that is damaged is named.** With eleven or more packs
  added, choosing Campaign ended in the game's own "An installed Content
  Pack is corrupt. It must be deleted to continue." Nothing was corrupt.
  The disc's campaign and multiplayer keep a list of twelve packages, and
  the app listed the player's packs ahead of the install disc's two: with
  eleven packs the second install package fell off the list, the campaign
  missed its files and asked whether a pack was damaged, and a
  Compatibility Pack, whose marker the disc's executables do not know, had
  been noted as one. Each executable is now given only the packages it can
  use (the install disc's and the bonus items go to all three; the map
  packs, the Season Pass and the Compatibility Packs to the updated
  multiplayer), the install disc's are listed first, the newer of two
  copies of one pack is taken, and every title update in the folder is
  tried until one fits the disc. Before that every package is checked
  against the hashes it keeps of itself (its header at each start; every
  block when Add DLC copies it and when setup lists it), and one that is
  damaged, incomplete, another game's or no map pack is left out with a
  sentence that names it, in Add DLC and in the log, which also has a line
  for each package and which executable was given it
  ([docs/dlc.md](docs/dlc.md#what-each-executable-is-given-and-what-is-checked-first)).
  Nothing is built again: the game code built for v0.1.2 is taken as it is.
  The notice was reproduced with the app as it was before the change, on
  Windows, the AYN Thor and the Retroid Pocket Flip 2, with the owner's
  eleven packs (ten do not bring it up), and is gone with the change on
  all three. Exo Zombies stays an entry of the launcher:
  on a console it is in the updated campaign's main menu, and the campaign
  here is the disc's
  ([docs/AW-BRINGUP.md](docs/AW-BRINGUP.md#the-corrupt-content-pack-notice-26-november-2026)).
- **Sound that breaks up when the processor is busy (all four games on
  Android).** With every core kept busy the mixer ran tens of milliseconds
  late several times a second, and what it then mixed in a burst was mostly
  dropped: 152 underruns in 82 seconds of play on the AYN Thor under such a
  load. The output now holds as much more sound as the mixer has been late
  lately (up to 160 ms, gone again within half a minute of the lateness),
  and the mixer's and the decoder's threads run at Android's audio priority.
  Under that load now: 1 underrun in 106 seconds on the Thor, and 12 for 38
  on the Retroid Pocket Flip 2 ([docs/audio.md](docs/audio.md)). A low frame
  rate from the graphics chip alone never broke the sound up.
- **An FPS limit of 30 or 60 no longer costs the sound on a 120 Hz screen
  when the processor is busy (all four games on Android).** For a limit of
  30 or 60 the app puts the display in its 60 Hz mode, which shows them
  evenly and saves power. In that mode an AYN Thor's system gives the game
  about half the share of a busy processor it has at 120 Hz, and the sound
  broke up: 2,427 underruns in a minute of play with a limit of 30 chosen
  and eight busy programs beside the game. Now, once the sound has broken
  up for six seconds in a slower mode, the display is asked for its fastest
  mode again for the rest of the run and the limit stays as you chose it,
  each frame shown for two of the screen's refreshes or four: 7 underruns
  in 67 seconds of play under the same load. The log says so (`adaptive:
  the display is kept at 120 Hz because the sound broke up in a slower
  mode`). The rate the app holds a run to by itself (the FPS limit's Auto,
  below) keeps the fastest mode from the start where the processor is what
  is late
  ([docs/android.md](docs/android.md#what-a-device-is-given-and-what-it-is-measured-for)).
- **No shadow, model or held weapon goes missing for a frame while a
  shader compiles (all four games on Android).** With "Compile shaders in
  the background" on, which it is unless you turned it off, a draw whose
  pipeline was not built yet was skipped until it was. That is meant for
  surfaces seen for the first time, which then come a moment late. It also
  took out things already on screen. The sun's shadow casters and the depth
  pass before the models have no pixel shader of their own, and their
  pipeline was named after whichever one the game had loaded last: each
  time that changed they were a new pipeline, and for the frame or two it
  compiled in every sun shadow was gone, and the models drawn against that
  depth with them (a fuel tank and half a shed wall in Modern Warfare 2's
  Rust, seen through for one frame). And the held weapon blinked when its
  lighting changed its shaders. Now a draw that writes no colour is drawn
  with a pixel shader that does nothing and one blend and mask, so its
  pipeline depends on the vertex shader alone, and it is built at the draw
  and never skipped (9 such pipelines in a first match, 32 to 40 ms in
  all); and a pipeline or two alone are waited for, 32 ms at most
  (`MW2_PIPELINE_WAIT_MS`), before their draws are skipped, while a first
  visit's crowd is skipped as before. On Windows with the Android settings
  (Rust and Afghan with six bots, every frame written and compared with
  its neighbours): 9 frames with something missing in 17 minutes of play
  before, each one a frame where such draws were skipped. On the AYN Thor
  one frame with a wall missing in a 170 s match before and none after; on
  the Retroid Pocket Flip 2 the skipped draws that write no colour went
  from 1,747 to 0. A first Rust match builds 212 pipelines for 228 on the
  Flip 2 and 208 for 229 on the Thor, at the same 60 and 119 frames a
  second. The cost is on a first visit only: the waits are late frames (29
  for 15 on the Flip 2, 41 for 13 on the Thor, none longer than before:
  46 and 43 ms the longest frame for 48 and 46). `MW2_DEPTH_ONLY_PIPELINES=0`
  and `MW2_PIPELINE_WAIT_MS=0` are the old way, and `MW2_FRAME_LOG=<file>`
  writes a line a frame of the draws asked for, drawn and skipped
  ([docs/rendering.md](docs/rendering.md#pipelines)).
- **Call of Duty 4 no longer stops for good the first time a level is played
  on an AYN Thor** (The Bog, 90 to 110 seconds in, a still picture until the
  game was closed; the second visit played). The sun's occlusion count was
  waited for inside Qualcomm's driver, which leaves a query or two of a first
  visit without a count for ever; the count is now read without waiting once
  its frame has finished, and a query the driver never answers counts
  nothing (`runtime/gpu/vulkan/renderer_frame.cpp`, all games share it;
  [docs/rendering.md](docs/rendering.md#occlusion-queries)). Diagnostics
  builds on Android now write every thread's stack at a `STALL`, which is
  how it was found.

### Added
- **Graphics presets, an Advanced page and a performance counter (all four
  games on Android).** **Settings → Graphics** starts with five presets, each
  with one line saying what it does: **Automatic** (the default: the game
  measures the device and settles the frame rate, the 3D scene and the sun
  shadows itself, as before), **Battery saver** (30 FPS, the 3D scene at 70%
  of its width, no sun shadows), **Balanced** (60 FPS, the scene drawn
  smaller only under load, shadows where the frames have room), **Best
  looking** (the screen's rate where the device keeps it, the whole scene at
  the screen's full resolution, shadows on, and twice the size only in a
  game where a minute of play has shown the graphics chip has the time) and
  **Custom**. **Advanced…** has each setting by itself with a line under
  it: resolution scale, frame-rate limit (Auto, 30, 60, and 90 and 120 where
  the screen is that fast), sun shadows (Auto, On, Off), render multiplier,
  dynamic resolution (On, Off, Always smaller) and the graphics driver (the
  app's or the phone's), and **Reset to automatic**. Changing one makes the
  preset Custom, and what was set by hand comes back when Custom is chosen
  again. A preset is only values of the switches the runtime already had,
  and a choice is still never overruled by what is measured. The game's own
  **Menu → Graphics** has the preset and the same settings; the three that
  need the game restarted (render multiplier, dynamic resolution, driver)
  are marked there and say so in Settings. **The performance counter**
  replaces the long statistics line: `118 FPS · 8.5 ms · held by the
  graphics chip`, small, in the top left corner, with what holds the frame
  rate where it is (the limit, the graphics chip or the processor) from the
  runtime's own measurements; a tap still opens the card with the rest. The
  log names the preset and the settings at the start of every run, and its
  line a minute says what the late frames waited for. A frame-rate limit of
  45 is no longer offered; one that was saved stays
  ([docs/android.md](docs/android.md#graphics-settings-the-presets-the-advanced-page-and-the-counter-graphicspresetskt-prefskt)).
- **The app measures what a device keeps instead of going by its chip's
  name (all four games on Android).** The defaults were the ones the two
  devices the project owns were measured to want, an Adreno 740 and an
  Adreno 650, handed out by name: an Adreno 730 or 735 got the 740's whole
  scene and its limit of 120 with nothing ever given up, and players
  reported 20 to 50 frames a second there. Now, from two-second windows of
  play (frames a second, the graphics chip's time, the renderer's thread's):
  the sun's shadows, left on *Chosen for this device*, come on after thirty
  seconds with room for them and go when frames come late; the scene is
  drawn smaller while the chip is late on every chip (down to 58% of its
  width, where an Adreno 6xx alone had it, down to 70%); and with the FPS
  limit on its new **Auto** the run is held to an even 60 or 30 when ten
  seconds did not come near the screen's rate, and goes up again when there
  is room. A limit or shadows you choose stay. On the AYN Thor with Advanced
  Warfare drawn at three times its size: held to 60 after ten seconds at 52
  frames a second, to 30 after ten at 27; with the processor kept busy by
  other programs: held to 60 and back at 120 forty-five seconds after they
  stopped; unloaded, the Thor and the Retroid Pocket Flip 2 run as before
  (118.3 and 60.4 in Seoul, 118.6 and 60.1 in S.S.D.D., by the visual suite:
  ten of ten on the Thor, and on the Flip 2 eight with two failures that are
  the check's own, said in docs/android.md). Not yet done: a device of the
  kind it is for.
  `MW2_ADAPTIVE=0` turns it off; `MW2_FPS_AUTO`, `MW2_FPS_STEPS`
  ([docs/android.md](docs/android.md#what-a-device-is-given-and-what-it-is-measured-for)).
- **A black screen says why.** When the renderer cannot start (no driver, a
  chip that lacks something it needs, named) or no picture has come in 30
  seconds, the app says so over the black screen with the chip, the driver,
  a button for the other driver and **Share log**; before, the game ran on
  without a picture and without a word. And the game's menu has **Share
  performance report**: frame rate, the chip's time a frame, device and
  settings as text.
- **Black Ops III (Xbox 360), started: Windows, and a first boot on
  Android; not for players yet** ([docs/BO3-BRINGUP.md](docs/BO3-BRINGUP.md)).
  - Android, with no PC: Install & Play from the disc image, Add DLC for
    title update 5 and Compatibility Packs 1 and 2 (the multiplayer asks for
    both), and the game code built on the device from the disc and the
    update, started by Add DLC: 8 min 49 s on an AYN Thor and 14 min 2 s on
    a Retroid Pocket Flip 2, the libraries stating what a PC's do. A match
    on Combine: 52 frames a second on the Thor, 32 to 42 on the Flip, the
    graphics chip the limit on both.
  - Both phones on 26 November, the bundled Turnip, every run recorded:
    Shadows of Evil and The Giant at 58 frames a second and a match on
    Combine at 56 on the Thor and the Flip alike, the Thor's from the app's
    own Install & Play and Add DLC. The far end of Shadows of Evil's street
    was flat rectangles for a second on the Flip as the zombies arrived
    (100 frames of 4,271): the image pool's chequerboard moves were taken
    for plain ones and made a frame late, over the neighbouring block
    (`runtime/image_move.cpp`); none in two runs since. Open: a thin streak
    from a zombie's head for a single frame, a few times a match.
  - A thread of this title has the 8,568 bytes of its own the image says,
    not 512 (`runtime/kernel/kernel.cpp`): the rest lay in another thread's
    memory, the engine's lock counts among it.
  - Windows: its multiplayer and zombies executables, as title update 5
    makes them, reach their menus; a multiplayer match against bots and one
    between two PCs through Find LAN Game; the zombies' Shadows of Evil into
    its second round, and The Giant from a player's own pack, read where it
    lies.
  - Android (`com.bo3.recomp`, built from source only): on an AYN Thor the
    menus at 57 to 60 frames a second, a multiplayer match at 43 and Shadows
    of Evil at 56. The game code is one set, made from the disc and title
    update 5; Compatibility Pack 1 and the map packs are only read from the
    `dlc` folder, so no pack ever needs a build. Its game code was built on
    a PC for these runs: the build on the device is written and has not been
    run, and the app's installer does not copy this disc yet.
  - A run under the Vulkan validation layer found a texture slot one shader
    reads both as a volume and along two axes; it is a volume now. The
    shader translator gains `getWeights`, so every game's shaders are
    compiled again once.
- **Modern Warfare 3: your own map packs, Survival maps and Special Ops
  missions.** Copy `Content\0000000000000000\415608CB\00000002` off your
  Xbox 360's hard disk and pick it with **Add DLC → Choose a folder**:
  nothing is built, and no title update is needed. The packs' maps are under
  **BONUS MAPS** in a private match, Local Play and System Link, with bots
  or other players (everybody needs the map's pack); the launcher's new
  **SPEC OPS MAP PACKS** lists the Survival maps and missions your packages
  hold and starts the one you choose. The disc's executables were made
  before any pack and lacked five things the title updates brought, which
  the runtime now supplies: the maps' rows in the menus (and the packs'
  list's cursor and height), the animations of a map's swaying props, the
  soldiers a map's fastfile holds, places for the packs' streamed image and
  sound files, and a mission's English text
  ([docs/dlc.md](docs/dlc.md#modern-warfare-3-map-packs-survival-maps-and-special-ops-missions)).
  On an AYN Thor with the owner's 26 packages: Piazza and Parish with six
  bots at 118.9 and 117.1 frames a second, Survival on Parish at 118.7, the
  mission Iron Clad at 118.3, each recorded and checked by `tools/visualqa`.
  Three pass; on Parish the buildings to one side are missing in some
  frames for 0.4 s after a respawn, which a respawn on a disc map does not
  show: an open fault ([docs/dlc.md](docs/dlc.md#what-is-tested)). A System
  Link game on Piazza between the Thor and a Retroid Pocket Flip 2 through
  the public relay played for three minutes with the same scoreboard on
  both. Nobody is given a map: only what your own packages hold is listed
  or loaded.
- **Add DLC in Modern Warfare 2's and Call of Duty 4's apps, and
  `setup.sh --dlc` / `setup.cmd -Dlc` for both and for Modern Warfare 3.**
  The same copy-the-packages design as Advanced Warfare's. Tested on Windows
  with packages made from each disc's own files, never with a real pack
  (the owner has none): Rust loaded from a package in Modern Warfare 2;
  Call of Duty 4's disc executable mounts a pack and closes it at once and
  then asks the disc alone, so the runtime now looks in the player's
  packages for a fastfile the disc has not, and Shipment loaded from one.
  Add DLC was pressed in both apps on a Retroid Pocket Flip 2 with those
  packages: copied, listed and mounted by the multiplayer (and the notice
  of Advanced Warfare's Compatibility Packs it showed there is gone).
  Setup's `--dlc` for the three older games has been read and
  syntax-checked, not run end to end
  ([docs/dlc.md](docs/dlc.md#what-is-untested)).
- **`tools/release/release.py`: a release is made by one script, behind
  gates.** It filters the branch into the four public mirrors (refusing a
  game file, a blob over 20 MB, a path of a game that is not released, or a
  push that is not a fast-forward), pushes the tags, and checks each
  drafted APK itself: the workflows ended well, no recompiled code and no
  game file, the release key, the Turnip package and libadrenotools inside
  the APK, the game code the published app took still taken (or the notes
  say it is built again), the build tools published first, and notes of
  plain text under 1,450 characters. `publish` wants the report of the
  device gates as well and afterwards fetches every download a player's
  app would ([docs/android-releases.md](docs/android-releases.md#the-automated-procedure)).
- **`tools/visualqa`: every test run is recorded and every frame of it
  checked.** `visualqa.py run <scenario> --device thor` starts a title in a
  level or a match with bots, records the screen (`adb shell screenrecord`)
  beside the run's own frame log and the frames the game writes itself, and
  prints PASS or FAIL with a picture of each fault: whole-frame flicker,
  patches lit or lost for single frames (the sun shadow's wedge), a lattice
  of blocks left out of the picture, black, white-washed and one-colour
  frames in play, ground that goes missing between two frames, a frozen
  picture, stalls, slow seconds and pop-in that lasts. Its numbers were set
  on the recordings of the faults players and testers found, and
  `visualqa.py calibrate` measures them again. `--suite` runs a campaign
  level and a match against bots of each title on both phones and is run
  before a release; a run that was not on the bundled Turnip driver fails.
  A post, a shadow's band or a ribbed wall passing in a fast turn is no
  longer taken for a patch that flashed (it is looked for in the frames
  either side), and with that one such frame in calm play fails a run: the
  faults the suite found were single frames. Advanced Warfare is played
  from its Game Disc's image with test files of its own, on both phones,
  and Survival is judged up to the results screen its first wave ends on
  ([docs/visualqa.md](docs/visualqa.md)).
- **Advanced Warfare: the app says which Compatibility Packs are missing.**
  The updated game needs all six, whichever map packs you bought, and with
  one missing it only showed its own notice that required content had been
  added to your downloads, with nothing to do but return to the main menu:
  a tester with one of the six got no further. The app now looks for them
  itself (each package's `dlccompat<n>.id` marker): **Add DLC** names the
  ones still to add and where they are on the console's disk, its entry on
  the start screen reads **ADD DLC · 2 MISSING**, the log has a `map
  packs:` line, and until all six are there **Multiplayer** stays the
  disc's version instead of stopping at the notice.
- **`MW2_TRACE_AIM=1`** (diagnostics builds, Advanced Warfare's disc
  multiplayer): the held weapon's sprint and aim times from its asset, every
  frame of an aim down the sight and how long it took. It answers a
  tester's question: the weapon that stays put after a sprint and is then
  at the sight within a few frames is the title's own timing (the aim runs
  under the sprint's end at the weapon's "from a sprint" rate; the ASM1:
  200 ms of sprint-out, 300 ms of aim, both begun together), the same on
  Windows ([docs/AW-BRINGUP.md](docs/AW-BRINGUP.md#the-aim-after-a-sprint-26-november-2026)).
- **Advanced Warfare: your map packs and Exo Zombies with the phone alone.**
  **Add DLC → Choose a folder**, pick your console's
  `Content\0000000000000000\41560914` folder (the packs in `00000002` and
  the title update in `000B0000`, which they need), and that is all: the
  app copies the packages and then builds the game code of the updated
  multiplayer itself, in the background with the build's notification, from
  your disc and your title update. No PC and no terminal. On a Retroid
  Pocket Flip 2 the copy of 3.5 GB took under a minute and the build
  5 minutes 58 seconds; the campaign and the disc's multiplayer can be
  played meanwhile, and afterwards Multiplayer is the updated game (1.20)
  and Exo Zombies is in the launcher
  ([docs/dlc.md](docs/dlc.md#advanced-warfare-map-packs-and-exo-zombies),
  [docs/ondevice-build.md](docs/ondevice-build.md#the-multiplayer-a-title-update-makes)).
  `setup -Dlc` on a PC still works and is no longer needed. Not played in
  this run: a match on a pack's map from the library built on the phone.

### Documentation
- **Every mode of every game, checked again on Windows, the AYN Thor and
  the Retroid Pocket Flip 2** ([docs/ANDROID-PROGRESS.md](docs/ANDROID-PROGRESS.md#every-mode-of-every-game-25-and-26-november-2026)).
  Split screen plays on the Flip 2 in all four games and in both Special
  Ops (with a simulated second controller: none was at hand); Modern
  Warfare 2's and 3's Find Match and Modern Warfare 2's private match by
  invitation bring the two devices into one match; Advanced Warfare's Exo
  Survival starts from the campaign's menu in the app. Three things that
  looked broken are the games' own: Modern Warfare 2's Find Match timed
  out only behind a host that took a minute to load on an overloaded PC;
  Call of Duty 4's console `map` needs Start pressed on the title screen
  first ([docs/gameplay.md](docs/gameplay.md#loading-a-level-from-the-command-line));
  and the first run's Brightness screen takes A once the slider was moved.

### Changed
- **An app is no longer built without its graphics driver by accident.**
  The apps bundle the Turnip driver and load it through libadrenotools;
  neither is in the repository (`android/fetch_deps.sh` fetches both). A
  tree without them built an app all the same, which ran on the phone's
  own driver and said so only in its log. On the AYN Thor that is a picture
  in 32-pixel blocks, missing ground and 50 to 80 frames a second where
  Turnip gives 119: test apps built that way were taken for a regression of
  the renderer on 26 November 2026, and none was there (Modern Warfare 3's
  multiplayer with six bots on current code and Turnip: clean, 118.8 frames
  a second). The Gradle build of an app now stops when either piece is
  missing and names it (`bundledDriverCheck`), a tree configured before
  libadrenotools was fetched is configured again, and CMake refuses one
  without it. `-PwithoutBundledDriver=true` builds an app for the phone's
  own driver on purpose; `setup.cmd` passes it, and says so, when the
  driver cannot be downloaded. A release never lacked the driver: the
  workflows fetch it.
- **Modern Warfare 2 holds 120 better: no sun shadows above 60 frames a
  second**, as the other three games already had it (**Settings → Graphics
  → Sun shadows → On** keeps them; at 60 and under nothing changes). On
  the AYN Thor its heaviest views, Team Player's, ran at 80 to 90 frames a
  second with them and run at 102 to 112 without; S.S.D.D. spent 39 seconds
  of 160 under 115 and spends none; the Gulag 63 and 17
  ([docs/android.md](docs/android.md#adreno-7xx-snapdragon-8-gen-2-class)).
- **An update of the app no longer asks you to build the game code again
  unless the code really changed, and then does it for you.** Nothing has
  to be built to get this: the game code you have is taken as it is, in all
  four games.
  - The app checked the game code against the tools it was made with (the
    recompiler, its patch, the configuration), so a change of those stopped
    every game, Modern Warfare 2 and Call of Duty 4 included in November
    although their code came out the same. It now checks the code itself,
    the SHA-256 of what the recompiler wrote (`generated-code`): an update
    whose code is the same costs nothing, and other code is still refused,
    by the runtime, before any of it runs
    ([docs/game-library.md](docs/game-library.md#what-they-agree-on)).
  - When an update does expect other code, an app that builds it on the
    device starts by itself the moment the update is installed, in the
    background with a notification (**Updating the game code**), from the
    disc image chosen before, and compiles only the files that came out
    different. On the AYN Thor with Modern Warfare 2: 22 seconds for a
    change of one function (10 of 111 files), with the app never opened,
    against 3 minutes 14 seconds for both titles from nothing
    ([docs/ondevice-build.md](docs/ondevice-build.md#after-an-update-of-the-app)).
    It runs on the charger or above a battery charge you choose (**Settings
    → Update the game code by itself**, 30% unless changed; it can be turned
    off), and memory and heat hold it back as before.
  - The build fetches and installs the toolchain package itself (the
    separate button is gone). Android asks once whether the app may install
    it; later toolchains replace it with no question.
  - `setup\setup.cmd -GameOnly` (`setup/setup.sh --game-only`) after a
    `git pull` compiles only the files the recompiler wrote differently,
    and installs nothing when the phone has that code already.
- **Advanced Warfare plays from its two disc images where they are.** It
  copied both discs into the app, 12 GB on the device's own storage; now
  **Play from the disc image** is the default, as in the other games: the
  game disc is read through the image, and the install disc's two content
  packages are read in place inside the second image (`MW2_INSTALL_DISC_IMAGE`,
  `ReadVolume::OpenPackage` from an offset;
  [docs/runtime.md](docs/runtime.md)). The app keeps 60 MB of its own.
  Copying is still there, the choice is kept (it used to flip to Copy by
  itself), and **Settings → Change where the game is read from** switches an
  installed game over and offers to remove the copies (11.99 GB on the
  Retroid Pocket Flip 2). Measured there with both images on its SD card
  against the copies on its own storage: Seoul 14.0, 13.7 and 13.9 s from
  the images and 13.9 and 13.7 s from the copies (from `devmap seoul` to
  the first frames of the level), Retreat 7.7, 7.8 and 7.2 s against 7.8,
  7.5 and 7.1 s (from Start Game to the team menu over the map)
  ([docs/AW-BRINGUP.md](docs/AW-BRINGUP.md#played-from-the-two-images-25-november-2026)).
- **Setup installs only on a phone it was told.** A run that asks nothing
  (`-Yes`, `--yes`, or no terminal) installs only on the phone `-Device`
  (`--device`) names, and on none when that phone is not connected: it
  used to take the only phone connected, and another in place of a named
  one that was missing. `-NoInstall` (`--no-install`) builds and touches no
  phone at all. At the keyboard nothing changes: you are asked.
- **The game code has to be built again, once, for all four games.** After
  this update the game does not start with the game code you have: the app
  says that it was built for another version of the app and offers **Build
  on this device** in the same message (a few minutes; your game files and
  saves are kept, and no disc image is asked for). The app fetches new
  build tools first (`toolchain-v2`, 43 MB, over the old ones). With a PC
  instead: `git pull`, then `setup\setup.cmd -GameOnly` (`-Game mw2`,
  `-Game cod4`, `-Game aw`; on Linux `bash setup/setup.sh --game-only`),
  which builds the recompiler again and recompiles by itself. Why: the
  recompiler kept every register of half of Advanced Warfare's and Modern
  Warfare 3's functions in memory for one bit of the processor's state
  that one routine writes
  ([docs/building.md](docs/building.md#local-changes-to-xenonrecomp)).
  With that bit left where it is, Advanced Warfare's Fusion on the AYN Thor
  goes from 115.6 frames a second to 118.8, from 82.9% of frames on time to
  93.1% and from 356 stutters in seven minutes to 95; Modern Warfare 3's
  Black Tuesday there from 88 stutters to 31 and a match with six bots from
  69 to 30; nothing is slower on the Retroid Pocket Flip 2
  ([docs/rendering.md](docs/rendering.md#more-than-60-frames-a-second)).
  Modern Warfare 2's and Call of Duty 4's code comes out the same, but the
  recompiler is part of what the app checks the game code against, so
  theirs is rebuilt too
  ([docs/android-releases.md](docs/android-releases.md#when-the-game-code-has-to-be-rebuilt)).
- **A game code the app refuses leads to the build**: the message's button
  opens **Build the game code** where the app can build it, and the text
  names the device first and the PC second.
- The app's **Open the guide** opens the README's quick start (the link
  named a section no README has), and setup's last line for Advanced
  Warfare names its README.

### Added
- **Advanced Warfare's map packs with one command on Linux:
  `setup.sh --dlc <folder>`.** A tester spent an evening on Linux Mint
  trying to get his own map packs going: `setup.sh` had no `--dlc` (only
  Windows' `setup.cmd -Dlc`), and the updated multiplayer he then built by
  hand stated another build than the app asks for, so the app would not
  load it. `bash setup/setup.sh --game aw --iso <game disc> --install-iso
  <install disc> --dlc <your 41560914 folder>` now does what Windows does:
  it looks at the folder first (no title update in it stops in seconds,
  saying what to copy), makes the update's executable from your disc's and
  your update's patch, recompiles it, builds it into the game code beside
  the other two, checks that it fits the published app and copies your
  packages to the phone. With no phone on USB (`--no-install`, or none
  connected) the last lines say what to carry over by hand. Advanced
  Warfare's README has a section for the three ways, the app's **Add DLC**
  first ([README-AW.md](README-AW.md#map-packs-and-exo-zombies),
  [docs/dlc.md](docs/dlc.md#advanced-warfare-map-packs-and-exo-zombies)).
- **What holds the AYN Thor under 120, scene by scene**, in all four games
  ([docs/android.md](docs/android.md#adreno-7xx-snapdragon-8-gen-2-class)):
  seventeen scenes measured, each thread and the graphics chip beside the
  frame rate. Everything runs at 115 to 119 but Modern Warfare 2's Team
  Player and the Gulag's heaviest seconds, held by the thread that reads
  the game's draw commands and behind it by the graphics chip. Newer
  graphics drivers (Mesa 26.3.1 and Mesa's main branch, built for this),
  the driver's and the renderer's other modes, and the copies of that
  thread given to a second one were measured there and none is faster, so
  none of that changed. In 24 to 30 minutes of play in Modern Warfare 2,
  Modern Warfare 3 and Advanced Warfare the clocks were never held back and
  nothing reset.
- **`MW2_PRESENT_AT_BLANK=1`: a frame on a 120 Hz screen 10 ms sooner, for
  whoever would rather have that than every frame** (Android). The app
  hands the screen one frame at each blank the system announces instead of
  keeping the screen's queue full: 23.5 ms from the graphics chip to the
  screen for 33 on the AYN Thor in light scenes. It is off unless asked
  for, because the full queue is also what covers a frame that takes a
  little too long: Advanced Warfare's Traffic ran at 117.5 to 118.9 frames
  a second with it and at 119.1 without. `MW2_PRESENT_MODE` asks for
  another present mode, to measure with.
- **Advanced Warfare: your own map packs and Exo Zombies.** The packs you
  bought on your Xbox 360 (Havoc, Ascendance, Supremacy, Reckoning, Atlas
  Gorge), with the free Compatibility Packs and the game's title update, are
  read from your own copies off the console's hard disk
  (`Content\0000000000000000\41560914`): the maps are under **Bonus Maps**
  in a private match or System Link, and **Exo Zombies** has its own entry
  in the launcher. The project ships none of it and downloads none. The
  packs are for the updated game, so the multiplayer is built a second time
  from your disc and your update: `setup\setup.cmd -Game aw -Dlc <folder>`
  does that and copies the packages to the phone; the app's **Add DLC**
  copies packages from a folder or the Files app and says what is still
  missing. The updated multiplayer plays with others who have the update,
  as on a console; without the update's package the multiplayer is the
  disc's, as before. Not in it: the campaign with the update, building the
  updated multiplayer's code on the device, `setup.sh` on Linux. With an
  update made for a disc in another language than English (the one tested
  is Latin American Spanish) some of the later packs' descriptions and
  menu labels stay in that language (854 strings, most of them the supply
  drops' gear). Seen on Windows and on the AYN Thor (a pack's map with
  bots, a match against a PC through the project's server and Exo Zombies,
  all at 119 FPS; Exo Zombies' later rounds only with test tools) and on
  the Retroid Pocket Flip 2 (a pack's map against a PC, 60 FPS; Exo Zombies
  not run there)
  ([docs/dlc.md](docs/dlc.md#advanced-warfare-map-packs-and-exo-zombies),
  [docs/AW-BRINGUP.md](docs/AW-BRINGUP.md#map-packs-and-exo-zombies-25-november-2026)).
- `MW2_DLC_DIR` takes several folders, with semicolons between.
- **Call of Duty: Advanced Warfare is published**, as the fourth port, in a
  repository of its own: [aw-recomp](https://github.com/yassinsolim/aw-recomp),
  v0.1.0 (`com.aw.recomp`, the campaign, the multiplayer and Exo Survival
  in one app; `README-AW.md` is its front page, with what was measured and
  what was not). You need both discs as `.iso`: the game disc and the
  install disc. The app builds the game code on the device, asks for the
  install disc after the game disc, and updates itself from that
  repository; `setup\setup.cmd -Game aw` and `setup/setup.sh --game aw`
  now download the published app instead of building one
  (`.github/workflows/android-release-aw.yml`,
  [docs/android-releases.md](docs/android-releases.md)). Known limits, as
  published: no level has been played from start to finish by a person,
  Exo Survival's later waves were reached only with test tools, and the
  campaign saves at every checkpoint where the console did not.
- **A frame reaches the screen sooner**
  ([docs/rendering.md](docs/rendering.md#presenting)), all four games on
  Android. No phone's driver here says when a present is on screen, so the
  game's 60 Hz blank ran on a timer beside the display's, and whenever the
  timer was the faster the renderer ran three frames ahead of the screen;
  at an FPS limit of 30 it always did. The blank now follows the display
  by the times Android's own swapchain keeps (`VK_GOOGLE_display_timing`),
  and at 30 a frame waits for the window to have taken the one before it.
  From the renderer finishing a frame to the frame on screen, Retroid
  Pocket Flip 2: 158 ms to 58 ms at 30, 48 ms to 31 ms at 60, 22.5 ms at
  45 as before; AYN Thor 42, 16 and 16 ms. `MW2_REPORT` says it,
  `MW2_REPORT_SECONDS` for each second with the frame's draws and copies,
  and `MW2_FOLLOW_DISPLAY=0` is the timer again.
- **Fewer drops to 45 frames a second on a Snapdragon 865**
  ([docs/android.md](docs/android.md#the-campaigns-slow-places-24-november-2026)),
  in all four games' campaigns on the Retroid Pocket Flip 2:
  - The 3D scene is drawn in fewer pixels for as long as the graphics chip
    is late with a frame, and at its whole size again afterwards
    (`MW2_SCENE_DYNAMIC`, on for an Adreno 6xx; the HUD and the menus keep
    their pixels). Modern Warfare 2's flight to the Gulag: its worst seconds
    46 frames a second to 54, 67% of its frames on time to 87%. Modern
    Warfare 3's Iron Lady: 40 to 50 after each shell to a steady 60, 116
    late frames in two minutes to 2.
  - The first time a level shows a new view its shaders are compiled on
    every core, not on the three the game itself runs on: Modern Warfare
    3's Mind the Gap ran at 41 to 45 for five seconds there and holds 56 to
    60; Advanced Warfare's Traffic opened at 23 to 49 and opens at 50 to 56.
  - The report's time on the graphics chip read nothing for a minute at a
    stretch after the chip's clock had been put back; it is counted again.
    `MW2_REPORT_SECONDS=1` writes a line for each second of play, to find a
    level's slow places; `MW2_SCENE_SHARE` draws the scene at one size, or
    at two in turn, to compare the pictures.
  The AYN Thor runs as it did (S.S.D.D., Mind the Gap and F.N.G. at 118 to
  119). Not changed: Call of Duty 4's Charlie Don't Surf, which is held by
  the renderer's thread where the helicopters land.
- **Advanced Warfare on a phone's efficiency cores**
  ([docs/AW-BRINGUP.md](docs/AW-BRINGUP.md#frame-rate-on-the-two-devices-24-november-2026)):
  the title keeps six threads busy at once and all were held to the
  performance cores, four on an AYN Thor, which were 97% busy in Fusion
  while the other three idled. Its job workers may now run on the
  efficiency cores too (`T_FRAME_PROCESSORS`): 107 frames a second to 115
  there. `MW2_REPORT` says how long each thread stood ready to run with no
  core, and `MW2_TRACE_PACING_FROM` starts the pacing trace late.
- **Fewer clears on a tiling GPU**: the EDRAM clear idiom clears a depth
  target only when something was drawn into it since its last clear, and a
  draw under a scissor at its reset value no longer grows its targets to
  the limit (Advanced Warfare on the Retroid Pocket Flip 2: 13.2 ms of GPU
  a frame to 12.8). `MW2_TIME_PASSES` lists the idiom's clears.
- **Sharpening, and what else was tried of the newer graphics techniques**
  ([docs/rendering.md](docs/rendering.md#sharpening-on-the-way-to-the-window)):
  a Sharpening setting in every title's app (Settings, Graphics; off by
  default) draws the frame to the screen through FSR 1's RCAS filter
  instead of a linear copy, at the screen's full size (`MW2_SHARPEN=<1 to
  100>`, every build). Against the same views drawn at twice the size it
  is 1.8 to 2.9 dB nearer than the app's default path at full strength,
  for 0.35 ms (Retroid Pocket Flip 2) to 0.5 ms (AYN Thor) more GPU a
  frame; the Thor gives up three frames a second in 84 where its GPU is
  the limit. Snapdragon GSR 1 and FSR 1's EASU were built, measured and
  not kept (no nearer than RCAS, the second at more than twice the cost),
  and so was frame generation from two frames (a frame 17 to 18 ms later
  on screen, the HUD smeared where the world moves behind it); the
  temporal upscalers, variable-rate shading and Qualcomm's frame
  extrapolation are set out there with what each would need.
- **Settings changed in the game, in all four titles**
  ([docs/android.md](docs/android.md#the-menu-over-the-game-gamemenukt),
  [docs/ANDROID-PROGRESS.md](docs/ANDROID-PROGRESS.md#the-menu-over-the-game-24-november-2026)):
  the app's menu over a running game is a panel of its own beside the
  picture, worked by touch or by a controller (Select and Start together
  open it), with a Graphics page: display resolution, FPS limit, sun
  shadows, sharpening, field of view, detail at distance (Modern Warfare 2), texture
  memory, the frame-rate line and Fill the screen change as they are
  chosen, without leaving the level; the internal render multiplier and
  multisampling are marked as taking effect at the next start. Every
  choice is the launcher's Settings' own (`Prefs`). Behind it the runtime
  takes `MW2_FPS_LIMIT`, `MW2_SHADOWS`, `MW2_FOV`, `MW2_LOD_BIAS` and
  `MW2_TEXTURE_BUDGET_MB` under a running title
  (`NativeBridge.nativeApplyOption`, `runtime/live_options.h`). Quit asks
  on a page a controller can answer, and the bots are a row.
- **Advanced Warfare: Exo Survival's Find Match and Combat Readiness
  Program on a relay**
  ([docs/AW-BRINGUP.md](docs/AW-BRINGUP.md#exo-survival-under-xbox-live-combat-readiness-program-24-november-2026-windows)).
  The playlists now have the title's categories
  (`relay/playlists_aw.info`): Exo Survival's Find Match lists Exo
  Survival, where it listed Team Deathmatch and Free-for-all and opened a
  Team Deathmatch lobby, and two copies on Windows meet by it and play
  round 1; Combat Readiness Program starts a Team Deathmatch with one
  player and the host's bots. The multiplayer's Find Match reads as
  before. Seen on Windows only.
- `setup\setup.ps1` writes Advanced Warfare's Windows settings (`.env`)
  with the relay and `MW2_UNLOCK_ALL=1`, as Modern Warfare 3's.
- **Advanced Warfare's checkpoints are kept**
  ([docs/AW-BRINGUP.md](docs/AW-BRINGUP.md#checkpoints-the-left-trigger-setupsh-24-november-2026),
  [docs/saves.md](docs/saves.md#advanced-warfares-checkpoints)): the title
  writes a checkpoint to the save only at the pause menu's Save and Quit,
  so a campaign left any other way resumed at the level's start. The
  runtime now gives the title's own `savegame_lastcommit` whenever a
  checkpoint is committed; Resume Game after the app was stopped goes on
  from the checkpoint, on Windows and on the Retroid Pocket Flip 2, in a
  release-signed build too. `MW2_NO_CHECKPOINT_WRITE=1` keeps the
  console's way. `setup.sh` has been run from end to end for this title
  (5 min 46 s on Ubuntu under WSL2, installed on the Flip 2).
  `MW2_INPUT_LIVE=<file>` (diagnostic) is an input script written while
  the game runs. Still open: a level played from start to end without a
  start point. Fixed with it: a tap on the middle of the touch LT pressed
  the D-pad on the Flip 2 (where touch controls overlap, the touch is the
  nearer one's, in every title's app); `setup.sh` pushed one of Advanced
  Warfare's two packages; and `setup.sh` stopped at libadrenotools when
  run a second time, for every title.
- **Advanced Warfare's multiplayer on the two devices, the rest**
  ([docs/AW-BRINGUP.md](docs/AW-BRINGUP.md#the-rest-on-the-devices-24-november-2026)):
  the AYN Thor and the Retroid Pocket Flip 2 meet by Xbox LIVE's Find
  Match through the relay (119 and 60 frames a second); Exo Survival
  starts from the campaign's own menu entry on both, and the two play it
  together through the relay; a bot leaves a full match for a joining
  player. Exo Survival's rounds 2 to 5 and its Exo upgrade station were
  seen with a test harness that keeps the player alive, which is not in
  the source: the title has no cheat for it, and without one the players
  driven here were killed in round 1.
- **Advanced Warfare's frame rate, measured on both devices**
  ([docs/AW-BRINGUP.md](docs/AW-BRINGUP.md#frame-rate-on-the-two-devices-24-november-2026)):
  `MW2_SCENE` for both of its executables, and an 832x480 scene on an Adreno
  6xx as in the other titles (Seoul's drop pod on the Retroid Pocket Flip 2:
  57.8 frames a second at the console's scene, 59.5 with it); at 60 on a
  60 Hz display the display paces it, not the guest's blank (79% of frames
  on time to 95%). On the AYN Thor the campaign's first level and a bot
  match hold 118 to 119 at the 120 cap, without the sun's shadows as
  Modern Warfare 3; its heavier Fusion is 108.
- **Advanced Warfare's campaign, a level's end and the Flip 2**
  ([docs/AW-BRINGUP.md](docs/AW-BRINGUP.md#a-levels-end-the-next-level-the-flip-2-24-november-2026)):
  on Windows Seoul's ending plays into its After Action Report and on into
  Atlas, from a start point of the level's own script (`set start
  seoul_finale_scene_start` before `devmap seoul`), and Atlas goes on to
  its training exercise. The Retroid Pocket Flip 2 plays New Game into
  Seoul, Resume Game and Atlas from Mission Select at 60 frames a second,
  from an app that one unattended `setup.ps1 -Device` run built and
  installed (8 min 43 s from the two disc images), and from game code it
  built itself (12 min 41 s, [docs/ondevice-build.md](docs/ondevice-build.md)).
  Known: a checkpoint within a level is reached and reloaded after a
  failure, and is not written to the save, so Resume Game starts the level
  again.
- **Call of Duty: Advanced Warfare, started**
  ([docs/AW-BRINGUP.md](docs/AW-BRINGUP.md)): titles `aw` and `awmp`, for
  Windows and Android (`com.aw.recomp`, built by `setup\setup.cmd -Game aw
  -Iso <game disc> -InstallIso <install disc>`; nothing is published). Both
  executables recompile clean, the install disc's two content packages are
  mounted as the game expects, and the campaign reaches its main menu and
  plays its first level on Windows and on the AYN Thor, with its exposure
  right (the scene's luminance is written back for it). The app's installer
  takes the two disc images one after the other. A first run's Brightness
  and Safe Area screens want an adjustment (a direction) before they take A.
  `tools/check_aw_xex.py`, `tools/extra_instructions.py`,
  `tools/ctr_branch_extents.py`.
- **Advanced Warfare's stepped-over instructions, checked.** The twelve
  instructions and the two half-float unpacks its configuration replaces by
  calls (`runtime/recomp/ppc_extra_instructions.cpp`) are compared with
  their definitions, element order included, by
  `tests/ppc_extra_instructions_test.cpp`: cases worked out by hand, every
  half float there is, and random sweeps against a model written in the
  console's terms. All fourteen are as defined (run on x86-64, with and
  without optimisation); none needed a change.
- **Advanced Warfare's Xbox LIVE menu, on a relay.** Its logon to the
  publisher's servers (one HTTPS request through XHttp, answered inside the
  game), the lobby, the playlists (`relay/playlists_aw.info`: Team
  Deathmatch and Free-for-all on the disc's thirteen maps) and its
  matchmaking, which lists and finds sessions through the relay's listings.
  Seen with two copies on Windows through `mw3.yassin.app`: Find Match into
  one match, and a private match joined by invitation. The relay needs no
  change. `MW2_UNLOCK_ALL` answers its item check again, which applies
  under Live. Exo Survival starts from launch data (the mode the campaign's
  menu hands over) and was played by one copy and by two through the relay,
  round 1 only. Nothing of this was run on a device
  ([docs/AW-BRINGUP.md](docs/AW-BRINGUP.md)).
- `setup/setup.sh` builds Advanced Warfare on Linux (`--game aw`; with
  `--install-iso` the install disc's two packages are read out of its image
  and copied to the phone).
- `MW2_AUDIO_DUMP=<file.wav>` writes the title's mix as it submits it, for
  checking the sound of a run nobody listened to
  ([docs/switches.md](docs/switches.md)).
- **Advanced Warfare's multiplayer plays a System Link match on Windows**
  ([docs/AW-BRINGUP.md](docs/AW-BRINGUP.md#the-multiplayer)): hosted from
  Create Game on Ascend, Bio Lab, Detroit and Retreat, and joined by a second
  copy over the local network. `MW2_BOTS`, `MW2_BOT_SKILL`, `MW2_BOT_TEAMS`
  and the console's `bots` line set the title's own bots (11 at most), which
  use the maps' paths and the exo's jumps. The title has a network link when
  a service started and its sockets are the service's, as Modern Warfare
  3's. Its streamed textures are no longer noise (`T_Image_FlushMove`).
  Create a Class needs no unlock switch in System Link: a new profile's
  Pick 13 is full and its weapons have no padlock. On the AYN Thor and the
  Retroid Pocket Flip 2 a hosted match with 6 bots holds 119 and 60 frames a
  second (Retreat, Detroit, Comeback), and the two play one match through
  the relay, each hosting in turn. Not working yet: Xbox LIVE.
- **Advanced Warfare: a join is no longer lost while the level loads.** A
  copy joining a match says nothing while its first frames of the level
  compile their shaders (6 to 11.5 seconds on Windows), and the title's
  host drops a player after 10 (`sv_timeout`): "Server Disconnected", on
  the local network as through the relay, by chance. A host built from this
  source waits as long as the title waits for a player still connecting, 40
  seconds (`runtime/aw_server.cpp`). The relay is unchanged. A copy silent
  for twenty seconds or more still gives up by itself.

### Fixed
- **Advanced Warfare: the sun's far shadows are there in every frame.** With
  Sun shadows on, shadows a few metres from the player and beyond, a
  building's on the ground, came and went for single frames while standing
  still (a tester's "yellow wedge" on Solar; Riot the same). The title
  writes the nearest depth into the middle of the far shadow map, the part
  the near map covers, once before the map's casters and once after the
  command buffer a worker recorded for them has run; the renderer answered
  either by emptying every depth image, so the map held only the casters
  drawn after the second: none when the worker had finished in time, some
  or all when the title had to draw them itself. Such a rectangle is now
  left undrawn (`runtime/gpu/vulkan/renderer_draw.cpp`,
  [rendering.md](docs/rendering.md)). The app only; the game code is as it
  was.
- **An invitation goes only to the player you choose.** "Invite network
  players" in the pause menu, the lobby's Invite and F6 on Windows invited
  everyone the game could hear, and through the server that is everybody
  playing there: a stranger's copy got one in testing. Now you get a list
  of the players heard (**Invite a network player** in the app, the
  friends screen on Windows) and the one you pick is the only one invited.
  Through the server a private match is also no longer announced to
  everyone: only the players you invited are told where it is, so nobody
  else can list it under "Join network game" or join it. On your own
  network it is still shown to everyone there. A friend on an older
  version can still be invited; to join you from his pause menu without an
  invitation he needs this one. Checked on a Retroid Pocket Flip 2 through
  `mw3.yassin.app`, with two copies on a PC set to accept invitations and
  somebody else's copy on the server: the one tapped joined the lobby and
  the match, the other two heard nothing
  ([docs/multiplayer.md](docs/multiplayer.md#lan-and-server)). The server
  itself is unchanged.
- **Advanced Warfare: Combat Readiness Program has its bots.** The match
  started with you alone in it and was forfeited after twenty seconds. The
  mode is the game's practice match, three bots a side, and it fills when
  the playlist says so; ours did not (`relay/playlists_aw.info`). On a
  Flip 2 the match now plays at 60 FPS beside and against bots. The app's
  **Bots**, when not at None, still sets how many
  ([docs/AW-BRINGUP.md](docs/AW-BRINGUP.md#exo-survival-under-xbox-live-combat-readiness-program-24-november-2026-windows)).
- **System Link between two devices that do not find each other: the app
  says why.** Our two test devices stopped hearing each other over LAN,
  and the cause was the network, not the game: one was on the router's
  Wi-Fi and the other on a second router's (a mesh system with a network
  of its own). LAN only reaches devices on the same Wi-Fi network. With
  nobody heard, "Join network game" and "Invite a network player" now ask
  whether both devices are on the same Wi-Fi and point to **NETWORK:
  Online**, which joins two networks; the READMEs' troubleshooting and
  [docs/multiplayer.md](docs/multiplayer.md#lan-and-server) say the same.
  On one network LAN works as before: an AYN Thor listed and joined a
  PC's System Link match (119 FPS).
- **A rare freeze for good in the middle of play, in all four games.** The
  runtime watches the memory the game hands the GPU by making its pages
  read-only, and a game thread that writes to one makes it writable again.
  A thread put aside in the middle of that, while another thread wrote to
  the page and the renderer watched it again, could leave the page
  read-only and recorded as writable: every later write to it then failed
  and was tried again for ever, with the picture stopped. The next write to
  such a page now puts it right (`runtime/gpu/memory_watch.cpp`). It was
  found in a title still being brought up, which stopped there in two
  matches of six and in none of the thirteen played since. No freeze of the
  four published games has been traced to it, but they run the same code
  and could have met it. App only: no game code is built again. On an AYN
  Thor, Modern Warfare 2 (S.S.D.D.) drew the same frames with and without
  it at the same speed, Call of Duty 4 (The Bog) and Advanced Warfare
  (Lagos) played, and Modern Warfare 3 was run in its menus only.
- **Advanced Warfare at 2x and 3x: the picture in a level was a white
  wash.** With **Settings → Internal render multiplier** above 1x
  (`MW2_SCALE`) the menus and the lobby were right and a match was all but
  white, on the AYN Thor and on Windows. The title works its exposure out
  from a 16x16 surface of the scene's luminance that it reads from memory,
  and the write-back that gives it one was left out under a scale: the
  title took every scene for pitch dark. The surface is now read at its
  drawn size and each texel written as the mean of the four or nine drawn
  for it ([docs/rendering.md](docs/rendering.md#resolution-scale)).
- **Add DLC said "No map packs here yet" for the whole of a copy** from a
  folder chosen with the system's picker (the screen's resume wrote over
  "Copying…"): a quarter of an hour of it with a console's whole folder.
- **`setup.sh` and Advanced Warfare's two discs.** Given the install disc
  as `--iso`, setup refused its `default.xex` as "Unsupported" and left it
  in `aw/tu0`, where the next run found it and refused the right disc too.
  A refused executable is now deleted, the two images given the wrong way
  round are taken the right way round, and the message otherwise says which
  option takes which disc.
- **`setup.sh` and the system's programs.** The programs it needs are
  checked before anything else and named with the one command that
  installs them (apt, dnf, pacman or zypper). It offers to run that
  command only at a keyboard: with `--yes` it used to start `sudo` and wait
  for a password nobody was there to type. A failing `apt-get update` (a
  third-party repository's expired key) no longer stops it.
- **`setup.sh --xex-dir` naming the repository's own folder** (`aw/tu0`)
  stopped at `cp: ... are the same file`.
- **The sound no longer falls behind the picture the longer you play, in all
  four games on Android.** The mixer made its 256-sample frames every 5333
  microseconds on the system's clock, 62 samples in a million more than a
  device plays, and what was made beyond what was played stayed in the
  output's queue for good: 3.3 ms more every minute on the Retroid Pocket
  Flip 2 and 3.7 on the AYN Thor (the queue from 4 to 41 ms in ten minutes
  there), so the sound of everything was a tenth of a second late after half
  an hour and 170 ms late, where the queue is full, after about fifty
  minutes. A cutscene's speech against its lips is where it shows, and a
  Bink movie's too: the title times a movie's pictures to the sound it has
  handed over, not to what is heard. Now the mixer follows the device (half
  a hundredth slower while the queue holds more than it does when both are
  on time, as much faster while it is empty), and the queue is 6.7 ms after
  ten minutes as at the start there, and on the Flip 2 a movie started ten
  minutes in has its sound 17 ms after its picture (12 ms for one started
  after thirty seconds). A mixer frame that came late (a level
  starting, pipelines compiling) used to be passed over, which left every
  sound then playing that much behind until it ended (107 ms in one level
  start on the Thor, 60 ms over two minutes of a loading movie on the Flip
  2): it is mixed now, and the frames mixed late are not played once the
  queue is back to what it holds on time. Measured with `MW2_TRACE_MOVIES=1`
  (new: a movie's pictures, the mixer's frames and the output's queue on one
  clock, [docs/switches.md](docs/switches.md)) against the movie's own sound
  track found in `MW2_AUDIO_DUMP`'s file; [docs/audio.md](docs/audio.md).
  An application update, with nothing to build again.
- **The log says when the device keeps the sound off its low-latency
  output.** A system-wide equaliser or sound effect does that, and so do
  Bluetooth headphones; the sound is then a tenth of a second and more
  behind the picture whatever the game does (a movie's sound 124 ms after
  its picture on the AYN Thor with JamesDSP on, 36 ms with it off).
- **A folder of disc images is taken as that, in all four games.** A player
  who keeps his `.iso` files in a folder of their own
  (`<SD card>/Roms/xbox 360/Call Of Duty - Advanced Warfare/`) and chose that
  folder was treated as having chosen a disc's extracted files: the build
  screen said there was no `default.xex` in it, and the install screen
  switched to **Copy the game files into the app** and failed the same way.
  Now the images in a chosen folder are told by what is in them (the title's
  number in the executable, Advanced Warfare's install disc by its package
  folder) and taken: both of Advanced Warfare's at once. The browser says
  that an `.iso` can be tapped, a folder with nothing of this game says so,
  and when a folder really is extracted files the install screen says why
  **Play from the disc image** is greyed out instead of only switching.
- **A disc image is found wherever it lies.** The build screen and the
  launcher looked in the Download folders only; they now look through the
  device's storage and each memory card, four folders deep, for an image of
  this game under whatever name. Advanced Warfare's install disc is found
  with its game disc, and the two can be selected together in the Files app.
- The app's browser lost the way back to the device's own storage once a
  memory card had been opened; the top of each storage now lists the others.
- **Advanced Warfare no longer flickers.** A few times a second one frame
  was brighter than its neighbours, the whole picture with the HUD (seven
  times in eight seconds of the multiplayer's lobby and ten in twelve
  seconds of a match on a Retroid Pocket Flip 2; the logs of Windows runs
  show it too). The game's Brightness reached the screen for those
  frames only: the rest were shown through a plain ramp, because a block
  the game's graphics library reads at every frame was left as the stack
  had it. It is filled now, so every frame has the game's Brightness and
  the picture is a little brighter than before; lower
  **Options > Brightness** if you had raised it to make up. Modern Warfare
  3 never showed its own Brightness for the same reason and does now;
  Modern Warfare 2 and Call of Duty 4 are unchanged
  ([docs/rendering.md](docs/rendering.md#gamma)).
- **Call of Duty 4 holds an FPS limit of 45**, set in the game's menu or
  before the start: its own limiter let three frames through in the time
  of one (136 a second, which the display then paced), so the runtime
  holds its presents to the limit instead: 45.0 on both devices.
- **The on-screen controls stay off** (and every other choice made in the
  game stays made): the launcher and the game are two processes with one
  preference file, each wrote its own stale copy over the other's, and a
  write still queued when the game's process was killed was lost. The
  file is read again when the other process has written it, and the game
  waits for its writes before it ends. With them off, the Menu button and
  Select and Start on a controller still open the menu that turns them on.
- Settings offered Detail at distance in Call of Duty 4 and Advanced
  Warfare, which have no such hook; it is Modern Warfare 2's alone.
- **Advanced Warfare: wall panels drawn as coloured noise for a whole
  match, now and then.** The title draws some moves of its streamed
  images' pool in pieces; the copy was made at the first piece and the
  move forgotten, so a later piece could be taken for the next move to
  the same place, whose copy was then made too early, from memory the
  pool had not filled yet (4 to 146 times in 150 seconds on each of the
  thirteen multiplayer maps; seen as noise once, on Bio Lab's outside in
  Exo Survival). A move is now held until its last piece
  (`runtime/image_move.cpp`,
  [docs/AW-BRINGUP.md](docs/AW-BRINGUP.md#wall-panels-as-coloured-noise-24-november-2026)).
  Modern Warfare 2 and 3 draw every move in one piece and are unchanged.
- **Advanced Warfare: Create a Class had padlocks under Xbox LIVE on a
  phone.** The app set `MW2_UNLOCK_ALL` for Modern Warfare 3 only; it now
  sets it for Advanced Warfare's multiplayer too, with its own switch in
  Settings ("Unlock all items", on unless turned off).
- `NtCreateSemaphore` read its counts from the registers of Windows' call,
  which has an access mask this console's has not (Modern Warfare 3 imports
  it too).
- **Advanced Warfare: textures drawn as coloured noise.** The title's pool
  of streamed images moves a block by having the GPU copy it, which the
  renderer does not do; the copy is now made as it is for the earlier
  titles (`T_Image_FlushMove`, `runtime/image_move.cpp`). Buildings, faces
  and the drop pod of the first level were wrong from its first minute.
- **Setup no longer installs on a phone nobody chose.** With more than one
  phone connected, a run that asks nothing (`-Yes` / `--yes`, or no
  keyboard) and names none (`-Device` / `--device`) took whichever adb
  listed first, and for Advanced Warfare copied 4 GB to it. It now installs
  on none, says the build is ready and prints the command for each phone.
  With somebody at the keyboard, or one phone, nothing changes
  (`setup/setup.ps1`, `setup/setup.sh`).

## [v0.1.7] - 2026-11-24

Modern Warfare 3's and Modern Warfare 2's v0.1.7 and Call of Duty 4's
v0.1.2, from the same commit.

### Highlights
Each game's release notes, in plain text.

Modern Warfare 3, v0.1.7

- No PC needed: build the game code on your device in about 5 to 8 minutes.
  Install the app, choose Build on this device, pick your disc image (.iso)
  with the Files app, and tap Build. The app fetches the compiler once (43
  MB), then works in the background with a progress bar: you can pause it,
  use other apps or lock the screen. Measured: 4 min 40 s on an AYN Thor
  (Snapdragon 8 Gen 2), 8 min on a Retroid Pocket Flip 2 (Snapdragon 865, 8
  GB). A PC still works as before (setup.cmd, or setup.sh on Linux).
- Play straight from the disc image. Install & Play no longer copies 7 GB:
  the game reads its files out of the .iso where it lies, on the device or
  on an SD card, and is ready in a second. Loading takes the same time as
  from copied files. Copying is still a choice, and Settings, Files moves an
  installed game either way.
- The image is chosen once: Install & Play uses the one you picked for the
  build.
- Your own map packs (experimental): the multiplayer lists and mounts the
  downloadable content packages you copy from your own console into a dlc
  folder. Tried with test packages only; no real map pack yet.
- The start screen names the two steps of setting up, says which is done,
  and leads to the first.
- A hot device or one short of memory builds with fewer compilers instead of
  stopping; a build Android interrupts carries on by itself.

The game package built for v0.1.0 to v0.1.6 still fits: nothing to build
again.

Modern Warfare 2, v0.1.7

- No PC needed: build the game code on your device in about 3 to 6 minutes.
  Install the app, choose Build on this device, pick your disc image (.iso)
  with the Files app, and tap Build. The app fetches the compiler once (43
  MB), then works in the background with a progress bar: you can pause it,
  use other apps or lock the screen. Measured: 3 min on an AYN Thor
  (Snapdragon 8 Gen 2), 5 min 30 s on a Retroid Pocket Flip 2 (Snapdragon
  865, 8 GB). A PC still works as before (setup.cmd, or setup.sh on Linux).
- Play straight from the disc image. Install & Play no longer copies 7 GB:
  the game reads its files out of the .iso where it lies, on the device or
  on an SD card, and is ready in a second. Loading takes the same time as
  from copied files. Copying is still a choice, and Settings, Files moves an
  installed game either way.
- The image is chosen once: Install & Play uses the one you picked for the
  build.
- Your own map packs (experimental): the multiplayer lists and mounts the
  downloadable content packages you copy from your own console into a dlc
  folder. A test package played Rust; no real map pack has been tried yet.
- The start screen names the two steps of setting up, says which is done,
  and leads to the first.
- A hot device or one short of memory builds with fewer compilers instead of
  stopping; a build Android interrupts carries on by itself.

The game package built for v0.1.0 to v0.1.6 still fits: nothing to build
again.

Call of Duty 4, v0.1.2

- No PC needed: build the game code on your device in about 2 to 4 minutes.
  Install the app, choose Build on this device, pick your disc image (.iso)
  with the Files app, and tap Build. The app fetches the compiler once (43
  MB), then works in the background with a progress bar: you can pause it,
  use other apps or lock the screen. Measured: 2 min 12 s on an AYN Thor
  (Snapdragon 8 Gen 2), 3 min 49 s on a Retroid Pocket Flip 2 (Snapdragon
  865, 8 GB). A PC still works as before (setup.cmd, or setup.sh on Linux).
- Play straight from the disc image. Install & Play no longer copies 7 GB:
  the game reads its files out of the .iso where it lies, on the device or
  on an SD card, and is ready in a second. Loading takes the same time as
  from copied files. Copying is still a choice, and Settings, Files moves an
  installed game either way.
- The image is chosen once: Install & Play uses the one you picked for the
  build.
- Your own map packs (experimental): the multiplayer lists and mounts the
  downloadable content packages you copy from your own console into a dlc
  folder. Tried with test packages only; no real map pack yet.
- The start screen names the two steps of setting up, says which is done,
  and leads to the first.
- A hot device or one short of memory builds with fewer compilers instead of
  stopping; a build Android interrupts carries on by itself.

The game package built for v0.1.0 and v0.1.1 still fits: nothing to build
again.

### Added
- **Build the game code on the device itself**
  ([docs/ondevice-build.md](docs/ondevice-build.md)): no PC and no GitHub,
  for all three games. The launcher's two steps lead with **Build on this
  device**; the build screen takes the disc's two executables from a disc
  image chosen with the Files app (on the device or a memory card, no
  storage permission), from one in Download or from the installed game
  files, installs the toolchain package from its release, and recompiles,
  compiles and links in the background with a progress bar, the time left,
  pause and carry on. Whole builds: Modern Warfare 2 in 3 minutes on an AYN
  Thor and 5 and a half on a Retroid Pocket Flip 2 (8 GB), Modern Warfare 3
  in 4 min 40 s and 8, Call of Duty 4 in 2 min 12 s and 3 min 49 s. Played
  on what was built: Call of Duty 4's F.N.G. on both devices, and a System
  Link match hosted in each game. The library is loaded from the app's own
  storage; a game package built on a PC still works. After an update that
  needs new game code the same entry builds it again, with no disc image.
  - **The toolchain package has a release of its own**
    ([docs/android-releases.md](docs/android-releases.md#the-toolchain-release)):
    `toolchain.yml` builds `recomp-toolchain.apk` from sources on a GitHub
    runner (45 minutes), signs it with the release key and drafts the
    pre-release `toolchain-v1` in Modern Warfare 3's public repository, with
    the licences, every notice and the recompiler's whole source (it is
    under the GPL-3.0). `setup/toolchain.json` names the release, the
    version and the APK's SHA-256; an app downloads that file, hands it to
    Android's installer only when the hash is the list's, and uses only a
    package of that version. `MW2_TOOLCHAIN_URL` and
    `tools/serve_test_release.py --toolchain` try it before it is published.
  - The disc image is chosen once: the one the build took the executables
    from is what Install & Play offers, a document on a memory card
    included.
  - Memory and heat were made to happen on the Flip 2: with 1.3 GB free the
    build ran seven compilers and then eight again; with 0.4 GB Android
    ended it and it started again by itself and finished; at a reported
    47 °C it ran four, at 51 °C one.
- **Building the game code without a Windows PC**
  ([docs/BUILD-WITHOUT-PC.md](docs/BUILD-WITHOUT-PC.md)).
  - `setup/setup.sh`: setup for Linux, for all three games
    (`bash setup/setup.sh --game mw2 --iso <file>`). It fetches a pinned JDK
    and the Android SDK and NDK into `.toolchain/`, reads and checks the
    executables, recompiles, builds the game package, downloads the
    published app and installs both over adb (`--device`). The number of
    compilers follows the free memory, and it says how much memory and time
    the build took. Android only; the Windows game stays `setup.ps1`'s.
    Tested on Ubuntu 24.04 (WSL2) from a fresh clone for Modern Warfare 2:
    2 minutes 32 seconds, 3.3 GB of memory in use at most, the same
    statement as the Windows build's, and the package starts the game on a
    Retroid Pocket Flip 2. One compiler takes 320 MB at most.
  - With no PC at all: the app's **Settings → Files → Prepare files for
    building online** writes the disc's two executables into Download (from
    the installed game files, or read out of the disc image), and the
    workflow in `setup/recomp-builder/` (the template repository
    `yassinsolim/recomp-builder`) builds the game package from them in the
    player's own private repository. It refuses to run in a public
    repository and keeps the package as a draft release, which only the
    owner can see. Not yet run on GitHub from start to finish, and not in
    the READMEs until it has been.
  - The app's messages about missing or outdated game code name both.
- The build tools for building the game code on the phone, as a package of
  their own (`com.recomp.toolchain`, `android/toolchain`,
  `tools/toolchain/build.sh`): clang and lld 19.1.7, XenonRecomp and
  XenonAnalyse for arm64 Android, with Android's headers from AOSP and LLVM's
  libraries built from source, nothing of the NDK's. Modern Warfare 2's game
  library builds with it on an AYN Thor in a minute and a half and on a
  Retroid Pocket Flip 2 in two and a half, and states what the PC's states
  ([docs/ondevice-build.md](docs/ondevice-build.md)).
- `tools/check_no_game_files.py` refuses a tracked APK and any tracked file
  over 20 MB.
- **Play from the disc image, on the device or a memory card (all three
  games, Android).** Install & Play no longer copies 7 GB: the game reads its
  files out of the `.iso` where it is, and only the two executables and the
  start screen's picture (11 MB) go into the app. The image may be in
  `Download`, on a memory card, or anywhere the Files app reaches (the app
  keeps the permission and reads through the open document, so no all-files
  access is needed). Copying the files into the app is still a choice on the
  install screen, and **Settings → Files → Change where the game is read
  from** moves an installed game either way, offering to delete the 7 GB of
  copies. Saves, settings, mods, camouflage packs and an update's files stay
  in the app, and a file there is read before the image's. Measured on a
  Retroid Pocket Flip 2 (cold file cache, two runs each): Modern Warfare 2's
  S.S.D.D. loads in 3.6 s from the image on the device, 3.7 s from copied
  files and 3.8 s from the image on a memory card (exFAT, 59 MB/s); The Gulag
  in 6.2, 6.3 and 6.9 s; no late frames in the half minute after either.
  From the image: Modern Warfare 2's Terminal (multiplayer) 5.9 to 6.5 s,
  Modern Warfare 3's Survival on Resistance 13.2 to 13.5 s, Call of Duty 4's
  F.N.G. 5.1 s with its high mips read from the image's `highmip` folder
  (`runtime/kernel/volume.{h,cpp}`, `kernel/files.cpp`, `DiscImage.kt`,
  `InstallActivity.kt`; [docs/android.md](docs/android.md#the-game-files),
  [docs/runtime.md](docs/runtime.md#files)).
- **Your own map packs (experimental).** The multiplayer of each game lists,
  mounts and reads the downloadable content packages a player copies from
  their own console into a `dlc` folder, where they lie, with the licence
  bits the package carries. Tested with synthetic packages made from a disc's
  own files (Modern Warfare 2 played Rust out of one); **no real map pack has
  been tried**, and Modern Warfare 2's and 3's were made for a later game
  version than the disc's. What to supply, what the runtime does and what is
  untested: [docs/dlc.md](docs/dlc.md).
- **The two steps of setting up, said first.** The app is published without
  the game's code, and a player who installed it alone ran Install & Play and
  only then read "The game code is not on this device". The launcher now
  shows both steps with which is done (1. build the game code, on the device
  or on a PC; 2. Install & Play), in a dialog at the start while the game
  code is missing, with **Build on this device** and a button to the
  README's new **Two steps to play** section, which each of the three
  READMEs now opens with.
- The file browser lists a memory card at the top of the device's storage.

### Tests
- `kernel_files_test`: a synthetic disc image (by path and by descriptor)
  under the game folder, and a synthetic content package mounted as a drive;
  `kernel_xam_test`: the downloadable content enumerator. Both were built
  with the NDK and run on an arm64 Android device.

### Fixed
- Install & Play offered another game's disc image when it was the only one
  in Download (Modern Warfare 3's, to Modern Warfare 2's app): the image
  the build screen checked comes first.
- "1 compilers at once".

## [v0.1.6] - 2026-11-24

Modern Warfare 3's and Modern Warfare 2's v0.1.6 and Call of Duty 4's
v0.1.1, from the same commit.

### Highlights
Each game's release notes, in plain text.

Modern Warfare 3, v0.1.6

- Private matches and invitations work through the server. Joining a
  private match ended in "Unable to join game session"; the pause menu now
  has Invite network players and Join network game.
- A name of your own online. Every device was "Player 1". The name is now
  your device's (for example "AYN Thor 5DF4") until you type one, and the
  multiplayer asks once at its first start.
- The start screen says when the system holds the screen under the FPS
  limit (an AYN Thor put back to 60 Hz) and how to change it: Settings,
  Display, Smooth Display, or the refresh rate tile in the quick settings.
- Join network game lists every player, two of one name included.
- After a new graphics driver or a lost driver cache, the pipelines of maps
  played before are compiled on the fast cores during menus and loading:
  413 in 5.7 s on a Retroid Pocket Flip 2, where they took 39.9 s.
- A tidier update dialog: the notes as a list, and whole. You see it from
  the next update on.
- The launcher no longer starts the game again after you quit, when Android
  had closed the launcher during the run.
- The bots run on code now shared by all three games; they play as before.

The game package built for v0.1.0 to v0.1.5 still fits: nothing to build
again.

Modern Warfare 2, v0.1.6

- A name of your own online. Every device was "Player 1". The name is now
  your device's (for example "AYN Thor 5DF4") until you type one, and the
  multiplayer asks once at its first start.
- The start screen says when the system holds the screen under the FPS
  limit (an AYN Thor put back to 60 Hz) and how to change it: Settings,
  Display, Smooth Display, or the refresh rate tile in the quick settings.
- Join network game lists every player, two of one name included.
- A tidier update dialog: the notes as a list, and whole. You see it from
  the next update on.
- Small CPU savings in the renderer: its look-ups went from 9% of the
  render thread's time to 5% in S.S.D.D. The frame rate is the same within
  what two runs differ by.
- After a new graphics driver or a lost driver cache, the pipelines of maps
  played before are compiled on the fast cores during menus and loading.
- The launcher no longer starts the game again after you quit, when Android
  had closed the launcher during the run.
- The bots run on code now shared by all three games; they play as before.

The game package built for v0.1.0 to v0.1.5 still fits: nothing to build
again.

Call of Duty 4, v0.1.1

- Bots. On the start screen: Multiplayer, then BOTS, to choose how many (up
  to 17) and how good. Host a System Link match and they join it, pick a
  team and a class, fight, score, and leave to make room when a player
  joins. The pause menu changes their number in a match. Six on Crash
  played a ten-minute match at 60 FPS on a Retroid Pocket Flip 2.
- Their limits: the maps have no path data for them, so they feel their way
  round walls; no grenades or objectives. They join only the matches your
  device hosts.
- Xbox LIVE Find Match in Free-for-all, and a private match joined from the
  pause menu (Join network game), were played between two devices through
  the server.
- Quitting after INSTALL & PLAY stays in the launcher: it started the game
  again when Android had closed the launcher during the run.
- A name of your own online. Every device was "Player 1". The name is now
  your device's (for example "AYN Thor 5DF4") until you type one, and the
  multiplayer asks once at its first start.
- The start screen says when the system holds the screen under the FPS
  limit (an AYN Thor put back to 60 Hz) and how to change it: Settings,
  Display, Smooth Display, or the refresh rate tile in the quick settings.
- A tidier update dialog: the notes as a list, and whole. You see it from
  the next update on.

The game package built for v0.1.0 still fits: nothing to build again.

### Added

- **Bots in Call of Duty 4's multiplayer.** The launcher's **Bots** entry,
  Settings → Multiplayer and the pause menu's **Bots in my matches** are in
  Call of Duty 4's app as well: choose how many (up to 17) and how good,
  host a System Link game, and the bots join it, pick a team and a class,
  fight, score and leave to make room when a player joins. On the PC:
  `MW2_BOTS` (up to 23: this game's server has 24 slots), `MW2_BOT_SKILL`,
  `MW2_BOT_TEAMS`. `runtime/bots.cpp` plays all three games' bots now; Call
  of Duty 4's addresses are in `runtime/title.h` with how each was found
  ([docs/multiplayer.md](docs/multiplayer.md#call-of-duty-4s-bots)). The game
  package built for v0.1.0 still fits: nothing to build again.
- **A name of your own online.** Every device was "Player 1". The name is now
  the device's until you give one (its model and four characters, "AYN Thor
  5DF4"), and the first start of the multiplayer asks for it. On Windows
  setup offers the computer's name the same way.
- **The launcher says when the screen is held under the FPS limit** (an AYN
  Thor put back to 60 Hz), and where to change it; the note in the game fits
  the two lines Android shows of it.
- **Modern Warfare 3: Invite network players and Join network game** in the
  pause menu whenever it plays through a relay.

### Fixed
- **Join network game lists every player.** Two players with the same name
  were one line; they are told apart by their ids now.
- **Modern Warfare 3's private match can be joined** (and an invitation to it
  accepted). It ended in "Unable to join game session" after twenty seconds.
- **The update's notes** are shown as a list with titles, without Markdown's
  signs, and whole.
- **The launcher does not start the game again** after a Quit when Android
  had ended the launcher under the run.
- **After a new graphics driver or a lost driver cache** the pipelines a
  previous run recorded are compiled on the fast cores while a menu or a
  loading screen is up: 413 of them in 5.7 s on a Retroid Pocket Flip 2
  where they took 39.9 s.

### Changed
- **The ring consumer's look-ups, measured on the AYN Thor**
  ([ANDROID-PROGRESS.md](docs/ANDROID-PROGRESS.md#the-ring-consumer-profiled-on-the-ayn-thor-24-november-2026)).
  The vertex ranges a frame slot keeps are two rows in the order of their
  starts in place of trees, and the ranges met once a table; the shaders,
  pipelines and shader loads asked for lately are found by their hash before
  the maps are; an address' heap block is remembered by its megabyte. By
  simpleperf the look-ups go from 9% of the consumer's time to 5% in Modern
  Warfare 2's S.S.D.D.; the frame rate is what it was within what two runs
  differ by (Team Player 82.2 to 83.9 frames a second before, 81.5 to 85.7
  after), and the picture is the same.

## [v0.1.5] - 2026-11-23

Modern Warfare 3's and Modern Warfare 2's v0.1.5, and Call of Duty 4's first
release, v0.1.0, from the same commit.

### Highlights
Modern Warfare 3 and Modern Warfare 2 (plain text: the app's update dialog
shows a release's notes as they are written).

- Online: each copy now uses a network port of its own, so two devices on
  the same Wi-Fi can both reach the server. Before, the second one timed
  out ("did not answer within 5 seconds") and stayed offline.
- A memory leak in the shared online code is fixed. It ended long Call of
  Duty 4 matches; ten-minute Modern Warfare 3 and 2 matches showed no sign
  of it.
- Setup moves the game files aside in a second when it replaces an app
  signed with another key, instead of copying 6 to 8 GB out and back.

The game package built for v0.1.0 to v0.1.4 still fits: nothing to build
again.

### Added
- **Call of Duty 4: Modern Warfare, a third game**, with a public repository
  of its own, `yassinsolim/cod4-recomp`, whose releases carry its app
  (`com.cod4.recomp`, v0.1.0 first; `README-COD4.md` is that repository's
  README). `setup\setup.cmd -Game cod4` builds the game code from your own
  disc for Android and Windows and downloads the published app, which
  updates itself from there. The campaign and a System Link match play;
  `docs/COD4-BRINGUP.md` says what has been checked and what has not.

### Fixed
- **Call of Duty 4, before its first release**: the larger campaign levels load
  instead of ending in "Out of memory"; the multiplayer starts on Android,
  and a System Link search finds a host on another device; a core no longer
  spins waiting for the sun's occlusion count at 120 frames a second.
  Measured on the AYN Thor and the Retroid Pocket Flip 2
  (`docs/COD4-BRINGUP.md`). Modern Warfare 2 and 3 are unchanged.
- Call of Duty 4's multiplayer: the app's pause menu no longer offers Modern
  Warfare 2's Max rank, Unlock all and Prestige entries, which write that
  game's stats file.
- Setup, replacing an app signed with another key (all three games): the
  game files and saves are moved aside beside the app's folder, a rename
  that takes a second, where the place it used before made Android copy all
  6 to 8 GB out and back (minutes, and long enough to time out).
- **Online from a second device on the same Wi-Fi** (all three games): every
  copy came to the relay from the same port, and behind some routers the
  second one in a household got no answer ("did not answer within 5
  seconds") and stayed offline until restarted. Each copy now uses a port
  the system picks.
- **Call of Duty 4's Xbox LIVE Find Match** through a relay: the playlists
  offered were Modern Warfare 2's, with maps this game does not have, and a
  Team Deathmatch lobby stayed at "Match beginning in: 0" because the host's
  read of the players' skill was never answered in a form it takes. It has
  its own playlists (Team Deathmatch and Free-for-all on the disc's sixteen
  maps) and the read is answered with no rows. Two players who search in the
  same second no longer end in a lobby each.
- **Call of Duty 4's multiplayer ended every match after about five
  minutes** on a 120 Hz device (ten on a 60 Hz one) with "Xbox 360 Error 6
  while trying to enumerate lsp title servers", and the host's screen stayed
  black: memory the game takes each frame while it looks for a Live server
  was never given back.
- Call of Duty 4's app: the campaign's entry no longer says Special Ops,
  which this game does not have.
- The launcher (all three games) no longer starts the game a second time
  when you quit the run that INSTALL & PLAY started.
- The repository's "MW3 validation" checks build and run again: the fakes
  of two unit tests had fallen behind the runtime (`kernel_xam_test` had no
  stand-in for the voice chat, the network trace and the lobby server;
  `gpu_command_processor_test`'s `Swap` had the old signature).

## [v0.1.4] - 2026-11-23

### Highlights
- **Bots in Modern Warfare 2's multiplayer.** Set them under Multiplayer →
  BOTS on the start screen (how many, up to 17, and how good), then host a
  System Link or private match. They join, pick a team and a class, fight,
  score, and leave to make room for real players. The pause menu changes
  their number in a match; Settings → Multiplayer has the same settings.
- **Their limits**: the maps have no path data for them, so they feel their
  way round walls and are easier to find on a small map. No grenades,
  killstreaks or objectives yet. The disc version only, which is what this
  app is. They join only the matches your device hosts.
- **Modern Warfare 3's bots run on the code Modern Warfare 2's now share.**
  How they fight and score, and the rule that a bot leaves to make room for
  a player, are unchanged.

The game package built for v0.1.0 to v0.1.3 still fits: nothing to build
again.

### Added
- **Bots in Modern Warfare 2's multiplayer.** The launcher's **Bots** entry
  and Settings → Multiplayer are in Modern Warfare 2's app as well: choose
  how many (up to 17) and how good, start a System Link or private match, and
  the bots join it, pick a team and a class, fight, score and leave to make
  room when a player joins. In a match the app's pause menu changes the
  number. On the PC: `MW2_BOTS`, `MW2_BOT_SKILL`, `MW2_BOT_TEAMS`. The disc
  version only, which is what the app is; `runtime/bots.cpp` plays both
  games' bots now, and Modern Warfare 2's addresses are in `runtime/title.h`
  with how each was found ([docs/multiplayer.md](docs/multiplayer.md#modern-warfare-2s-bots)).
  Modern Warfare 2's bots are handed a full load of ammunition when they have
  fired their last round; they would otherwise face their target for the rest
  of their lives.

### Changed
- Modern Warfare 2's multiplayer, disc version, diagnostics builds:
  `MW2_ENGINE_LOG` shows the title's other three prints as well (the server's
  reasons for refusing a connect among them).

## [v0.1.3] - 2026-11-23

### Highlights
- **Custom camos are remembered again.** Since v0.1.2 the choice was dropped
  at every start, so a pack's camouflage showed as plain Gold. Pick yours
  once more after updating.
- **Pack camos shine like Gold** instead of looking near black. The packs
  are unchanged: nothing to fetch or import again.
- **Modern Warfare 3's campaign**: Resume Game no longer stays black after
  the briefing when a mod is switched on.
- **Windows build**: it links again.

The game package built for v0.1.0 to v0.1.2 still fits: nothing to build
again.

### Fixed
- **Resume Game in the campaign no longer stops on a black screen when a mod
  is on.** With any mod turned on in the mods folder (a multiplayer-only one
  included), resuming a campaign save made without it played the briefing
  and then stayed black at 0 FPS; v0.1.2 does the same. The room set aside
  for the mods' scripts lay under the game's own, and a save holds every
  script's position by its distance from the start. The room now lies above
  them, so the game's scripts are where the save expects them. New Game and
  Mission Select were not affected.
- **A pack camouflage stays on the weapon after a restart.** In v0.1.2 a
  camouflage chosen from a pack (the project's own thirteen included) was
  drawn in the run it was chosen in and was plain Gold from the next start
  on, in Create a Class too. At sign-in the game's menus tidy every custom
  class, and on a phone that happened before the stats had loaded; the app
  took it for the player choosing no camouflage and forgot the choice.
  Choose the camouflage once more after updating. The log now says what the
  weapons wear whenever it changes, and why a choice was dropped.
- **Camo packs no longer look near black on a weapon.** A pack camouflage is
  drawn through Gold's image, whose alpha is Gold's gloss; a PC mod's maps
  are opaque, which the game read as a mirror's gloss, so Interstellar and
  Bubble Gum showed only pinpoints of light. A picture without alpha of its
  own is now drawn with Gold's gloss. The packs themselves are unchanged:
  nothing to fetch or import again.
- The Windows build links again (`platform::CoreCount` had no Windows
  definition).

## [v0.1.2] - 2026-11-22

### Highlights
- **Far fewer stutters, and none of the long ones.** Shaders compile in the
  background and what is compiled is saved as you play; a network thread
  that took a whole processor core in every multiplayer match now sleeps.
  A first Seatown match on an AYN Thor: 550 hitches to 91, the longest
  463 ms to 68.
- **Unlock all covers everything in Modern Warfare 3's multiplayer**: every
  strike package, fifteen custom classes, all camouflages (Settings,
  Multiplayer; on unless you switch it off). Your stats are not changed.
- **Bots are easy to find**: a Bots entry under Multiplayer on the start
  screen, a Multiplayer tab in Settings, and the pause menu changes their
  number in a match.
- **Camo packs**: every camouflage of every pack is an entry of its own
  below Gold, and nothing of the game's is replaced. Camo packs (Settings,
  Multiplayer) adds any PC pack from a .zip, .iwd or .iwi files, and
  fetches Solid Colours and Bubble Gum by Sloth, credited with his threads.
- **Animated camos**: a still camouflage can scroll, shimmer or cycle its
  hue.
- **Less texture memory** on Turnip: compressed textures stay compressed.

The game package built for v0.1.0 or v0.1.1 still fits: nothing to build
again.

### Changed
- **Unlock all covers the strike packages**: every Assault, Support and
  Specialist streak can be ticked and is given in a match (they needed the
  rank's unlock tokens: only each package's first three could be chosen).
  Also **fifteen custom classes** instead of five, and the **Marine and
  Winter camouflages**. As before nothing is written to the stats. Prestige
  Mode and its shop are left as earned. `MW2_TRACE_UNLOCKS=1` (diagnostics
  builds) logs what the title asks and would have answered.
- **The camo packs' credits list the pack the app carries** before the
  multiplayer has first copied it into the game folder.
- A camouflage's preview follows the focused row in the same frame.
- `pack.json` has no `permission` line; `camos/options.txt` holds the
  player's choices about packs.
- **The hosted camo packs are in the public repository's `camo-packs`
  release** (`yassinsolim/mw3-recomp`; `release` in `setup/camo-packs.json`):
  setup and the app's *Get the project's packs* fetch them from there, and
  the project's own pack links to that repository
  ([docs/android-releases.md](docs/android-releases.md#the-camo-packs-release)).

### Fixed
- **Far fewer stutters, and none of the long ones** (both games, most of all
  multiplayer on a Snapdragon with Turnip). On an AYN Thor a first Seatown
  match went from 550 late frames in four and a half minutes, the longest
  463 ms, to 91 and 68 ms; a second session from 436 and 1.3 s to 54 and
  81 ms. Modern Warfare 2's Afghan: 286 and 814 ms to 86 and 83 ms.
  - A network thread that never slept took a whole processor core in every
    multiplayer session, usually the one the renderer was held to.
  - Shaders new to a level are compiled on up to three threads and never on
    the renderer's; its surfaces appear over the first two or three seconds
    of a first visit instead of every frame waiting for one.
  - What is compiled is saved every ten seconds, when the game is paused and
    when its window goes, so a game swiped away or killed keeps it; a level
    played before is ready within a second of the start.
  - Turnip samples compressed textures itself (a quarter of the texture
    memory), and Modern Warfare 3's lighting volume is read in parts.
  - New switches: `MW2_COMPILE_THREADS`, `MW2_ONE_PIPELINE_CREATION`,
    `MW2_ADRENO_BC=sw` (docs/switches.md).

### Added
- **Bots are on the start screen** (Modern Warfare 3 multiplayer): a
  **Bots** entry under **Multiplayer** sets how many, how good and whether
  they all play against the players, and shows what is set. They were at the
  end of Settings' Graphics page, below Sound. Settings has a
  **Multiplayer** tab now (Bots, Unlocks, Matches, Match options), and the
  pause menu changes the number of bots in a match. Bots join the matches
  this device hosts: System Link, Create Game, or a private match.
- **Any PC camo pack, without clashes** (Modern Warfare 3 multiplayer). Every
  camouflage of every pack is an entry of its own below Gold, named with its
  pack (`SOLID - RED`, `INTERSTELLAR - SLOTH`): a PC mod's replacement of
  Gold or of one of the game's camouflages becomes a new camouflage, so the
  game's thirteen stay as they are and two packs made for the same slot are
  two entries. The list is no longer held to forty.
- **Adding a pack**: the app's Camo packs screen (Settings, Multiplayer) adds
  one from a `.zip`, `.iwd` or loose `.iwi` files and converts it on the
  phone, lists each pack with previews, author and link, and switches packs
  off; `setup -CamoPacks <folder>` (or `setup\camo-packs\`) converts zip, rar,
  7z, iwd and loose files in any layout. `tools/import_pack.py` works out
  what each image was made for by its name.
- **Packs by Sloth and jdhruv**, credited with their threads: Solid Colours
  and Bubble Gum are fetched by setup and the app; Interstellar, Exclusion
  Zone, Classic Camos and Diamond, which follow other Call of Duty games'
  camouflages or the game's own textures, are imported from the player's own
  download. Diamond's whole-weapon skins become one camouflage with a tile a
  weapon.
- **Animated camos**: a still camouflage can scroll, shimmer or cycle its
  hue (`"animation"` in pack.json), drawn by the port's renderer. *Animate
  Gold-type camos (Sloth's style)* gives every camouflage made for Gold the
  scrolling look of Sloth's Animated Camos Mod; *Animate* on a pack does it
  for that pack.

## [v0.1.1] - 2026-11-21

### Highlights
The game package built for v0.1.0 still fits: nothing to build again.

- **Faster on every Adreno.** Modern Warfare 3's Survival: 116 to 118
  frames a second on an AYN Thor at 120 Hz (it was 87), 59 to 60 on a
  Retroid Pocket Flip 2 (46). Modern Warfare 2: S.S.D.D.'s opening 100 to
  106 on the Thor, Team Player's flight 53 to 59.5 on the Flip 2.
- **The FPS cap follows the screen**: 120 on a 120 Hz panel, 60 on a 60 Hz
  one. A cap saved before is dropped once.
- **Adreno 6xx**: both games draw an 832x480 scene.
- **Modern Warfare 3 leaves the sun's shadows out above 60**; Sun shadows
  in Settings (Graphics) gives them back.
- **Shaders**: no freeze of seconds at a level's first visit while they
  compile, and the compiled ones are kept past 64 MB.
- **The start screen shows your game's own artwork**, from your disc.
- **Online**: the host of a match no longer freezes at its first frame,
  and Modern Warfare 2's Find Match lists its playlists.
- **Install & Play** starts the game on a slower phone too.
- **A clear message when the game code is missing**, and better crash logs
  to share.
- **No missing scenery** in Team Player.
- **Detail at distance** (Modern Warfare 2; Settings, Graphics): coarser
  models sooner.
- **Map vote** (Modern Warfare 3 multiplayer): the game modes the disc left
  unfinished are not offered.
- **Mali**: a G57 or newer meets every requirement on paper; a G52, G72 or
  G76 is refused.

### Changed
- **The FPS cap starts at the screen's own rate**: 120 on a 120 Hz panel (AYN Thor), 60 on a 60 Hz one. Modern Warfare 3 on an Adreno 6xx no longer starts at 30, since it now draws 56 to 58 under a cap of 60 there. A cap saved before this is dropped once, since the old defaults were saved as readily as a choice (a Thor was left at 60 and a Flip 2 at 30); one chosen from now on is kept.
- **Modern Warfare 3 holds those caps better.** On an Adreno 6xx it draws the 832x480 scene Modern Warfare 2 already had there (`MW2_SCENE` now works in Modern Warfare 3): Survival on the Flip 2 from 55.8 frames a second with 37% of them on time to 59.9 with 77%. Above 60 it leaves the sun's shadows out: Survival on the Thor from 106.0 with 37% on time to 118.2 with 87%, Black Tuesday from 114.9 to 118.4. **Sun shadows** in Settings (Graphics) gives them back, or takes them away anywhere ([docs/android.md](docs/android.md#adreno-7xx-snapdragon-8-gen-2-class)).
- **A first visit to a level no longer freezes for seconds** while its shaders compile: the renderer builds one overdue pipeline a frame, not hundreds in one. The longest frame of a first Survival match went from 7.0 s to 91 ms on the Flip 2 and from 5.8 s to 81 ms on the Thor; the first seven seconds run slowly instead.
- **A screen the system holds under the FPS limit** (the AYN Thor's display setting at 60 Hz) is drawn one frame a blank, not 125 a second to show 60, and the app says at the start of a run that the screen is set to 60 Hz ([docs/switches.md](docs/switches.md), `MW2_FPS_LIMIT`).
- **The launcher's corner credit is the same in both apps**: "Built on
  mw2-recompiled · mw2-android · XenonRecomp". Modern Warfare 3's named the
  runtime and Modern Warfare 2's one author; who wrote each is in the
  README's credits.
- **Modern Warfare 2's app has its own launcher emblem**
  (`android/app/src/mw2/res/drawable`): two stencil bars in a blue ring.
  Both apps drew the amber three-bar one and could only be told apart by
  name on one home screen.
- `MW2_TRACE_MATCH` also says where each player landed.
- **No draw is skipped for want of frame arena**
  ([docs/rendering.md](docs/rendering.md#a-frame-larger-than-its-slots-share)).
  Modern Warfare 2's Team Player skipped 34,000 draws in a flight of two
  minutes on the AYN Thor and 8,500 on the Retroid Pocket Flip 2
  (`draws skipped: frame arena full`): frames with the far buildings and the
  sky missing at the level's start, after a checkpoint loaded again and
  whenever a frame slot's kept vertex data had filled its share. A draw its
  slot's share has no room for is now made in the next slot, after a
  submission, and a slot keeps vertex data by blocks of guest memory that
  lie apart, uses their places again, copies written pages again one by one
  and lets the ranges it has not drawn from lately go first. The same flight,
  S.S.D.D. and Modern Warfare 3's Survival skip none on either device.
- **The arena as texels on every Adreno under Turnip**, not the 6xx alone
  (`MW2_VERTEX_TEXELS`, `MW2_PIXEL_TEXELS`,
  [docs/android.md](docs/android.md#adreno-7xx-snapdragon-8-gen-2-class)).
  On the AYN Thor's Adreno 740, both against neither: 7.4 ms of GPU a frame
  for 9.1 in S.S.D.D.'s opening, 10.4 for 13.2 at Team Player's heavy views,
  and Modern Warfare 3's Survival at 108 frames a second for 87 (8.5 ms for
  10.9), with the same picture.
- **A pixel shader on an Adreno 6xx reads its draw's record as texels**
  ([docs/shaders.md](docs/shaders.md#the-module-interface),
  `MW2_PIXEL_TEXELS=0|1`; the default there under Turnip, off elsewhere,
  where a module is the same bytes as before). A lit surface's pixel shader
  fetched 26 to 44 single dwords of the storage buffer a pixel, asked each
  texture its size and computed a reciprocal pair and an `exp2` for it. The
  record now holds one texel a texture with the slot's word, the fetch
  constant's LOD bias and exponent adjust and one over the image's size,
  and the alpha test's four words are one fetch. On the Retroid Pocket
  Flip 2, Modern Warfare 2's Team Player holds 59 to 60 frames a second at
  its heavy views for 48 to 51 (15.3 ms of GPU a frame for 18.5), and its
  flight is 59.5 with 87.9% of the frames on time for 56.6 and 69.3%, its
  first half 59 for 51; S.S.D.D., Terminal and Rust hold 59.9 to 60.0. The
  picture is the same. Modern Warfare 3 there: Survival with the limit at
  60 is 58.2 frames a second for 46.1 and Black Tuesday's opening 55.8 for
  46.3; at its limit of 30 it holds 30 with 6 to 7 ms less of GPU a frame.
- **Windows: the mouse is a mouse** ([docs/runtime.md](docs/runtime.md#the-mouse)).
  It turned the view by driving the right stick, through the title's
  response curve and turn acceleration: a thousand counts in a second
  turned 28 degrees where the PC game turns 110, and a slow hand hardly
  turned it at all. The counts are now an angle added to the view where the
  title works it out, in the disc's four executables: 0.022 degrees a count
  times `MW2_MOUSE_SENSITIVITY`, the title's Sensitivity option and a
  sight's zoom.
- **Windows: the mouse works the menus.** With a menu up the left button is
  A, the right one B and the wheel the d-pad. In Modern Warfare 3 the cursor
  is let go and points: what is under it has the focus and a click acts on
  it. In the world the wheel switches weapon.
- **Escape** opens the pause menu (Start) in the world and goes back (B) in
  a menu; it was the Back button. Tab and Backspace still are.
- **A vertex shader on an Adreno 6xx reads the frame arena as texels**
  ([docs/shaders.md](docs/shaders.md#the-module-interface),
  `MW2_VERTEX_TEXELS=0|1`; the default there under Turnip, off elsewhere,
  where a vertex shader's module is the same bytes as before). Turnip reads
  a storage buffer one dword a fetch on that chip, three instructions each,
  and a vertex's loads waited on each other four deep. A float constant is
  now one texel of a buffer view, the draw table's entry two texels that
  hold what the vertex loads next, and vertex data four dwords a texel.
  Modern Warfare 2's commonest vertex shader went from 207 instructions
  and 45 fetches a vertex to 99 and 11, the lit world's from 348 and 61 to
  204 and 16; what a vertex computes is the same and so is the picture. On
  the Retroid Pocket Flip 2, Team Player's flight is 56.4 frames a second
  with 69% of the frames on time for 53.0 and 55%, its heavy views 50 to
  53.5 for 44 to 46; S.S.D.D., Terminal and Rust hold 59.5 to 59.9. Modern
  Warfare 3 there holds its 30 either way with 1.5 to 2 ms less of GPU a
  frame (Survival 25.3 to 23.8 ms, Black Tuesday 25.1 to 23.1, Seatown with
  bots 20.0 to 18.3), and with the limit at 60 Survival is 46.4 frames a
  second for 42.3 and Black Tuesday 45.3 for 42.1; the picture is the same.
- **The Retroid Pocket Flip 2 at 60, measured again**
  ([docs/android.md](docs/android.md#modern-warfare-2-there-60-frames-a-second)):
  Turnip's autotune, `sysmem`, `nobin`, `nolrz` and `noearlypreamble`,
  TurnipZ 0.4.0, image compression by image class and a depth clear that
  keeps LRZ change nothing in Modern Warfare 2's Team Player; Turnip 24.1.0
  R18 and `gmem` are slower. No default changed. With vertex data in host
  byte order S.S.D.D. holds 59.8 frames a second for five minutes, Terminal
  59.5, Rust 59.4, and Team Player's flight 52.6: its opening is still 37
  to 50.
- **Mali, worked out without one** ([docs/android.md](docs/android.md#mali),
  [docs/TESTING-MALI.md](docs/TESTING-MALI.md)): `tools/check_device_report.py`
  walks the runtime's start-up checks against a phone's report from
  vulkan.gpuinfo.org, and `tools/malioc_shaders.py` compiles every translated
  shader with Arm's Mali Offline Compiler. A Mali-G57 or newer meets every
  requirement and its compiler takes every shader of both games; a Mali-G52,
  G72 or G76 has no descriptor indexing and is refused. A Mali is given a
  draw record a pixel (`MW2_PIXEL_RECORDS`) and its pixel constants as a
  uniform block; Turnip is not loaded where the chip is not an Adreno; the
  mirror-once address mode has its extension enabled; and the log's
  `device:` line names the chip, the driver and every fallback chosen.
- **Renderer, measured on the AYN Thor at 120 Hz with Modern Warfare 2**
  ([docs/ANDROID-PROGRESS.md](docs/ANDROID-PROGRESS.md), 2026-11-20): a
  segment of the frame that nothing was uploaded for goes on in the command
  buffer and rendering instance of the one before (`MW2_JOIN_SEGMENTS=0` is
  the old behaviour); a texture the title rewrites a few pages of is read
  again and staged in those pages only (`MW2_TEXTURE_PARTS=0`); an Adreno has
  a pixel shader's float constants as a uniform block (`MW2_PIXEL_UNIFORMS`);
  no fence status is asked for without a shadow of guest memory. S.S.D.D.
  flown for five minutes: 115.9 frames a second, 85% of them a display
  period apart; its opening 84.7 to 93.1.
- **Renderer: what a vertex loads** ([docs/shaders.md](docs/shaders.md)):
  a vertex program loads a word of its constant table once for each block
  of constants it reads instead of at every constant, its window transform
  as one vec4, one dword for a vertex fetch, and exchanges a dword's bytes
  in two steps. 66 loads from the arena a vertex became 27. On the AYN Thor
  Modern Warfare 2's S.S.D.D. opening went from 93.7 to 104.1 frames a
  second and Team Player's heaviest views from 65 to 71; the Retroid Pocket
  Flip 2 is not measured yet. `MW2_SHADER_STATS` counts the loads by kind.
- **Renderer: vertex data in host byte order**
  ([docs/rendering.md](docs/rendering.md#vertex-data-in-host-byte-order)):
  where there is no shadow of guest memory (Turnip) the renderer exchanges
  the bytes of vertex data as it copies it into the arena, as each fetch
  constant's endianness says, and the vertex shaders load a dword as it
  lies instead of exchanging it for every vertex. On the AYN Thor Modern
  Warfare 2's S.S.D.D. opening went from 103.3 to 105.9 frames a second,
  Team Player's heaviest views from 11.5 to 11.0 ms for the scene, and
  Modern Warfare 3's Survival from 87.3 to 91.7 frames a second; on the
  Retroid Pocket Flip 2 Team Player's views went from 17.0 to 15.8 ms and
  42.7 to 45.6 frames a second. The picture is the same. `MW2_HOST_ORDER=0`
  is the old behaviour; `translate-shader --host-order` builds that form of
  a shader. Vertex attributes in place of arena loads were measured with
  it and lost on both the Adreno 740 and the 650, so they are not here.
- **Adreno 6xx: Modern Warfare 2 starts at 60 frames a second**, without the
  sun's shadows and with an 832x480 scene under the 1280x720 frame
  (`Prefs.fpsLimit`, `MW2_SHADOWS`, `MW2_SCENE`). On a Retroid Pocket Flip 2
  S.S.D.D. ran at 43 frames a second with the cap at 60; it runs at 58 over
  five minutes, Terminal and Rust at 59, three frames in four and nine in ten
  on time ([docs/android.md](docs/android.md#adreno-6xx-snapdragon-865-class)).
  Modern Warfare 3 still starts at 30 there.
- **A pixel shader's float constants are a uniform block on a device without
  subgroup ballot in the fragment stage** (`shader::PixelConstants`,
  `bindings::kPixelConstants`, [docs/shaders.md](docs/shaders.md#the-module-interface)):
  there every pixel fetched each constant it read from the arena, some forty
  fetches a pixel, a quarter of the GPU's frame on an Adreno 650 (21.2 ms to
  15.4 on S.S.D.D.). Set 2 is bound again at a draw whose pixel constants
  differ from the last's, which ends the run of draws before it: one join in
  thirty. `MW2_PIXEL_UNIFORMS=0|1` says otherwise on any device.
- **A frame slot keeps the vertex data it copies where there is no shadow of
  guest memory** (Turnip: `renderer_arena.cpp`, `gpu::watch::TrackSteady`,
  [docs/rendering.md](docs/rendering.md#vertex-data-kept-without-the-shadow)):
  every draw copied its vertex windows there, half of the ring consumer's
  time on a Snapdragon 865, and Team Player's did not fit a slot's share of
  the arena, so its sky and far buildings were not drawn. `MW2_KEEP_VERTICES=0`
  copies as before. A phone of 7 GB and more has the 384 MB arena.
- **The driver's pipeline cache is written to its file when it has grown**,
  not after every five pipelines the warm-up found in it (`SaveCache`).
- **`MW2_SCENE=<w>x<h>`** (`runtime/render_size.cpp`): the 3D scene the title
  draws before it copies it into its frame, by itself, the frame and with it
  the HUD and the menus staying as they are. `MW2_RENDER` and it now reach
  the disc version of Modern Warfare 2 as well (`runtime/title.h`).

### Fixed
- **Setup on a phone without the game files yet** (`setup/setup.ps1`) says
  so about the camouflage packs of other authors, as it meant to. It said
  "could not copy the camouflage packs: adb.exe failed with exit code 1":
  the test for the game folder was a failed command when the folder was
  not there, which is every first install.
- **The Play card after Install & Play** says the game is installed and
  which version, not "Game Disc Detected ... Ready for one-click setup",
  which it kept from before the install.
- **A match no longer freezes on a write the runtime answers for ever**
  (`runtime/gpu/memory_watch.cpp`, [docs/rendering.md](docs/rendering.md#the-shadow-of-guest-memory)).
  A page of guest memory could be left marked as written while still
  read-only, when it was copied again between the two steps of making a range
  writable for the image pool's moves, or between the two steps of a write
  fault's answer. The next write to it faulted, was answered as handled, and
  faulted again: the title's render backend spun there and the picture
  stopped. Seen on the AYN Thor hosting a Find Game match of Modern Warfare 2
  with the Retroid Pocket Flip 2, at the match's first frame; the other
  player was dropped with "Server connection timed out".
- **Modern Warfare 2's Find Game has its playlists on a relay that has none
  for it** (`runtime/online/server.cpp`, [docs/relay.md](docs/relay.md)): the
  project's relay is started without a playlists file, and FIND MATCH listed
  nothing ("Maximum party size of 0"). A relay that says it has none now
  leaves each copy the list its release was built with, as Modern Warfare 3
  and Steam already had.
- **Install & Play starts the game on a slower phone**
  (`Prefs.gameDirectory`): the installer started the game before the game
  folder's setting was on disk, and the game's process, which reads the file,
  said "The game files are not installed" (Retroid Pocket Flip 2, first
  install).
- **Windows, the mouse**: `Alt+Tab` no longer opens the scoreboard (its Tab
  was taken as the pad's Back before the window lost the keyboard), and
  with the scoreboard up the mouse still turns the view and fires, the
  cursor staying hidden, as the controller does there. Found with real
  Windows input (`SendInput`) in Modern Warfare 3's multiplayer, window and
  fullscreen ([runtime.md](docs/runtime.md#the-mouse)).
- An imported Turnip asked to disassemble its shaders
  (`IR3_SHADER_DEBUG=disasm`) aborted the game at the first pipeline: the
  driver's file redirect had no `dev` folder for the `/dev/null` its
  disassembler opens.
- **A game package holds its own game's libraries only**
  ([docs/game-library.md](docs/game-library.md)): setup kept both games'
  libraries in one folder and packaged the folder, so a PC that had built
  both made a 98 MB Modern Warfare 2 package of what is 40 MB.
- **The driver's pipeline cache is bounded and no longer begun again**
  ([docs/rendering.md](docs/rendering.md#the-drivers-cache-in-several-files),
  `MW2_PIPELINE_CACHE_MB`): a cache file over 64 MB was not loaded, by this
  runtime's own limit and not the driver's, and every pipeline was compiled
  again (633 of them in 54 s of a 100 s run on an AYN Thor, one frame of
  2.9 s). On Android the cache is now several files under a budget of
  64 MB; the ones nothing is found in go, and the log and a report count
  the pipelines found and compiled. A second run of Modern Warfare 2's
  S.S.D.D. compiles 0 to 2 of 1,574, Modern Warfare 3's Survival 1 to 3 of
  513.
- **MW3 multiplayer: a vote does not offer the game modes the disc left
  unfinished** (`runtime/map_vote.cpp`): One Flag CTF, Arena, Global
  Thermonuclear War and the two that do not start were drawn with the
  others unless `MW2_MAP_VOTE_MODES` said which.
- **A run that is not started says why in the log**, not on the screen
  alone. The first report from a Mali phone was a `game.log` that ended
  after the surface's two lines: no crash, but the app showing "The game
  code is not on this device" after Install & Play, with nothing logged.
  The log now has `app: the run was not started: ...`, and Install & Play
  and the launcher's Multiplayer entry say the game code is missing instead
  of starting a run that cannot go.
- **A fault's report reaches the log before the process ends**
  (`runtime/crash.cpp`, `runtime/android/log.cpp`). On Android it is printed
  through a pipe another thread reads into `game.log`, and the process
  exited without waiting for that thread; `abort()` (a driver giving up, an
  uncaught exception) was not reported at all.

### Added
- **The start screen shows the game's own artwork** once the game files are
  installed (`DiscArt.kt`, `BackdropView.kt`): the backdrop the console's
  dashboard shows for the disc, `nxebg.jpg` in the disc's `nxeart` package,
  which the installer already copies. It is read from the player's own
  files on the phone and kept in the app's private folder: never in the
  APK, never in the repository. Without the game files the launcher keeps
  its haze, and the home-screen icon stays the project's emblem.
- `MW2_COUNT_PRIMITIVES=1`: at exit, the draws and triangles of a frame in
  play, by culling, pass and size of draw.
- `MW2_INPUT_SCRIPT` takes the mouse on Windows (`at<x>/<y>`, `click`,
  `turn<dx>/<dy>`), `MW2_TRACE_POINTER` lists what a menu offers the
  pointer, and `MW2_TRACE_MATCH` says how far down a player looks
  ([docs/switches.md](docs/switches.md)).
- `MW2_SHADER_IR=<dir>` (with `MW2_SHADER_STATS=1`): what the driver
  compiled each vertex shader to, a file each -- on Turnip the NIR and the
  ir3 assembly, binning variant apart.
- **Detail at distance** (Modern Warfare 2; Settings, Graphics;
  `MW2_LOD_BIAS`, [docs/rendering.md](docs/rendering.md#detail-at-distance)):
  models change to their coarser meshes at half or a quarter of the
  console's distances, and nothing disappears sooner. The console's by
  default. On the AYN Thor the opening of S.S.D.D. runs at 111 frames a
  second at half against 102.
- **A report from a phone says what it is and how the run ended**
  ([docs/android.md](docs/android.md#what-the-log-share-holds),
  [docs/TESTING-MALI.md](docs/TESTING-MALI.md)). The Log screen's Share
  opens with the app's version, the phone, its chip, memory, GPU and driver,
  and whether the game code package is there; then Android's own record of
  how the last runs ended (killed for memory, crashed, exited), with a
  native crash's signal and backtrace out of the system's tombstone.
  `game.log` has a `step:` line before each part of start-up, a fault's
  report names the last one and covers `abort()`, and
  `MW2_DEBUG_CRASH_AT=<step>` faults at one on purpose.

## [v0.1.0] - 2026-11-20

### Added
- **Modern Warfare 2 on Android: one app that updates itself**
  ([docs/MW2-ANDROID.md](docs/MW2-ANDROID.md), [README-MW2.md](README-MW2.md)):
  the campaign, Special Ops and the multiplayer are one app (`com.mw2.recomp`,
  the `mw2` flavour; `libmw2.so`, `libmw2mp.so`) built without the game's
  code, as Modern Warfare 3's is, and published from `yassinsolim/mw2-recomp`
  (`.github/workflows/android-release-mw2.yml`); the recompiled code is the
  package `com.mw2.recomp.game`, which `setup\setup.cmd -Game mw2` builds from
  the disc. The game's menu entries between the campaign and the multiplayer
  restart the run with the other library, and one copy of the game files
  serves both. Setup installs the published app, or builds it when there is
  no release yet, and copies the saves of the two apps of old. Title update 6
  still builds as an app for each title (the `campaign` and `multiplayer`
  flavours). `-DMW3_BOTH_TITLES` is now `-DMW2_BOTH_TITLES`, and
  `-Pmw3Suffix` `-PappSuffix`.
- **MW3 on Android: an app that updates itself** ([docs/game-library.md](docs/game-library.md),
  [docs/android-releases.md](docs/android-releases.md)): the app is built
  without the game's code and published from the public repository's
  releases; the recompiled code is a package of its own
  (`com.mw3.recomp.game`) that `setup\setup.cmd` builds from the disc and
  the app loads. The two are checked against each other when the game starts,
  and a game package built for another version is refused with what to do
  (`setup\setup.cmd -GameOnly`). The app looks for a newer release when it
  starts and from Check for updates, shows the notes and installs it over
  itself (the download used to finish and never install: its broadcast was
  not received).
- **Modern Warfare 2 on Android, again** ([docs/MW2-ANDROID.md](docs/MW2-ANDROID.md)):
  the campaign and multiplayer apps build from the disc's executables with
  `setup\setup.cmd -Game mw2`, carry the Turnip driver Modern Warfare 3's app
  carries and use it by default on Qualcomm phones (the phone's own driver
  left surfaces out for minutes while it compiled their pipelines), and each
  launcher finds the other app (it looked for a package name the apps never
  had). The disc's campaign has its player position (`runtime/title.h`), so
  recorded flights and `MW2_TRACE_VIEWPOS` work in it.
- **MW3 multiplayer: match options** (`runtime/match_options.cpp`; the app's
  "Match options"): Game Setup shows the Alternate Modes the disc hides (Gun
  Game, Infected, One in the Chamber, Juggernaut, Team Juggernaut, Drop Zone)
  and its two class menus; the host sets gravity, movement speed, jump
  height, unlimited sprint and fall damage for its matches (`MW2_MATCH_*`,
  `match ...` on the host's console), sent to every player; `MW2_CUT_MODE`
  starts three modes the disc left unfinished
  ([docs/MW3-MP-BRINGUP.md](docs/MW3-MP-BRINGUP.md#match-options)).
- **MW3 multiplayer: field of view** (`MW2_FOV`, the app's slider): lasts
  through every spawn, with the turn rate from the hip unchanged and a
  sight's following the wider view ([docs/gameplay.md](docs/gameplay.md#field-of-view)).
- **MW3 multiplayer: map vote and rotation** (`MW2_MAP_VOTE=1`,
  `MW2_MAP_ROTATION`, `MW2_MAP_VOTE_MODES`, `MW2_MAP_VOTE_SECONDS`,
  `runtime/map_vote.cpp`; the app's "Vote for the next map after my matches",
  off by default): a System Link or private match this copy hosts ends in a
  vote between three maps and game types, answered with the tactical, use or
  lethal button, and the winner loads with every player and bot still in the
  match instead of everyone being dropped to a menu
  ([docs/multiplayer.md](docs/multiplayer.md#the-next-map)).
- **MW3 multiplayer: camouflage packs** (`runtime/mw3_custom_camos.cpp`,
  `runtime/camo_packs.cpp`, `tools/import_pack.py`; `MW2_CUSTOM_CAMOS=0` turns
  it off): the camouflages of the packs in the game folder's `camos` are
  listed below Gold in Create a Class, each with its own name, preview and
  description, chosen per class and weapon and drawn on the weapon in a
  match. None of the game's camouflages is replaced and only Gold is written
  to the stats. The project's own pack of thirteen is drawn by
  `tools/camo_gen.py --pack` at set-up (new styles: nebula, neon grid, toxic,
  magma, glitch, aurora, frost) and never committed; a pack of somebody
  else's is fetched from its author's link by `setup/setup.ps1`
  (`setup/camo-packs.json`) or made from a PC mod by `tools/import_pack.py`,
  and credited in the game and under the app's Settings, Camo packs. One
  custom camouflage is drawn at a time on a device, and other players see
  Gold ([docs/textures.md](docs/textures.md#camouflage-packs)).
- **MW3: a mods folder** (`<game>/mods/<name>/`, turned on in `mods/mods.txt`;
  `runtime/mods.cpp`): a mod's `.gsc` scripts replace the fastfiles' own by
  path or add new ones, `scripts/` scripts run `main()` and `init()` as a
  level starts, and other files replace raw files. Scripts are compiled in
  the game by gsc-tool (xensik, GPL-3.0), since this build loads compiled
  scripts only. `MW2_SCRIPT_DUMP` writes the game's scripts as source,
  `MW2_TRACE_MODS` logs what the game asks for. The launcher's MODS installs
  and toggles a script mod. Host only; experimental
  ([docs/mods.md](docs/mods.md)).
- **MW3 on Android: one app for the whole game** (`com.mw3.recomp`): the
  campaign with Special Ops and the multiplayer are two native libraries in
  one APK (`libmw3.so`, `libmw3mp.so`; `-DMW3_BOTH_TITLES=ON`,
  `cmake/android.cmake`), with one copy of the game files. The launcher
  offers both; the game's own menu entries between the two restart the run
  with the other library (`HandOffActivity`). The separate multiplayer app is
  now only the two-players-on-one-device test copy (`-Instance 2`). Run on
  an AYN Thor: both launcher entries, and the hand-off in both directions
  ([docs/MW3-MP-BRINGUP.md](docs/MW3-MP-BRINGUP.md#one-app-two-libraries)).
- **GPUs without subgroup ballot in pixel shaders** (the Retroid Pocket
  Flip 2's Adreno 650 under Turnip) draw the game instead of running it with
  a black screen: there a pixel shader reads its own draw record and indexes
  its textures non-uniformly, the form before the waterfall. Devices with
  ballot keep the waterfall; the log names the form at start
  ([docs/shaders.md](docs/shaders.md)).
- **Adreno 6xx (Retroid Pocket Flip 2): a level no longer resets the
  device, and Modern Warfare 3 holds 30 frames a second there.** Turnip is
  started without image compression (`TU_DEBUG=noubwc`), which hard-reset
  the device as a level's world was first drawn; the FPS cap starts at 30
  and the sun's shadows off (`MW2_SHADOWS`), the two things that turn 25
  uneven frames a second into 30 even ones
  ([docs/android.md](docs/android.md#adreno-6xx-snapdragon-865-class)).
- **`MW2_FPS_LIMIT=30` is the console's pacing at half rate**: every frame
  on screen for two blanks of a 60 Hz display, instead of the title's
  limiter, whose 33 ms frames showed for one blank or three every second or
  so ([docs/switches.md](docs/switches.md)).
- **MW3 multiplayer: bots** (`MW2_BOTS=<n>`, `MW2_BOT_SKILL`, `MW2_BOT_TEAMS`,
  `runtime/bots.cpp`; the app's "Bots in my matches"): the host's server adds
  computer players through the test-client path the executable kept, they
  choose a team and a class through the stock menus, shoot at the enemies
  they see and walk towards the nearest one. Host only; a bot leaves when a
  player needs its slot. `bots <n>`, `bots +`, `bots -` on the host's console
  ([docs/switches.md](docs/switches.md)).
- **MW3 multiplayer: voice chat** (`MW2_VOICE=1`, `runtime/kernel/voice.cpp`;
  the app's "Voice chat", off by default): the headset the title's voice
  library asks XAM for, made of the microphone (SDL, or AAudio on Android)
  and the game's sound output. Push-to-talk by default (T, or the on-screen
  Talk button); the Android app asks for the microphone only when voice chat
  is turned on. Speech passes through the relay unencrypted. The earpiece is
  8 kHz, and a profile with no stored voice volume reads as 100, where it
  read as 0 and silenced every other player
  ([docs/multiplayer.md](docs/multiplayer.md#voice-chat)).
- **One-command Windows setup** (`setup/setup.cmd`, `setup/setup.ps1`): fetches
  pinned, hash-checked tools into `.toolchain/`, asks for the player's own disc
  image, checks its executables (`tools/check_mw3_xex.py`), recompiles them and
  builds the Android apps and/or the Windows game, then optionally installs
  them over adb; `-Check` reports prerequisites without changing anything.
  The README is rewritten for players (status, quick start, online play,
  credits, disclaimer); `THIRD_PARTY.md` lists every component's licence.
- **Skin tools** (`tools/iwi_match.py`, `tools/camo_gen.py`): match texture
  dumps to the user's own PC `.iwi` files and write the user's modded images
  under the dumps' keys; draw original procedural camos (carbon, voronoi,
  marble, digital, iridescent, plasma, animated variants)
  ([docs/textures.md](docs/textures.md#making-skins)).
- **MW3 multiplayer: unlock everything** (`MW2_UNLOCK_ALL=1`,
  `runtime/mw3_unlock_all.cpp`; the app's "Unlock all camos and items", on by
  default): the title's unlock checks answer yes, in the menus and where a
  match checks a spawning player's class, so a chosen camouflage is on the
  weapon in play; the stats are not changed
  ([docs/MW3-MP-BRINGUP.md](docs/MW3-MP-BRINGUP.md#everything-unlocked)).
- **Modern Warfare 3's multiplayer executable builds as a title of its own**
  (`MW2_TITLE=mw3mp`, `config/MW3MP.toml`, `runtime/title.h`, the `mw3mp`
  Android flavour, `com.mw3.recomp.mp`): recompiled, linked and packaged, not
  yet run, and without a network
  ([docs/MW3-MP-BRINGUP.md](docs/MW3-MP-BRINGUP.md)). The recompiler patch
  gained the nine VMX halfword instructions that executable uses.
- **MW3 multiplayer network hardening** (`runtime/title.h`, the fix files of
  [docs/security.md](docs/security.md#modern-warfare-3-multiplayer)): MW2's
  multiplayer fixes located in `iw5mp_ship.exe` and wired, three shown absent
  in IW5, and two IW5-only fixes (`runtime/partystate_fragment_index.cpp`, the
  snapshot glass state in `runtime/glass_piece_count.cpp`). Compiled, not yet
  run; the title's network stays off.
- **Texture replacement (skins)** (`runtime/gpu/texture_replace.cpp`,
  `runtime/png.cpp`, `runtime/gpu/vulkan/texture_cache.cpp`): a PNG or PNM
  named by a texture's content key, in `replace/` in the game folder or
  `MW2_TEXTURE_REPLACE=<dir>`, is uploaded in that texture's place.
  `MW2_DUMP_TEXTURES=<dir>` now works in every build and names its files by
  that key, as PNG ([docs/textures.md](docs/textures.md#texture-replacement-skins)).

### Fixed
- **Walls no longer stay undrawn on a first visit** (`runtime/gpu/vulkan/renderer_pipelines.cpp`,
  `PipelineWhenReady`): with pipelines compiled in the background
  (`MW2_ASYNC_PIPELINES`, the Android app's default) a draw was skipped for as
  long as its pipeline took to reach the front of the worker's queue, and the
  phones' drivers are given one creation at a time. On a Retroid Pocket Flip 2
  (Adreno 650) with empty caches a first Seatown match skipped 298,275 draws
  and left walls, ground and props out for up to 288 frames, ten seconds of
  seeing through them. A draw now waits 20 frames at most, and then the
  consumer builds its pipeline itself: the same match skips 37,790 draws, none
  for longer than 20 frames, at the cost of one long frame as a place is first
  seen (4.4 s at the first spawn there). With the caches a run leaves behind
  nothing is built at a draw and the match holds 30.0 frames a second.
- **The Windows build holds the mouse** (`runtime/gpu/vulkan/presenter.cpp`,
  `runtime/kernel/input.cpp`): the cursor used to walk out of the window as
  the player looked round, and stop turning the view at the screen's edge.
  The window now takes the mouse in SDL's relative mode while it has the
  keyboard; `Alt+Tab` or `F2` lets it go. Mouse look is a turn of so many
  degrees a count (`MW2_MOUSE_SENSITIVITY`) whatever the frame rate, and a
  slow hand is no longer lost in the stick's dead zone
  ([docs/runtime.md](docs/runtime.md#input)).

### Changed
- **Consecutive draws that change no state are one hardware draw**
  (`runtime/gpu/vulkan/renderer_draw.cpp`, `renderer_arena.cpp`,
  `shader_translator.cpp`): the GPU's cost on Adreno is per hardware draw, and
  an entry of a `vkCmdDrawMultiIndexedEXT` was one. A run of indexed draws is
  now one `vkCmdDrawIndexed` over 32-bit indices that name each draw's entry in
  a draw table, through which a vertex finds its draw's record
  ([docs/rendering.md](docs/rendering.md#the-recorder-thread)). The renderer
  now needs non-uniform indexing of sampled images as well as subgroup ballot
  in pixel shaders. `MW2_NO_MERGE=1` makes every draw a hardware draw of its
  own. Cached shaders of earlier builds are not reused.
- **A pixel shader runs once for each draw its subgroup holds**
  (`shader_translator.cpp`, [docs/shaders.md](docs/shaders.md#the-module-interface)):
  merged draws had made the record, and with it every constant's address and
  texture index, a value per pixel, which nearly doubled the pixel work of a
  frame on Adreno. The program is now the body of a loop that takes one
  record a pass, so they are one value for the subgroup again.

## [v0.0.2-alpha] - 2026-10-18

### Highlights
- **Release tags with a suffix are now read.** `v0.0.2-alpha` was a tag the
  launcher's update check could not parse at all, so it answered "its
  description is not one" and no player was ever offered it — as every
  `v0.1.0-alpha.N` release before this one went unoffered.
- The apk says which release it is, instead of "1.0".
- Faster software decoding of block-compressed textures on Mali and Adreno
  (BC2 10.1 → 4.7 ms per 2048x2048 decode).

### Added
- **`launcher/version.h`**: release tags compared as semantic versioning orders
  them — `0.0.2-alpha < 0.0.2-beta < 0.0.2 < 0.0.3-alpha`, with `alpha.10` after
  `alpha.9` and not before it, and a tag that is not a version refused rather
  than ordered somewhere. `update::Look` uses it (`launcher/update.cpp`).
- **`tests/version_test.cpp`** (`ctest` name `version`): the order above, the
  project's own published tags, and the shapes that are not versions.
- **`tools/bc_bench.cpp`**, built as `bc-bench`: how long one 2048x2048
  software BC decode takes per format. The figures quoted in
  `runtime/gpu/vulkan/bc_decoder.cpp` come from it.
- **`MW2_VERSION_NAME`** (and `MW2_VERSION_CODE`) in `android/app/build.gradle.kts`:
  the release the apk was built from, taken from the tag by `build-apk.yml`.

### Changed
- **BC decoder, row at a time** (`runtime/gpu/vulkan/bc_decoder.cpp`): BC2, BC3
  and BC5 walked all sixteen pixels of a block with a computed x, y and shift;
  they now take a row from a word already loaded, with the block's masked
  colours and lifted alphas made once. On a 2048x2048 decode (best of 12,
  `bc-bench`): BC2 10.1 → 4.7 ms, BC3 7.1 → 6.4 ms, BC5 6.7 → 6.4 ms, BC1
  unchanged at 3.8 ms. The output is byte for byte what it was —
  `tests/bc_decoder_test.cpp` compares it against a decoder written from the
  formats themselves.
- **`versionCode` 15 → 16**, so Android installs this over v0.0.2.
- **`.github/workflows/release.yml`**: a tag that is not a version now fails the
  run before anything is published — a release tag the launcher cannot read is
  a release nobody is offered — and a tag with a suffix after its version is
  drafted as a pre-release, which is what keeps GitHub's "latest release" (the
  one the launcher asks for) on a version everyone can install.
- **`docs/building.md`**: the list of harnesses and `ctest`'s checks, which said
  three targets where there were four and now are five.

### Fixed
- **A build with no release tag no longer compares itself against the newest
  release.** The empty version parsed as no numbers, which every version sorts
  above, so an unreleased build was offered an update it should not have been
  (`update.h` says such a build does not update; now it does not).

### Notes
- GitHub's "latest release" — the endpoint the launcher reads — is never a
  pre-release, so publishing `v0.0.2-alpha` as a pre-release reaches players
  through the releases page and the apk, not through the in-launcher updater.
  That is the intended behaviour for an alpha; a pre-release build being
  *offered* pre-releases would need the list endpoint instead.

---

## [v0.0.2] - 2026-10-13

### Highlights
- Comprehensive fixes for Qualcomm Snapdragon (Adreno) chips.
- Compatibility floor lowered to **Vulkan 1.0**.
- ARM64 CPU thread affinity for Prime (Cortex-X) cores.
- TBDR mobile tile rendering optimizations.
- Virtual Filesystem (VFS) mod directory overlay (`mods/`).
- Ingestion security hardening for disc extraction and archives.

### Added
- **ARM64 CPU Affinity**: Pinned main game loop to the Prime Core (Cortex-X), command recorder to Performance Cores, and background worker to Efficiency Cores via Bionic `sched_setaffinity` (`runtime/platform.cpp`).
- **Mod Directory Overlay**: Added support for offline Bot Warfare GSC mods and loose assets located in `MW2_MOD_DIR` or `<GameRoot>/mods/` (`runtime/kernel/files.cpp`).
- **Pillar Architecture Documentation**: Created technical specifications for CPU affinity, Vulkan mobile pipeline, memory budgeting, and bots/netcode in `docs/pillars/`.
- **In-Game FOV Control**: Merged upstream FOV slider support and camera adjustments.

### Fixed
- **Snapdragon / Adreno BC Texture Bug**:
  - Automatically routes BC1–BC5 textures through SIMD software decoding on Qualcomm GPUs (`vendorID == 0x5143`) to avoid hardware 1-bit alpha sampling defects.
  - Representation-safe texture uploads and restaging in `runtime/gpu/vulkan/texture_cache.cpp`: decompression failures are explicitly caught and reported, preventing black terrain, flashing vegetation, and black skybox artifacts.
- **Vulkan 1.0 Support**:
  - Manifest hardware requirement lowered to `0x400000` (`android/app/src/main/AndroidManifest.xml`).
  - Dynamic capability detection and fallback to classic Vulkan 1.0 render passes and negative viewport extensions.
- **TBDR Mobile RenderPass Optimization**:
  - Configured `VK_ATTACHMENT_STORE_OP_DONT_CARE` on stencil and depth targets in `runtime/gpu/vulkan/renderer_targets.cpp`, eliminating tile memory spilling.
- **Archive Extraction Hardening**:
  - Fixed order-of-operations bug in `tools/fetch_asset.py` where temporary file was deleted before reading header bytes.
  - Implemented zip-bomb bounds (50,000 entries and 15 GiB limit).
- **XDVDFS Disc Extraction Hardening**:
  - Added sector bounds validation against total image size (`tools/xdvdfs.py`).
  - Added directory cycle detection and recursion depth limits.
  - Enforced destination path containment using `os.path.realpath` to prevent path traversal.
  - Added truncated read validation.
- **CI & Release Determinism**:
  - Made manual APK builds artifact-only by default and enforced explicit release tag validation (`.github/workflows/build-apk.yml`).

---

## [v0.0.1] - 2026-10-10

### Added
- Initial release of the native Modern Warfare 2 recompilation port for Android ARM64 (`com.mw2.recomp.sp`).
- XenonRecomp static PowerPC recompiler generating 64-bit ARM machine code (`libmw2.so`).
- Vulkan renderer backend supporting mobile TBDR architectures.
- Low-latency AAudio native sound sink at 48 kHz stereo.
- Integrated Android launcher with on-screen touch controls, gamepad support, and XDVDFS ISO installer.
- Custom GPU driver installer (`libadrenotools`) in `DriverStore.kt`.
