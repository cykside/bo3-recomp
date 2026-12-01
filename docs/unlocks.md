# Everything unlocked

Every game starts with everything it locks behind rank or progress unlocked, so
that a player can simply play: weapons, attachments, perks, streaks, equipment,
camouflages, titles, emblems and custom classes in the multiplayer, and the
missions and co-operative modes a campaign opens with progress.

## The switch

One switch for every title, `MW2_UNLOCK_ALL`, **on unless it is set to `0`**
(`runtime/unlock_switch.h`): unset and empty are on.

| where | how |
|---|---|
| Android | Settings, the last tab (MULTIPLAYER, or UNLOCKS in a game without bots): **Unlock everything**, on by default. The app writes `1` or `0` for every run of every title (`UnlockSwitch.kt`, `UnlockSwitchTest.kt`) |
| Windows | the setup writes `MW2_UNLOCK_ALL=1` into `.env` beside the game; set it to `0` there. Modern Warfare 2's launcher has EVERYTHING UNLOCKED on its PROFILES screen |
| anywhere | the environment, as every switch ([switches.md](switches.md)) |

It takes effect the next time the game starts.

## The rules

- Nothing a player earned is lowered or lost.
- Where a title's answer can be replaced in memory, nothing is written to the
  stats or the profile at all, and `0` shows what was earned again. Where a
  title has to be given stats, a copy of the file is kept beside it first
  (`<file>.pre-unlock`) and `0` restores it. Each section says which.
- No disc data is changed and no game file is shipped: the title's own checks,
  stats, dvars and tables are used at run time.
- `MW2_TRACE_UNLOCKS=1` (diagnostics builds) logs every question a title asks
  and its own answer, each once: how a padlock that is still there is traced to
  the check behind it.

## Modern Warfare 3

**Multiplayer** (`runtime/mw3_unlock_all.cpp`, `runtime/unlock_rows.cpp`; in
memory, nothing written). Every row of `mp/unlocktable.csv` and every title,
emblem and profile item reads as unlocked; the menus read every weapon at the
highest level of `mp/weaponRankTable.csv` (attachments, proficiencies, reticles
and camouflages, Marine and Winter too), every strike package streak as bought
and fifteen custom classes; the script's check of a spawning player's class is
answered the same. [MW3-MP-BRINGUP.md](MW3-MP-BRINGUP.md#everything-unlocked)
has the functions. The title's own books keep its own answers: the walks of
the table that mark items as new and hand out the titles and emblems a rank or
a challenge gave (`T_Unlock_InitRows` to `T_Unlock_GrantIcon` in
`runtime/title.h`) are not told "unlocked", so the stats hold what was earned
and a title earned while the switch is on is still recorded. Prestige Mode and
its shop are left as earned.

Seen on Windows, fresh profiles (30 November 2026):

- The switch unset, System Link: rank 1 with 0 XP shown, fifteen classes, a
  Barrett .50cal with every proficiency and attachment and Gold chosen; a
  Team Deathmatch on Seatown started and the player spawned with that gold
  Barrett (the log's "a spawning player's class is checked against weapon
  level 40").
- `0`, the same build and map: Create a Class has its padlock at rank 1, the
  match's class list offers the ready-made classes only, and the match plays.
- Two copies through the public relay, the switch unset on both: an invited
  private match on Seatown, both players on the scoreboard, the host with
  the gold Barrett.

A first map load on a build with no pipeline cache stops the picture for ten
to forty seconds while the renderer builds pipelines; it does so with the
switch at `0` too (the same stalls in both logs), so it is not the unlocks'.
An invited copy that stalls so while its map loads is dropped by the host
("Server Disconnected"); it joins once its cache has the map.

A profile with progress (rank 15, 47,500 XP: given once by the title's own
rank script in a match with the switch at `0`): with the switch on the
menus show rank 15 and 47,500 XP, every assault rifle can be chosen and a
match was played; then `0` again: rank 15 and 47,500 XP, the rifles above
the rank locked again, and the stats file holds 47,500.

**Not seen**: the Callsign menus, Android.

**Campaign and Special Ops** (`runtime/campaign_unlock_all.cpp`,
`runtime/unlock_rows.cpp`; in memory, nothing written).

- The title's own level unlock cheat, the dvar `mis_cheat`, is set as soon as
  the title registers it: it has no flags, so it is in no profile.
- Special Ops opens its Survival maps by rank, which the menus work out from
  `getPlayerData("experience")`: that read is raised to the experience the
  highest rank of `sp/rankTable.csv` starts at. The menus therefore show
  level 50; the stats keep the real experience.
- Rows of `sp/unlocktable.csv` and the profile's title and emblem bits read as
  unlocked, with the title's books kept honest as in the multiplayer.
- The script reads the rank too: a Survival match works out what its
  armouries sell from `getPlayerData("experience")`, and writes the
  experience back as the match earns it. That read is raised the same way,
  what it was raised by is remembered for the player, and a
  `setPlayerData("experience", n)` has it taken off again before it reaches
  the stats: they get what the player had plus what the match earned
  (`T_Rank_Scr_GetPlayerData` to `T_Rank_ScrVm` in `runtime/title.h`).

Seen on Windows, a fresh profile (30 November 2026): the campaign's Mission
Select lists Act I to III and Act III's four missions; Special Ops' Missions
lists all sixteen (two greyed: they need a second player) and Survival all
sixteen maps at "Your Level: 50". Resistance played three times with the
switch on (the log's "the script reads the experience as 2065400, the
highest rank's; the stats say 0 and keep it"), then the same profile with
`0`: Mission Select greyed out, twelve Survival maps CLASSIFIED, "Your
Level: 1", and the trace's `getPlayerData(experience): the stats say 0`. So
the raised number was not saved.

A Survival match on Resistance with the switch on (a test script kept the
player alive and ended the enemies): the Weapon Armory open after wave 1,
"Lv. 50", every class of weapon listed and an M60E4 bought; the Equipment
Armory after wave 3 and the Air Support Armory after wave 5, every item with
a price and none locked. The script wrote the experience 132 times as
2,065,400 plus what was earned; the stats got the earned part each time
(the log's "the script writes the experience 2081025; the stats get 35351").
The stats file afterwards holds 35,351 and neither raised number, and with
`0` the menu reads "Your Level: 5", twelve maps CLASSIFIED. The pause menu
of a match with the switch on shows the raised rank (General, level 50).

**Not seen**: a profile that already had a rank; Special Ops over the
relay; Android.

## Modern Warfare 2

**Campaign and Special Ops** (`runtime/campaign_unlock_all.cpp`; in memory,
nothing written). The title's own level unlock cheat, `mis_cheat`, as above.
The menus show CHEAT ENABLED.

Seen on Windows, a fresh profile (the disc version): Mission Select lists
Act I to III and the Museum, Endgame (`af_chase`) started from it, and Special
Ops lists Alpha to Echo with 0 of 69 stars and opens Echo's missions. With `0`
the same profile shows Act II and III greyed out, no Museum and padlocks on
Bravo to Echo. The profile kept `highestMission` 0 and 0 stars throughout
(the trace's `getProfileData` lines), and the STATS screen shows 0/69.

**Multiplayer** (`runtime/unlock_rows.cpp`; in memory, nothing written; the
disc version, which is the one the apps carry). Every row of
`mp/unlocktable.csv` reads as unlocked to the menu's and the script's
`isItemUnlocked`, with the title's books kept honest (`T_Unlock_InitRows`,
`T_Unlock_MarkNew`, `T_Unlock_GrantCards`).

Seen on Windows (30 November 2026), the disc version:

- A fresh profile, rank 1 (Private, 0 XP shown): Create a Class is open (the
  title's own answer for its row, `cac,feature,3`, is 0 in the trace), the
  AK-47 (rank 70) with a Red Dot Sight and the Fall camouflage is the first
  custom class, and a private Team Deathmatch on Afghan spawns the player
  with it.
- `0`, a fresh profile: Create a Class has its padlock, and a System Link
  match on Afghan plays with the ready-made classes.
- Two copies through the public relay, the switch unset on both: an invited
  private match on Afghan, both players on the scoreboard, the host with
  that AK-47. The invited copy has to have the map's pipelines in its cache
  (as in Modern Warfare 3 above): without, it was dropped three times while
  its picture stood still.
- A profile that has played (two matches against bots with `0`: one win,
  eight minutes, still rank 1 with 0 XP): after a session with the switch on
  under Xbox LIVE, the stats file of its System Link account is the same
  byte for byte. Xbox LIVE keeps its own file beside it.

- A profile with progress (350 XP: two kills in a match counted as ranked,
  the switch at `0`): on, 350 XP shown, Create a Class open, an AK-47 chosen
  and spawned with; `0` again: 350 XP, Create a Class locked again, the
  stats file holds 350.

**Not seen**: a profile with a rank above the first or challenges earned;
the Callsign menus, the killstreaks' list, the title update 6 build (it has
no addresses and is in no app), Android.

## Call of Duty 4: Modern Warfare

`runtime/iw3_unlock_all.cpp`, rules in `runtime/iw3_unlocks.h`, checked by
`tests/iw3_unlocks_test.cpp`. **An overlay that is never saved**: there is no
backup file because nothing of the player's is rewritten.

The title has no unlock check in code. A menu shows, greys or locks an item
by an expression of the menu file, and the server's script takes a class as
the client's stats have it without asking whether its weapon is unlocked
(`maps/mp/gametypes/_class.gsc`). So the answers are given where a menu's
expression is run and nowhere else; the rank script, the stats' upload and
the save read what the player earned.

| | what a menu reads with the switch on |
|---|---|
| Multiplayer, `stat( n )` and `statRangeAnyBitsSet` | a weapon (3000 to 3149): itself, every attachment and every camouflage, gold included (the low sixteen bits); a perk or piece of equipment (150 to 199) and a feature (257 to 264: Create a Class, the Demolitions and Sniper classes, the challenges, the clan tag, the game modes a rank opens): 1 where the player has 0 |
| Campaign, `dvarInt` / `dvarBool` | `mis_01` at least 20 (every mission of Mission Select, Arcade Mode, the Cheats entry of a mission's Options), `cheat_points` at least 30 (every cheat) |

- **What is the player's own stays**: the rank, the experience, the prestige,
  the challenges, and the classes he makes. A class made with the switch on
  is saved as any class is and still spawns with the switch off, as the
  title has it for a class whose weapon it does not check.
- **One write is dropped.** A menu takes the "new" mark off what it shows by
  writing the stat without its "new" bit and then 1; over the 0 of an item
  that is in truth locked that 1 would keep it unlocked for good (seen:
  Create a Class stayed open with the switch off). The 1 that follows a 0
  written over an item the player has is his own and goes through (seen
  before that rule: a newly earned perk, 2, was left 0). The stats' first
  values (`mp/stats_init.cfg`) and what the server sends (the rank script's
  `setStat`) are not touched.
- **Off** (`MW2_UNLOCK_ALL=0`): the menus read the stats and the profile as
  they are, at the next start.
- **Offline** nothing is locked to begin with: System Link and Split Screen
  offer the title's ten ready-made classes and no Create a Class. Create a
  Class is Xbox LIVE's (Find Match and Private Match), which needs a relay.
- **Other players** see a class like any other; a host without the switch
  gives the same weapons, since no script checks them.

Seen on Windows, fresh profiles, rank 1 (`private-captures\unlocks\`):
Create a Class open and a class of an AK-47 with a Red Dot Sight and the
Golden camouflage, the M14 (rank 46) and every perk selectable; a private
match and a Find Match between two copies through the public relay, each
with such a class, both on both scoreboards (run again on 30 November with
the dropped write narrowed: the ten starting perks are written, and the
stats file differs from an untouched fresh one in the class and the time
played alone). A profile with progress (rank 25, Create a Class, one perk
and one weapon newly unlocked, set with the title's `statset`): with the
switch on the rank and the marks are as they were, the perk shown reads 1
as the title leaves it, a G3 (locked) goes into the class; off, the rank
and the class are kept, the G3 is locked in the list again and the stats
are the same but for a counter. Campaign: Arcade Mode and Mission Select's
acts open, "All In" played in Arcade Mode, the Cheats menu with all eight
and Infinite Ammo enabled; off, Arcade Mode greyed again. **Not run**:
Android.

## Call of Duty: World at War

The same file and the same overlay, never saved, no backup. Campaign and
co-op (`waw`): `mis_01` reads at least 15 in the menus (Mission Select's
fifteen missions), `mis_01_unlock` reads 0 where the menus' own code asks it
(Nazi Zombies in Mission Select and in the co-op lobby's Game Mode, "Locked"
before), and `cheat_items_set1` reads with all thirteen Death Card bits
(the Game Rules of a private or System Link co-op lobby). The script asks
by its own `GetDvarInt` and is not answered, so finishing the campaign
still counts as it did. Multiplayer (`wawmp`) and the co-op lobbies' stats:
the rules of Call of Duty 4's multiplayer, the stat numbers being the same.

Seen on Windows, a fresh profile: Mission Select lists the fifteen missions
and Nacht der Untoten, which starts from there (500 points); the split-screen
lobby's Game Mode offers Nazi Zombies; off, Mission Select has Semper Fi
alone again. Co-op under Xbox LIVE, Private Match, Settings: Mission Select
lists the co-op missions and Game Rules the thirteen Death Cards, each of
which can be enabled (a System Link lobby's Game Rules have no Death Cards).

Multiplayer, a fresh profile at level 1: Create a Class open ("Unlocked at
level 4" with the switch off), every weapon, attachment and perk of the four
lists selectable (the title has no camouflages); a PPSh-41 with a Round Drum
and the M2 Flamethrower spawned in a private match; two copies met in a Find
Match Team Deathmatch through the public relay, one with a Browning M1919
with a Bipod, both on both scoreboards, the match played to its After Action
Report. A profile with progress (level 16, Create a Class, the PPSh-41 and
the flamethrower newly unlocked, set with `statset`): on, the level and the
player's own "new" marks are as they were and a Type 100 with a Suppressor
goes into the class; off, the level and the class are kept, the Type 100
and the MP40 are locked again and the perks not earned too.

The class slots 6 to 10 are the prestige's ("Unlocked at the 7th level of
Prestige"): a menu's statement that only compares the prestige with a
number reads the tenth, and the match's script, which loads those five
slots only when `getstat( 2326 )` is not 0, reads 1 at that one call. The
rank's icon, Prestige Mode's entry and the rank script read the player's.
Seen on a fresh profile: Custom 6 to 10 open, a PPSh-41 put into Custom 10
and spawned with in a private match; the stats' prestige still 0.
**Not run**: a co-op match with a Death Card enabled (the Xbox LIVE private
lobby wants two players, who join by invitation), Android.

## Advanced Warfare

Multiplayer and Exo Survival, the disc executable and title update 17
(`runtime/aw_unlock_all.cpp`, rules in `runtime/aw_unlock_items.h`, on the
branch `unlock-aw`). The answers are given in memory and the stats are not
rewritten. Turning the switch off: the title empties class slots that hold
unearned items, so the runtime keeps two sets of custom classes
(`saves/online/user/<xuid>/mpdata+classes`), one per setting, and puts back
the set of the setting chosen; the Operator's gear is not kept apart.

- Every row of `mp/unlocktable.csv` reads as unlocked: weapons, attachments,
  perks, Exo abilities, launchers, scorestreaks, wildcards, titles and icons;
  ranks and challenges untouched.
- Supply drop items: the inventory is filled with one of every weapon variant
  and piece of character gear (734 items on the disc, 1,163 with the update);
  they show in the Armory, in Create a Class and in Operator, Customization.
  Double XP and the supply drop roll are left out.
- Exo Survival: tiers 2 to 4 are open with no waves played; the player's own
  waves and times are shown.
- Seen on Windows, relay, a rank 1 profile, the disc build: the MK14 (level
  42) variant "Hardtip" chosen and carried in a private match; Riot started in
  Exo Survival; with `0`, "unlocked at level 42" and "Complete 50 more
  round(s) in Tier 1 maps".
- Camouflages: all 32 of the title update's Personalize screen are open; the
  disc build has no camouflage screen of its own.
- Not done: two copies in one match, phones. Exo Zombies' maps are gated by
  owning the map packs, not by progress. The disc's Armory shows 84 items by
  its own menu (the update shows all).

## Black Ops III

`runtime/bo3_unlock_all.cpp` (branch `unlock-treyarch`). Multiplayer and
Zombies: the title's one "is everything unlocked" answer (what it uses in
Local play, where all was already open) is answered yes under Play Online
too. Two checks ask nothing of it and are answered "not locked" by
themselves: a calling card's (prestige, challenge, rank) and a weapon's
optic and attachment slots (the weapon's level; the Zombies Weapon Kits draw
their padlocks from it). Overlay only: stats and loadouts in the DemonWare
stand-in are written by the title as always and never by the switch, so
there is no backup; `0` with the same profile shows the padlocks and the
token price again, tokens and rank unchanged. A class made with the switch
on keeps its items when it is turned off; the title's own check then decides
what a match gives.

Calling Cards did not open under Play Online with the switch on or off (its
tile turned for ever): the title asks the lobby for the player's public
profile first and waits for one or for "none is kept"; the stand-in said
"no results". It says "none is kept" now (`runtime/online/demonware.cpp`,
`tests/demonware_test.cpp` as `demonware-bo3`), and the title writes its own.

Seen on Windows at rank 1 with 1 unlock token:

- Multiplayer: every weapon to the M8A7, every optic and attachment on a
  level 1 weapon, all 18 camouflages including Gold, Diamond and Dark Matter
  (applied), every scorestreak. Two copies through the relay in one Team
  Deathmatch on Combine, each spawned with its own unlocked class: an M8A7
  (rank 46) on one and a Sheiva (rank 37) on the other.
- Calling Cards: the four tabs open with no padlock (Multiplayer's 252
  cards, Masters' 24); Victories Master ("Complete 100% of Game Victories")
  chosen and shown as the player's card.
- Zombies (Play Online): all fifteen Classic GobbleGums selectable in
  Customize GobbleGum Pack (Alchemical Antithesis put in the pack), and
  Weapon Kits lists every weapon with its camouflages; a level 1 Vesper's
  and Sheiva's optic and attachment slots open (an optic and an attachment
  put on each, Red Hex on the Sheiva). Two copies met by Join Public Game
  and played Shadows of Evil with those; a solo game as well.
- `0` with the same profile: padlocks and prices again; Calling Cards opens
  with padlocks on the Masters' cards (0%), and the class made with the
  switch on still shows its Dark Matter M8A7.

**Not unlocked / not seen**: Mega GobbleGums are counts bought with Liquid
Divinium, not locks, and none are given; Barracks ("Requires Level 7": Combat
Record, Leaderboards, Prestige) is left as earned; in the Zombies matches
the copies, driven by a script, were down within the first round, so
neither a GobbleGum was taken from a machine nor a kitted weapon bought off
a wall; Android.

## Call of Duty: Black Ops

`runtime/bo1_unlock_all.cpp` (branch `unlock-treyarch`). Overlay only:
nothing is written to the stats, so there is no backup file; rank, COD
Points and purchases stay the player's, and `0` shows the padlocks again.

Multiplayer: under Xbox LIVE (Play Online through the relay) the title's own
four dvars `allItemsUnlocked`, `allItemsPurchased`, `allEmblemsUnlocked` and
`allEmblemsPurchased` are set as the title registers them (it sets the same
by itself in Split Screen and System Link, where everything was already
open). Nothing has to be bought: COD Points stay at 0 and no item shows a
price. Seen on Windows at rank 1 with 0 COD Points:

- Create a Class, Contracts and Killstreaks open, ten custom classes, every
  assault rifle to the G11, its attachments and all 16 camouflages with Gold
  applied, the Pro perks;
- the playercard: all twelve emblem layers, every emblem image (28 pages)
  and every background (17 pages) selectable;
- two copies through the relay in one Team Deathmatch on Radiation, both
  spawned with a G11, one of them Gold;
- `0` afterwards with the same profile: Create a Class, Contracts and
  Killstreaks padlocked again ("Unlocked at level 4"), rank 1.

Campaign and Zombies: Mission Select lists all 15 missions, Zombies lists
"Five" and Dead Ops Arcade. The three profile dvars (`mis_01`,
`zombiefive_discovered`, `zombietron_discovered`) are raised in memory only
(`runtime/unlock_raised.h`, `tests/unlock_raised_test.cpp`): the profile is
written with what the player really has, and a level's script that asks how
far the player is gets the truth, so a mission finished with the switch on
is recorded as it would be without. Seen: a new profile, U.S.D.D. (the third
mission) started from the unlocked list and played to its end: the log says
`unlock: mis_01 is now 4 in the profile`, and a run with `0` afterwards lists
exactly four missions, Operation 40 to Executive Order, and offers Resume Game.

**Not seen**: wager matches and contract purchases (COD Points are not
given), a Zombies map started from the unlocked list, Android.

## Call of Duty: Ghosts

Multiplayer (`runtime/aw_unlock_all.cpp`, the rule in
`runtime/aw_unlock_items.h`, checked by `tests/aw_unlock_items_test.cpp`).
Overlay only: nothing is written to the stats, so there is no backup file,
and `0` shows the prices and padlocks again.

- Rank locks: every row of `mp/unlocktable.csv` reads as unlocked (the
  perks' padlocks).
- Squad points: a weapon or attachment a squad member has not bought reads
  as bought (the member's `ch_<item>_purchase` challenge, which the menus
  read from the player's data). The points stay what they are, and nothing
  is spent.
- A loadout made with the switch on keeps its items when it is turned off.
- The other nine squad members (3 squad points each): one who is not the
  player's reads as his (`inUse`), once the title says he has a member at
  all, so a new profile's first run is the title's own. A member chosen
  this way gets his starting loadout from the title's screen; with `0` he
  costs 3 points again and the loadout stays in the data.
- Local Play and a private match list everything by themselves.

Seen on Windows through the relay, new profiles at rank 1 with 0 squad
points: with `0` the rifles cost 5 to 9 points and the perks are padlocked;
on, no price and no padlock, an ARX-160 (9 points) with a Red Dot Sight put
in Loadout 1; `0` again with the same profile: the loadout keeps the
ARX-160, the other rifles have their prices, the stats still say it was not
bought and the stats file is unchanged. Offline: the ARX-160 chosen in Local
Play and spawned with. The members: on, all ten listed without a price at
0 points and the second chosen and given loadouts; `0` again: he costs 3
Squad Points, "Insufficient Squad Points", the stats file unchanged by
that run.

**Not seen**: a public match with such a loadout or member, a profile with
purchases of its own, Android.
