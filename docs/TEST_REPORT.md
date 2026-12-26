# Validation report

## 0.16.0

The Windows test suite uses an original fixture and a virtual controller. The new cases cover one-step undo for a held rewind, exact loop boundaries, recovery from an unreadable automatic save, a failed replacement followed by a safe recovery, simultaneous finger releases, polling between ticks, and the order in which controller buttons are released. Synthetic tests also check the bounds, channel order and row packing of camera texture regions.

Six private in-game positions were replayed locally. Per game the renderer checked 311 readbacks per pass and compared native frames and presentation state across twelve rewound and replayed frames. Room probes are geometry checks. These tests do not establish a full playthrough of all routes or a sustained frame rate on a physical watch or headset. Mac gameplay and Quest rendering remain experimental.

### Measurements from the release candidate

| Check | Observations | Limit |
| --- | --- | --- |
| Display and layout | 180 combinations across six games. Five views, flat, relief and voxels, including 4K, ultra-wide and simulated handheld sizes. | Short scripted samples on the Windows software renderer. |
| Texture transfers | In 18 paired 96-frame runs against 0.15.0, uploads fell from 99,294,300 to 77,511,396 bytes in total. All 18 final RGB frames matched. | These are transfer counts. Frame time varies by device. |
| Room probes | 820 entries across the two classic games, World and Yoshi. 11,946 render checks succeeded and 354 volume requests used fallback paths. All 820 preserved native pixels and state. | Volume was unavailable for some modes in 24 World and 13 Yoshi entries. Some entries are transitions or non-playable slots. |
| Additional geometry | 115 definitions for the second game and 210 rooms for the third. | This checks scene data, without playing every route. |
| Windows installation | All six games entered play, saved and reloaded from the desktop shortcut and a relocated portable ZIP. | Isolated profiles with scripted input. |

The [0.16.0 downloads](https://github.com/vhaloo/MarioCompilationUltra/releases/tag/v0.16.0) include separate Intel and Apple silicon builds. The original Apple silicon job could not acquire a runner. The [native ARM64 build](https://github.com/vhaloo/MarioCompilationUltra/actions/runs/51878771288) used the same release revision on macOS 26. Public archives exclude cartridges, private captures and test states.

## 0.15.0

The Windows pre-release checks used isolated save directories and a virtual controller. The Windows test suite includes 116 controller and interface checks. Additional coverage includes a corrupt thumbnail, an invalid slot number, a full set of saves, a failed load followed by undo, recovery of an interrupted attempt, reversible picture settings and XR presets. The watch geometry suite checks all 14 touch targets at seven screen sizes, three scales and both handedness settings.

| Test | Scope | Observation |
| --- | --- | --- |
| Private replay | Six locally supplied titles | 311 readbacks per pass for each title, including six angles per volume and 12 rewound and replayed frames |
| Presentation matrix | 180 combinations of game, framing, volume and output format | No failures or divergent native checksums within each game and layout |
| Practice sequences | Six games, each from a saved in-game position | Same native frame after a retry with identical input and after undoing a load. Rewinding excluded the attempt from the best time |
| Map probes | 94 classic entry requests, 115 second-adventure areas, 210 third-adventure rooms, 512 World IDs, 222 Island IDs | 210 third-adventure rooms, 488 World maps and 217 Island maps expanded. The probes check selected geometry and pixels, not playthroughs |
| Localized menus | 70 desktop and 20 mobile captures without games | No cartridges loaded, no missing glyphs reported |

These are targeted checks. An unexpanded room identifier does not establish a playable stage. The suite does not claim a playthrough of every route. Phone, tablet and watch previews on Windows are separate from Android runtime tests. Physical watch and Quest verification is deferred. Both Mac packages remain experimental for interactive gameplay.

## 0.14.0

### Coverage and limits

The Windows release build passed ten CTest suites including 94 input and interface checks. The tests exercise first-press controller resume in a partial library, screenshots during direct presentation, renderer recovery, adaptive quality, state restore and watch title mapping. The controller fixture is virtual. A gameplay session on the physical watch, a physical Quest session and interactive macOS play remain unverified. Both Mac packages are experimental.

The Windows replay suite used six local games. For each, it compared 311 rendering results per pass, including camera angles, state restoration, rewind and replay. Imports, saved states and gameplay images stay outside the public distribution.

| Local check | Coverage | Result |
| --- | ---: | --- |
| Original and Lost Levels | 94 entrance requests | 86 decoded entries exercised across views |
| Second adventure | 115 map definitions | No geometry failures |
| Third adventure | 210 parser cases | 210 expanded, zero mismatches |
| World | 512 room identifiers | 488 expanded, 26 with two terrain layers, zero checked pixel mismatches |
| Island | 222 room identifiers | 217 expanded, zero reported failures |

The 86 classic entries, 512 World identifiers and 222 Island identifiers gave 820 test scenes and 12,300 view and depth combinations. They included 354 intentional flat fallbacks for unsupported projections. All 820 checks preserved both native pixels and machine state. These automated checks include repeated room identifiers and special arenas. They do not demonstrate a manual playthrough of every level.

### Rendering checks

A paired software-renderer run compared the 0.13.1 and 0.14.0 rendering paths using seven workloads in each of six games. All 42 final RGB images and native frame checksums matched. Counted texture bytes fell by 91.6% in relief, 92.1% in voxels and 99.1% in the 3D map workload. The figures apply to these specific 96-frame sequences, with close-ups disabled and the same input script in both versions. They measure transfer volume only. Frame timings varied under concurrent workstation load, so these tests cannot establish a sustained 60 fps on every device.

OpenGL ES 3.2 on a desktop GPU passed 42 shader checks. The indexed quad test compares both flat and curved output byte for byte with six-vertex triangles. The opaque vertex stream uses 64 bytes per face instead of 96, with a reusable index buffer. Transparent faces keep a separate depth order for each eye. Real headset thermal limits and frame pacing remain unmeasured.

The ROM-free interface suite covers ten languages, seven desktop pages, six phone/tablet sections plus the advanced screen editor, round and square watch layouts, and illustrated help. Each public guide uses menus captured without a cartridge. Real scene previews are generated locally.

## 0.13.1

This patch changes Android’s automatic orientation policy and the localized guides. It uses the same emulation, rewind and terrain implementation as 0.13.0. On a phone or tablet, the orientation check holds the system rotation lock, changes the simulated accelerometer, then unlocks rotation and checks that the same running game changes aspect ratio.

## 0.13.0

On Windows, the same six saved-level inputs ran for 900 simulation frames in both 0.12.2 and 0.13.0 with a 24 MiB rewind budget. The native image checksums matched across both versions for all six sequences. Every frame that remained in history was rewound and checked against the original display.

| Game | Frames retained in 0.12.2 | Frames retained in 0.13.0 |
| --- | ---: | ---: |
| Super Mario Bros. | 174 | 900 |
| The Lost Levels | 163 | 900 |
| Super Mario Bros. 2 | 177 | 900 |
| Super Mario Bros. 3 | 180 | 900 |
| Super Mario World | 140 | 900 |
| Yoshi’s Island | 122 | 900 |

The 900-frame histories used 10.1–12.4 MiB. The Windows test measured 25–39% less thread CPU time per forward tick, including the native image checksum. These timings cover emulation and history recording on this PC. Rendering and headset frame delivery are measured separately.

The visual regression uses real saved rooms in all six games. It compares native images and captured video registers after rewind, replay and disk restore. The display matrix covers five views, three volume settings and desktop, ultrawide, 4K, phone, tablet and round-watch layouts. A separate two-layer fixture shifts a platform across the left edge of a room, changes views and restores its earlier position. The Android lifecycle test sends consecutive suspend events and checks the checkpoint write count. The OpenGL ES test on a desktop GPU passed 41 shader cases with a maximum difference of one color value.

## 0.11.0

The rewind regression records the displayed PPU state, runs the emulator forward, then restores the earlier frame. It checks independently modified scanlines, tiles, palette entries, sprites, native pixels, WRAM and the frame number. A generated map fixture compares five camera views, four backgrounds and three volume settings. The volume checks include front, edge-on and rear views.

Private checks used six playable cartridge checkpoints. Each game went forward twelve frames, back twelve frames and forward again with the same inputs. The video callback data and native image matched at every step. The test compared 311 render fingerprints per game at the original checkpoint, after rewind and after disk-state restoration. This covers six gameplay scenes. Public fixtures contain original test art. The in-game gallery can capture nine views from the player's own cartridge.

## 0.10.1

The full-map regression fixture moves the camera across two overlapping terrain
layers, changes sprite memory, then animates a terrain palette. It compares the
retained map with a fresh render and independently checks the colour underneath
the live camera. Mobile input tests cover sliding a single thumb from run to
jump, holding both in the gap and releasing one on the destination pad.

A private Windows replay sampled the foreground of Super Mario Bros. 3 every
15 frames over 180 emulated frames. The old renderer advanced the camera three
pixels early on one sample. The corrected map matched all 3,209 foreground
samples on that frame and the complete set of samples on the other eleven.
This comparison follows movement within one room.

The level-entry harness checked 105 classic room definitions, 115 Mario 2
areas, 1,024 World entries across two cartridge editions, and 222 Yoshi entries.
World produced 976 expanded maps and Yoshi produced 217. Their geometry checks
passed. A separate Mario 3 harness forcibly entered 210 rooms. Of the 87 that
produced a map, 83 diverged from the emitted foreground. Several sampled native
frames contained only edge columns of the room after forced entry. The full
Mario 3 room set still needs validation through normal entrances.

Physical Mac, Quest, phone, tablet and watch gameplay remain unverified for
this release. The nine ROM-free test suites can run from the public source.

## 0.9.2

The automated suites cover settings reset and persistence, local captures from
a paused cartridge, controller drift and camera movement, texture recovery,
save states, mobile and watch layouts, and geometry and depth checks.

The cartridge audit separates live stage entrances from table and map decoding
checks. It covers flat rendering, pixel relief and voxel geometry at sampled
entrances. A stage entrance is one sample of gameplay. Unsupported projections
use the original SNES picture.

The Quest build validates OpenXR code and shaders. Physical headset tracking,
Touch interaction and sustained headset frame pacing require a headset run.
Mac builds are experimental. Gameplay on physical Macs is untested.

## 0.8.0

## Public fixtures and desktop

- Nine CTest suites pass, including original voxel geometry and depth fixtures,
  map decoding, performance, controller/UI, mobile geometry, watch and rendering.
- The volume suite covers transparent holes and solid black pixels, priority and
  depth order, sprite bank/flip/size, a masked SMB2 HUD and separate SMB3 panel,
  chunk halos, bounded geometry, curved placement and translucent blending.
- Local cartridge matrix: 90 cases across six game profiles, five views and
  three styles. Both volume styles draw in the sampled scenes; all cases match
  the original native simulation. Thirty independent flat comparisons against
  0.7 match native and flat-canvas checksums. Local game captures stay private.
- In each game, movement and an exact save/load and rewind check pass with the
  whole-area voxel view enabled. Six round watch-preview checks reach the entire
  area in voxels and the closest original screen with the preference retained.
- Ten catalogs have 548 messages each, and 180 settings map to 38 illustrated
  topics. The 1,977-codepoint font covers the current catalogs. The ROM-free
  gallery includes a new setting card in each language. CI also checks desktop,
  mobile and round/square watch layouts.

An early volume candidate hit a native-only crash at an odd camera origin
under adaptive grid changes. The voxel sampler now skips unprepared offscreen
terrain in native framing. The bounds guard and regression test cover this case.

## Performance and Quest 3

[Performance](PERFORMANCE.md) preserves all 54 short runs and the four longer
rechecks. The 1,200-iteration Windows voxel scenes observe 59.87–60.00 fps;
load-induced drops in the short runs remain visible.

The production OpenGL ES shader passes 41 desktop GPU cases. The efficient
CRT comparison differs by at most one 8-bit channel step. The tests also check
packed RGBA vertex color, real GPU vertex curvature and transparent HUD pixels.
The standalone Quest APK is an experimental AR/VR build. Desktop GPU evidence
does not establish headset performance, passthrough, tracking or comfort.

## Scope

Each matrix case samples a playable area. It does not cover every stage,
boss, special PPU effect or physical device. Whole-area mode fits the currently
loaded area; doors and pipes can replace it. Some special scenes fall back to
the original screen. Generated bodies approximate silhouettes and use observed
layer priorities. Hardware gameplay on Mac, Android, Wear OS and Quest remains
experimental. See the release notes for the emulator and package evidence.

Previous evidence: [0.7](TEST_REPORT_0.7.0.md), [0.6](TEST_REPORT_0.6.0.md).
