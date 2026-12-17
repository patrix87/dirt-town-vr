# Dirt Town VR: product

## Product Goal

Anyone with a PC VR headset can install Dirt Town VR in one step and play the whole game comfortably in VR: on foot,
in every machine and in the menus. When a game update breaks it, the fix ships in one session.

## Scope

### Essential (first release)

- Launcher: finds the game, installs and updates the mod, checks the OpenXR runtime, launches, collects logs.
- OpenXR only, on the game's D3D12 device. This covers SteamVR, Meta Quest Link, Virtual Desktop, Pimax and WMR.
- Per-eye resolution follows the runtime's recommended size, so the runtime's own render scale (SteamVR's resolution
  setting and the like) is the one control, as in ecke101's mod.
- Stereo rendering, with the game culling for what the headset sees (no missing edges, no world vanishing on turns).
- Head tracking and recenter.
- Camera modes the player can choose from, and a still seat (see "Camera modes").
- On foot: comfortable with gamepad or keyboard and mouse; no fake input sent to the game.
- Menus, dialogs and the game HUD readable in VR, with a large mouse cursor visible in the headset. Laffer's mod is the
  reference for both; in ecke101's mod the cursor cannot be seen.
- Desktop mirror: one eye, cheap, good enough to stream.
- Update resilience: game hooks are found at runtime, and a failure names what was not found in the log.

#### Camera modes

How the view moves with the game's camera; the head always moves freely on top of it. Tilting forward and back is pitch,
left and right is roll.

| Mode | Third person | First person (in the cab) |
| --- | --- | --- |
| Native | as in the flat game | as in the flat game |
| Horizon locked | as in the flat game, but no roll | no pitch and no roll |
| Cab locked | as in the flat game | fixed to the cab |

Separate options, for every mode:

- **Seat travel:** on (the driver's seat bounces, as in the game) or off.
- **Camera follows the bucket:** the game's own options, for the cab and for third person. They are on in the game by
  default, which is nauseating in a headset. To decide: whether the mod switches them off for new players.

Cab locked with seat travel off is the default. Until the player can choose, the mod always works like that.

### Nice to have (later releases)

- VR motion controllers.
- Linux through Proton. The mod stays a Windows DLL there; keep the launcher portable when it costs little.
- Foveated rendering.
- Flat mode switch: a key that switches between VR and the normal flat game, with the flat game still shown in the
  headset (on a virtual screen) as well as on the monitor.
- Hide the driver in the cab view: the same figure that the view fixed to the cab goes by, not drawn, while its place is
  still read.
- Right stick controls the machine by default (the game's alternate control layer), not the camera.
- SimHub motion and force feedback, probably as a separate mod.

### Out

Music player, the demo, the OpenVR backend, performance overlay, image dump, the flat edition (Laffer's separate
no-VR launcher for SimHub players).

## How we work

- The product owner is Patrick; Claude is the development team.
- A session is a sprint: one sprint goal, one done increment, on its own branch.
- Continuous delivery: merging an increment's pull request into `main` releases it, with a new version and the pull
  request's description as release notes (see "Branches and releases" in `AGENTS.md`). Releases start once the mod is
  playable in VR.
- QA: the product owner tests in game and in the headset (Windows 11, Valve Index, SteamVR); the development team
  never starts the game, and hands over the command and what to check for each test.
- Test platform: Windows 11 with a Valve Index on SteamVR. Other headsets and runtimes are supported through OpenXR
  but not tested by us; player reports and logs cover them.
- Laffer's DirtTownVR and ecke101's dirttown-vr-mod (both MIT) are references for how things can be done. Learn from
  them, then implement it cleanly; never copy code as-is. Both are credited in the licence notices.

## Definition of Done

- Builds with warnings as errors, unit tests pass, CI is green.
- All our code is checked by a tool where one exists (C++, Python, Markdown, CI workflows, repository checks) and the
  lint is clean. The repository starts with no lint debt and keeps none.
- Unit tests where they pay off, mainly pure logic; no coverage target. A change players can see is tested in the
  headset by the product owner.
- Functions stay under 80 lines and complexity 25; files are split by concern.
- Docs change in the same commit: `README.md` for players, `docs/architecture.md` for developers. No dead code.
- One topic per commit, and no AI attribution anywhere.
- A pull request whose description tells players what changed, merged into `main` by the product owner, which releases
  it.

## Current sprint

Kept up to date during the sprint, so work can resume after an interruption. While an increment waits for its headset
test, the next one is built on a branch on top of it, with work that can be tested without a headset.

### Sprint 6: interface, waiting for the headset test

Branch: `sprint-6-ui`. The build to test is in `dist/headset-test`, with sprints 7 and 8 in it.

**Goal:** the game's menus, dialogs and HUD can be read and used in the headset, with a mouse cursor that is easy to
see.

Decided: the monitor keeps its interface, and the headset shows the same on a panel fixed in the room, as Laffer's mod
does. In play that panel also has the HUD. Size and distance are set after the first headset test.

Steps: [x] how the game draws its interface and both mods show it, [x] the interface on a panel, [x] a large mouse
cursor in front of it, [x] headset test: the interface is good, the cursor far too large, [x] a cursor of the size and
shape of Laffer's, [ ] the product owner's look at it.

### Sprint 7: launcher

Branch: `sprint-7-launcher`, on top of sprint 6.

**Goal:** the launcher says which VR software will show the game, or that none is set up, and saves one file with all we
need when a player has a problem.

Steps: [x] OpenXR runtime in the checklist, [x] the report with the mod's log, [ ] the product owner's look at it.

### Sprint 8: level horizon

Branch: `sprint-8-camera`, on top of sprint 7.

**Goal:** the player can choose a view that stays level, and a driver's seat that bounces, and the choice is kept.

Decided: F5 recenters (F7 until sprint 7) and F6 switches the horizon in the game. The game is known to use F1, F8 (debug
dump) and F9 (record), Steam F12 (screenshot) and Shift+Tab. The seat is an option in the launcher only, as the game
reads it once, when it loads its machines. Not built: a Native mode apart from Cab locked. The mod uses the game's own
cab camera, so the two are the same until the cab view is held still against the mouse and the bucket, which needs the
cab's own place and turn.

Steps: [x] settings file, [x] level horizon and F6, [x] options in the launcher, [ ] headset test: F6 on a slope in a cab,
on foot and in third person: in a cab the view slides when the mouse moves up and down, see "A view fixed to the cab" in
the backlog, [x] thinner outlines, as distant pickets still had lines beside them, [ ] the product owner's look at them.

## Product Backlog

In order. Each item is refined when it comes up, not before. The current sprint's item is in "Current sprint".

1. **Menus, dialogs and HUD in VR**, with a visible mouse cursor.
2. **A view fixed to the cab.** The game's cab camera sits on the driver's head, so it slides when the mouse turns that
   head, and probably moves with the seated driver's small movements too. The driver's head is a good place to start
   from, but the view must then stay fixed to the cab. Design, not built yet:
   - *The cab* is where the driver's seat is (the product owner's idea). The developers' modding manual: a machine one can
     drive has one `[[seat]]`, which must name the body it rides and the place of the driver's eye on it, and the drawn
     driver "sits on the seat's body alone". The names of the seat's 3D part differ between machines (`cab_seat`,
     `cab_seat_sprung`), so the mod goes by the driver. The game draws the driver with one place and turn for the whole
     figure, and the bones apart from that (`skin_vs`: a 240 byte block, then 5120 bytes of joints), so the mouse, the
     neck and the idle movements should leave that place alone. It is the figure whose head is at the camera.
   - *Following the bucket:* a loader's cab view turns halfway to the bucket's half by design (`face_between`), and the
     option "Cab follows the bucket" (`cab_follow`) turns it too. The driver stays with the cab's half, so the view fixed
     to the cab does neither, in a loader or an excavator. The product owner wants exactly that.
   - *Only in the cab view:* from outside, the game leaves out the cab's inside (`inside`), and may not draw the driver
     behind opaque glass. Nothing outside the cab view may depend on the driver.
   - *What goes:* the part of level horizon that removes the pitch in a cab (`src/stereo/steady_camera.cpp`). Holding the
     seat still (`src/gamedata/driver_seat.cpp`) probably stays: the driver sits on the part the seat's spring slides.
   - *To check:* whether that place really keeps still in the cab, and whether the game gives it early enough in the
     frame. If not: the group of the machine's parts that share a turn and in which the driver's head keeps its place,
     measured in each frame from what the game draws in it.
   - *A mod may leave out the drawn driver* (`[[driver]]` is optional): then the view is the game's camera.
   - *The eye's place* in the cab is taken from the driver's head once, on getting in and when recentering, then kept.
   - *The directions* are the cab's own axes, not the camera's: the mouse no longer moves or tilts the view.
   - *The modes:* Cab locked is that place with the cab's turn; level horizon is that place with the cab's heading only;
     Native is the game's camera as it is.
   - *Game updates, new machines and mods:* nothing depends on a machine's name, its shape or an address in the game.
     When no cab can be told for certain, the view is the game's camera, as now, and the log says so.
   - *First step:* a measurement in the game of the camera and the driver's place (branch `spike-seat`, built in
     `dist/seat-test`, not to be merged). What it records also serves the unit tests. First recording, 2026-12-16, parked
     machines only: the driver's place did not move at all in six rides of 4 to 14 s, while the game's camera moved up
     and down by 0.7 to 1 mm. The game gives that place after the view, so a frame's view has to be made from the frame
     before, or corrected. Still to record: the mouse moving, driving, and a loader bending.
3. **On foot comfort.**

Bugs, to fix later:

- **Lights and shadows in the headset** (seen in sprint 5, causes not looked into): the light that a truck's warning
  light throws shows only partly in one eye, from a certain distance; shadows are wrong at some camera angles, when
  looking at distant trees.
- **Half the frame rate while the headset is off:** the mod then waits for the headset's next frame twice in each frame
  of the game, once at the window's image and once at the scene. Seen in the fake game, not measured in Dirt Town.

Left to the game's developers:

- **A loader's cab view moves with the bucket**, with the game's "Cab follows the bucket" on or off, and also without
  the mod; an excavator's does not. The option (read at game+0x8efe4f) only decides whether the bucket is added to the
  view, by `cab.follow_share`, and the mod setting that share to 0 did not help. The cab may tilt on its tyres. The
  view fixed to the cab should end this in the headset.

Done:

- **Foundation** (sprint 0): repository skeleton, quality gates for all our code, CI on every branch, and continuous
  delivery (a merged pull request is a release). The launcher's build arrives with the launcher item.
- **The mod loads in the game** (sprint 1): through SDL's dynamic API, with SDL 3.4.0 (the game's version; a newer
  one crashed it) and `DirtTownVR.log`. Tested in game: the game plays unchanged.
- **Launcher MVP** (sprint 2): finds the game in Steam's libraries, shows what is missing and starts the game with the
  mod, without writing to the game's folder. Tested by the product owner.
- **OpenXR session** (sprint 3): the headset connects with the game, or the log says why not. Tested with a Valve Index.
- **Stereo view** (sprint 4): the game in the headset in 3D, looking around, recenter with a key, culling that follows the
  headset. Tested with a Valve Index.
- **The headset's resolution and the cab's camera** (sprint 5): each eye has the resolution SteamVR asks for, outlines
  keep their width, the view leans with the cab and the driver's seat stays still. Tested with a Valve Index.

Later: the monitor's picture (it can be stretched while the headset is off), mirrors up close (their angle is right,
their field of view is not), VR controllers, Linux, foveated rendering, the flat mode switch shown in the headset,
hiding the driver in the cab view, right stick on the machine by default, the SimHub and force feedback mod.
