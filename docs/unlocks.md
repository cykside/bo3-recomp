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

Seen on Windows, a fresh profile, the switch unset: rank 1 with 0 XP shown in
System Link, fifteen classes, a Barrett .50cal with every proficiency and
attachment, and Gold selected in its camouflage list. Not seen in this round:
the match (the run stopped in the renderer building pipelines while Seatown
loaded), the switch at `0`, an existing profile, two copies in a match.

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

Seen on Windows, a fresh profile: with the first two only, twelve of the
sixteen Survival maps read CLASSIFIED at level 1; with the rank read raised all
sixteen are listed and Bakaara, the last, starts (`so_survival_mp_mogadishu`,
wave 1). Not seen: the campaign's
mission list and the Missions mode's list, the armouries inside a Survival
match (the script reads the rank itself, and that read is not raised: raising
it would have the script write the raised experience back), the switch at `0`,
an existing profile, Special Ops over the relay.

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

Seen on Windows, a fresh profile, System Link, rank 1 (Private, 0 XP shown):
Create a Class is open (the title's own answer for its row, `cac,feature,3`,
is 0 in the trace), the AK-47 (rank 70) is chosen with a Red Dot Sight, and
its camouflage list runs to Fall with no padlock. **Not seen**: a match with
that class, the switch at `0`, an existing profile, the Callsign menus, the
killstreaks' list, two copies in a match, the title update 6 build (it has
no addresses and is in no app).

## Call of Duty 4: Modern Warfare

`runtime/iw3_unlock_all.cpp`, rules in `runtime/iw3_unlocks.h`, checked by
`tests/iw3_unlocks_test.cpp` (on the branch `unlock-iw3`). **An overlay that
is never saved**: there is no backup file because nothing of the player's is
rewritten.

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
  writing 1; over the 0 of an item that is in truth locked that would keep
  it unlocked for good (seen: Create a Class stayed open with the switch
  off). The stats' first values (`mp/stats_init.cfg`) and what the server
  sends (the rank script's `setStat`) are not touched.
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
with such a class, both on both scoreboards; with the switch off Create a
Class greyed again on the same profile and the stats file the same byte for
byte. Campaign: Arcade Mode and Mission Select's acts open, "All In" played
in Arcade Mode, the Cheats menu with all eight and Infinite Ammo enabled;
off, Arcade Mode greyed again. **Not run**: Android; the multiplayer once
more after the dropped write was narrowed to a menu's.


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

`runtime/bo3_unlock_all.cpp` (on the branch `unlock-treyarch`). Multiplayer
and Zombies: the title's one "is everything unlocked" answer (what it uses in
Local play, where all was already open) is answered yes under Play Online
too. Overlay only: stats and loadouts in the DemonWare stand-in are written
by the title as always and never by the switch, so there is no backup; `0`
with the same profile shows the padlocks and the token price again, tokens
and rank unchanged. A class made with the switch on keeps its items when it
is turned off; the title's own check then decides what a match gives.

Seen at rank 1 with 1 unlock token: every weapon to the M8A7, every optic
and attachment on a level 1 weapon, all 18 camouflages including Gold,
Diamond and Dark Matter (applied), every scorestreak; two copies found each
other in Team Deathmatch and both spawned, one with a Sheiva (a rank 37
weapon). **Not seen**: the Zombies menus (weapon kits, GobbleGum) with the
switch (the same hook, built, not run), calling cards, Android.
