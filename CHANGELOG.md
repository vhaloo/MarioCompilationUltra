# Releases

## 0.16.0

- Loop a difficult section from the practice marker. Ctrl+L starts or stops repeats. Ctrl+Z now also undoes a continuous rewind. R3 with LB marks a start, and R3 with RB retries when quick controls are on.
- Keep one previous valid save per slot. The gallery shows a dated, read-only copy. If automatic resume fails, the collection tries the previous checkpoint. Selecting a fresh start still skips both.
- Keep a short tap for exactly one game tick even when rendering and simulation run at different rates. A released finger can no longer prolong another button.
- Read the crown zoom percentage and the flat portion of the lens on Wear OS. At full map zoom, tall rooms get a camera outline when there is no room for the live inset.
- Reuse identical ambient backgrounds. Separate distant texture changes and send changed camera regions to the experimental Meta Quest 3 renderer.
- Read the [French notes](docs/fr/NOUVEAUTES-0.16.0.md) or the [validation report](docs/TEST_REPORT.md).

## 0.15.0

- Windows adaptive mode gives active play a temporary above-normal priority when the process started at normal priority. It releases that request on pause, loss of focus and exit. Custom process priorities are preserved.
- Practise a short section in any of the six games. The in-memory start point, retry counter and frame clock leave the numbered save slots free. A rewind makes a run ineligible for a personal best.
- Browse dated thumbnails, save into the first unused slot and undo the last manual load or retry. A damaged file cannot replace the current game through the gallery.
- Switch back and forth between two looks without changing sound or controls. Compare local screenshots with a draggable divider.
- Adjust phone and tablet controls in Simple mode. A Wear OS overview can place a flat live camera and a position pointer above a panoramic map. The touch layout leaves that space clear.
- Choose screen, arcade table or curved gallery directly in spatial settings. The three presets keep passthrough and hand tracking preferences.
- Skip a duplicate cartridge read, reuse reversed audio buffers and defer unnecessary camera texture uploads.
- The ten localized guides now include practice controls. [38 changements en français](docs/fr/NOUVEAUTES-0.15.0.md) · [Validation](docs/TEST_REPORT.md)

## 0.14.0

- Play directly from the collection or resume the running game. Local screenshots illustrate both the library and five presets. Simple and Advanced are always one tap apart in settings. Camera settings now work in Simple mode.
- Correct the Wear OS game names and keep them bound to cartridge identifiers. Flat zoom skips the lens mesh. The watch reduces the projection grid under sustained pressure while keeping touch targets unchanged.
- Present directly to the window during play. F12 captures before presentation. Clean overviews and volume scenes skip unused camera transfers. The renderer updates only changed regions of voxel and status textures and retries a failed upload in full.
- Respond to sustained overload in six samples, retain headroom for input, and restore detail gradually. The Quest preview shares indexed geometry between eyes while sorting transparent faces separately.
- Keep the application state off the small default Windows thread stack. Add checks for controller resume, screenshots, watch labels, adaptive lens geometry and indexed rendering.

## 0.13.1

On phones and tablets, Automatic orientation now respects Android’s rotation lock. Unlock rotation to follow the device, or choose portrait or landscape in the game. All ten manuals explain the available rewind memory settings and the live timer.

## 0.13.0

Rewind now stores the changes between frames. The on-screen timer shows how far you can go back, including on a round watch. In a 15-second test from a saved level in each of the six games, the smallest memory budget kept every frame.

Super Mario World keeps moving platforms aligned across panorama, pixel, atlas, full-map and voxel views. Switching views or rewinding restores each terrain layer to its own position. The Android editions also avoid writing the same successful checkpoint twice when an app is suspended.

## 0.12.2

The launcher uses an original illustrated mushroom icon. Wear OS offers an adjustable lens with a straight projection and a live preview.

## 0.12.1

Android, Wear OS and Meta Quest now recognize the verified download when Android gives its private data directory a second path. The matching signed APK opens in the system installer after the player chooses Update now.

## 0.12.0

All seven editions check the project's published GitHub releases in the background at startup. Update now downloads the matching package and verifies its SHA-256. Update later defers until the next launch. The About screen also supports manual checks. Desktop activation preserves the original executable and the data directory. Android phones, tablets, Wear OS and Meta Quest use the system APK installer and check the installed publisher.

## 0.11.0 — 2026-11-19

- Rewind and new save slots retain the palettes, tiles, sprites and per-line scrolling that produced the original image. Older slots still load.
- Rotate around voxel terrain and characters through 360° with the right stick, a mouse or touch drag, or Alt plus the arrow keys. Solid terrain has beveled edges. Painted scenery opens up from behind. The score stays readable while the camera turns.
- The local gallery captures nine views of the same paused scene, including side and rear angles. Camera controls and examples are available in ten languages.

## 0.9.2 — 2026-11-08

- Use the native defaults for fresh Android, Wear OS and Quest profiles. Start in simple settings and original framing.

## 0.9.1 — 2026-11-08

- Use the project version in desktop archive names and macOS bundle metadata. Validate the folder created by the packager on each desktop platform.

## 0.9.0 — 2026-11-08

- Start fresh profiles in the original 2D view and provide a global reset and a reset per settings page. Both keep imported cartridges and save files.
- Start in simple settings with five one-click appearances. Advanced settings keep the fine controls and offer six slots for option profiles.
- Compare seven views of a paused game in the Screen gallery. The app generates examples locally from the running cartridge.
- Rotate the pixel volume with the right stick. Hold the stick click to move the volume. A separate command centers the view.
- Blend live foreground and actors into the full map when per-scanline data is available. The optional close-up shows the original frame. Initialize the free camera at the current scene on entry.
- Return to the original presentation when a scene produces empty volume geometry.

## 0.8.0 — 2026-11-06

- Optional **Pixel relief** and **Voxels** in all six game profiles and all five views. Reconstruct visible terrain, backgrounds and sprites at their original coordinates, with depth bands, adjustable thickness and layer spacing, and stepped bodies formed from sprite silhouettes.
- Keep the original simulation, cartridge progress and 2D default. Native close-ups, HUD glyphs and the SMB3 status panel stay sharp. Unsupported special scenes retain the original screen.
- Cache world-aligned geometry, remove hidden faces and reduce detail within a bounded grid. Prepare the map once; rasterize the flat terrain only when it will be shown. Keep the watch's original-camera endpoint.
- Submit actual XYZ geometry to both Quest eyes with compact color vertices, depth testing, translucent previews and a lightweight palette shader. The spatial remote adds a Volume page. Physical headset gameplay and performance remain experimental.
- Illustrated volume controls, captures and offline guides in all ten languages, English first. Nine public suites exercise original fixtures; the six-game runtime and performance evidence is documented separately.

## 0.7.0 — 2026-11-06

- Shared adaptive quality policy with a configurable performance reserve, thermal limits and slow recovery. Quest keeps at least 35% of its frame budget in reserve; automatic CRT selection requires sustained measured GPU headroom.
- Exact retained terrain, changed-region texture uploads, content-based crisp-image reuse and faster object-preview decoding. Decorative updates can slow under pressure while input, native game pixels and menus retain their cadence and sharpness.
- Optional Quest peripheral foveation with capability checks and ordinary-rendering fallback; centered eye subimages and bounded clears. Physical headset performance remains unverified.
- Dedicated standalone Wear OS APK, automatic round-watch and rotary detection, continuous crown/bezel zoom from the entire loaded area to the original camera, cached fisheye geometry and full SNES multi-touch controls.
- Native offline watch guide and an app-owned cartridge transfer inbox, without requiring a document picker or WebView on the watch.
- Checkpoint Android progress on the emulation thread before SDL pauses it, with a bounded lifecycle handshake; background simulation also stops when desktop focus pausing is disabled.
- Simpler quality presets, illustrated setting cards, icons, delayed hover/focus help and touch explanations. Ten complete languages, new screenshots and offline watch/settings references.
- Eight public test suites plus six-game local regressions. Wear OS, phone and tablet emulator evidence is explicitly separate from physical device testing.

## 0.6.0 — 2026-11-05

- Automatic game/scenery resolution for five desktop/mobile views and seven Quest modes; CPU, optional asynchronous GPU timing and missed-deadline fallback, with slow quality recovery.
- Present-aligned 60 Hz scheduling without vsync; high-resolution Windows waits and the original SNES clock. Quest retains its selected headset Hz.
- Exact linear-time ambient blur, native color tables, reusable scene/upload/crisp caches, incremental tile graphics and bounded sampling in every expanded view.
- Fast lossless LZ4 rewind, compact history allocations and capacity-based memory accounting. Disk save/resume format remains compatible.
- Efficient CRT scan/shading with reference option, adaptive stereo subimages, renderer-reset recovery and cached Android/Quest asset preparation.
- Ten-language controls/guides and renewed ROM-free screenshots; expanded public tests and six-game private regression/performance evidence. Physical mobile, Mac and Quest performance limits remain explicit.

## 0.5.0 — 2026-10-29

- Add a normal Android phone/tablet APK with ARM64, ARMv7 and x86_64 libraries,
  independent of the Quest headset app. Include multi-touch SNES controls,
  portrait/landscape and separate/overlay layouts, handedness, size, opacity,
  optional vibration, safe insets and orientation preferences.
- Preserve cartridges and progress across signed updates. Flush battery saves
  and the optional resume slot when the app enters the background. Handle
  modern Back gestures and hardware Back without repeated pause toggles.
- Preserve the game viewport and clipping across crisp-filter texture passes;
  keep the picture out of the separate touch controls. Retain very quick taps
  for one native tick. Avoid treating keyboard arrows as a connected gamepad.
- Make menus and save-slot buttons adapt to narrow and high-density windows.
  Include ten translated mobile guides, original layout diagrams and real
  ROM-free Android screenshots. English remains first on GitHub.
- Refresh all desktop and Quest packages and add phone/tablet CI build, lint,
  ABI, permission, signature and public-content checks.

Phone/tablet emulator tests are distinct from physical device tests. Physical
phones/tablets and Mac gameplay are untested; Quest AR/VR remains a preview.
See the [validation report](docs/TEST_REPORT.md) for exact evidence and limits.

## 0.4.0 — 2026-10-29

- Bring shared presentation and input features across from the Sonic collection:
  compact configurable controls, original/player/free camera, exact 1:1 and
  reduced pixel scale, adjustable panorama height and CRT/arcade framing.
- Rewind every native frame with optional reversed stereo audio and bounded
  24/96/192 MiB history. Preserve existing on-disk save states and progress.
- Decode placed actors for all six games. Show fixed translucent OAM images
  learned locally, or hexadecimal-labelled outlines when their image is unknown.
  Keep original physics and activation ranges.
- Add a standalone ARM64 Quest AR/VR development preview: mural, wall fit, floor
  atlas, arcade table, 3D CRT, curved gallery and spatial screen. Include optional
  room/anchor placement, transparent AR surround and a 90 Hz refresh request.
- Add grip movement and two-grip resize, independent native CRT, ray/poke remote,
  hand tracking and a large virtual controller with every SNES button.
- Expand the interface and illustrated offline documentation in all ten
  languages, keeping English first. Add a seventh settings section and spatial
  interaction tests. Fix desktop screenshot capture after presentation.

Quest is compiled and statically checked, **physically untested**. macOS remains
experimental for physical gameplay. Preview pictures and actor classification
are partial; the original native viewport remains authoritative. See
[parity](docs/PARITY.md) and [validation](docs/TEST_REPORT.md) for exact scope.

## 0.3.0 — 2026-10-20

- Add a fifth view, **Full level map**, for all six games. The entire loaded
  area's terrain is available at entry, without exploring first. Ctrl+5 selects
  it; the left stick cycles atlas, full map and panorama.
- Read each game's own level layout locally. The two classic games run their
  cartridge's column decoder in a bounded checkpoint which is then restored.
  Mario 2, Mario 3, World and Yoshi use their complete loaded terrain tables.
- Include World's second terrain plane, correct per-screen pipe colours and
  align its map with the emitted camera. Correct the other games' first
  scanline, vertical Mario 3 geometry and Yoshi room identity after doors/pipes.
- Keep the four existing views. Fit the entire new map to any window shape,
  show a player locator, and place a close-up only where it cannot cover terrain.
- Translate the mode and explanations into all ten languages, refresh the
  illustrated guides and actual ROM-free interface captures, and add a fourth
  public test suite with original fixtures.

Rooms separated by doors or pipes switch maps. Off-camera actors keep the
original activation range; special arenas without a decoded terrain layout
keep their native view. Physical macOS gameplay remains experimental and untested.

## 0.2.2 — 2026-10-17

- Add Crisp, Nearest and Smooth image filters. Crisp uses a bounded integer
  pre-scale followed by fractional filtering; pixel-world mode retains exact
  integer scaling. The native image is presented separately at full resolution.
- Add square-pixel and TV 4:3 framing, plus a Recommended picture button which
  preserves language, audio, saves and window preferences.
- Replace unknown-region checkerboards with an ambient surround sampled from the
  actual image. Area averaging and a separable blur preserve colours from every
  game, including effects absent from a single decoded background layer.
- Fade distant panorama terrain, reflect safe decorative edges, exclude status
  rows and discard observed terrain after room transitions. The atlas shows
  terrain without repeating a decorative background over the entire stage.
- Enlarge the atlas close-up on large displays; show it when the map becomes
  smaller than the close-up. Scanlines follow source rows and are disabled below
  2×, keeping their pattern stable at fractional sizes.
- Record simulation ticks and presentation intervals in resettable measurement
  windows. Refresh all ten catalogs, illustrated guides and UI captures.
- Route controller navigation to visible menus only. Holding the run button
  during play no longer opens an empty interface window over the game.
- Keep transparent observed sky over the ambient surround after scrolling,
  preventing black panels where a background layer cannot reproduce the sky.
- Add original-pixel presentation regressions and private six-game comparisons
  across filters, aspects, window shapes, scenery and native fallback.

## 0.2.1 — 2026-10-14

- Correct World’s compilation-specific Map16 addresses and vertical screen columns.
  Terrain no longer appears sixteen rows above the original game.
- Read real per-scanline scroll offsets for observed terrain; exclude status rows,
  defer caching until a fresh frame after restore, and keep unused streamed VRAM
  out of decorative scenery.
- Default to Panorama and add automatic integer pixel zoom. Observed atlases fit
  explored camera bounds so high vertical coordinates do not shrink the whole view.
- Decode each distinct tile once per frame and cap world sampling at native detail.
  Atlas pixel budgets bound CPU work on very wide desktops.
- Clear old observer buffers and image dimensions when selecting a new cartridge.
- Reset controller edges on unplug/reconnect, select the correct All-Stars game
  after a corrupt resume, apply VSync changes immediately, and keep Alt+Enter
  separate from SNES Start. Windows shortcut updates preserve an explicit data folder.
- Expanded original regression fixtures and private six-game gameplay/display/save
  checks; refresh ten illustrated guides and ROM-free interface galleries.


## 0.2.0 — 2026-10-14

- Complete interface catalogs for English, French, Spanish, Japanese, German,
  Italian, Portuguese, Russian, Simplified Chinese and Korean. System-locale
  detection, an in-app selector, persistent settings and `--locale` are included.
- A renamed, reproducible OFL font supports every interface and guide character.
  Font loading handles Unicode installation paths. Existing English/French
  settings retain their original numeric identifiers.
- Ten illustrated README guides and ten offline HTML guides, sixty real ROM-free
  menu screenshots, original geometric identities, view diagrams and desktop icons.
- The picker opens the real application data folder. Cartridges placed directly
  there import at launch. Missing cartridge files are detected, and a complete
  local collection says it is ready to play.
- Windows user installation and desktop-shortcut script; Linux desktop registration;
  both Mac architectures keep an explicit experimental / physical-Mac-untested status.
- Mac bundles place the font, translations and offline guides in the Cocoa
  Resources directory used by SDL; the strict portable check verifies they load.
- Runtime/controller assertions and 240 ROM-free interface captures validate the
  localization and import changes. Every portable package includes all ten languages.
- Guard a pinned-core header probe when loading tiny 32 KiB cartridges. Padding
  protects the loader without changing the ROM size, checksum or contents.

The SNES simulation and expanded-view coverage retain the documented limits of
0.1.0. This release does not turn the collection into five native decompilations
or translate the commercial cartridge's own game data.

## 0.1.0 — 2026-10-13

Initial six-entry collection, complete Snes9x cartridge simulation, World
loaded-area atlas, observed-terrain views for the other supported ordinary scenes,
controller menus, save/resume/rewind, and four portable platform distributions.
No Nintendo cartridge data or gameplay screenshots were published.
