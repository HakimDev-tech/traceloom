# TRACELOOM

**TRACELOOM** is a deterministic 2D puzzle game built on TLE, a modular C++20 engine.

> **Development status:** C1–C6 form the integrated playable baseline. C7 is in progress on `feature/chantier-7-campaign-expansion`: the runtime catalog has six chapters, Chapters 4–6 are authored, campaign profile/level-select capacity was expanded, and deterministic solution tests were added. C7 changes are not build/test-verified; current hosted CI runs fail before exposing job steps/logs. Android and physical-device release validation remain incomplete.

## Technology
- C++20, CMake 3.25+, Ninja / Visual Studio 2022
- SDL3 platform window and keyboard/touch
- GoogleTest / CTest
- GitHub Actions: Windows/MSVC and Ubuntu/GCC Debug/Release, headless, Clang sanitizers, fuzz smoke, GCC static analysis and coverage
- SDL3 fetched from a pinned upstream commit; no system installation required for full builds

## Architecture
```
engine/
  core/        platform-independent types
  simulation/  deterministic tick kernel
  recording/   TLER capture, codec, replay
  gameplay/    world, entities, collision, mechanisms, levels, Echo, save/load
  input/       SDL-independent physical/logical mapping
  platform/    SDL application and keyboard adapter
game/          campaign content and SDL game frontend
tests/         headless GoogleTest
docs/          architecture, engine formats, ADRs
```
Targets: `tle_gameplay -> tle_recording -> tle_simulation -> tle_core`; `tle_input -> tle_gameplay`; `tle_platform -> tle_core + tle_input + SDL3`. Gameplay/input mapping and persistence do not depend on SDL.

## Build
Windows Debug:
```powershell
cmake --preset windows-debug
cmake --build --preset windows-debug --parallel
ctest --preset windows-debug
```
Linux Debug:
```sh
cmake --preset debug
cmake --build --preset debug --parallel
ctest --preset debug
```
Headless (no SDL configure/build):
```sh
cmake --preset core-tests
cmake --build --preset core-tests --parallel
ctest --preset core-tests
```
Headless preset builds/tests core, simulation, recording, gameplay, input and save/load.

## C6 — integrated game
- Main menu, chapter select, options, credits, gameplay HUD, pause, victory flow and confirmation prompts
- Three handcrafted TLE LevelData puzzles, with dual-Echo Convergence and campaign progression/unlocks
- Rehearsal recording, staged tracks (up to four), concurrent Echo playback
- Completed Echoes remain enabled and stationary so pressure plates stay held
- Procedural original tile/actor/mechanism graphics, pixel UI, pulsing Echoes/plates and feedback on rejected actions
- Procedural music/ambience/SFX, Android touch controls and short JNI haptic feedback
- Versioned profile plus per-level TLES gameplay save/load
- Windows Release package; Android arm64 APK and emulator touch workflow configured (latest Android validation pending)
- See `docs/gameplay/GDD_C6.md` and `docs/architecture/INTEGRATION_C6.md`


## C7 — campaign expansion (implementation pending validation)

- **RELAY:** two Echo-held gates with horizontal/vertical route transition.
- **CROSSFADE:** Echo-held first gate and a live switch in the middle corridor.
- **FOURFOLD:** three Echo-held gates plus a final live-operated switch barrier.
- Profile remains the existing binary format; validation now supports six chapters and six completion bits. Level-select keyboard and pointer selection are campaign-size driven.
- Deterministic full-solution tests were added for Chapters 4–6, alongside six-level catalog validation. These tests have not yet been executed on the C7 branch.
- See `docs/gameplay/GDD_C7_EXPANSION.md`.

## C8 — Puzzle readability & feedback (implementation pending validation)

- The gameplay sidebar now summarizes live mechanism state: active pressure plates, open doors and active switches, as compact counts (e.g. `PLT 1/2 · DR 1/2 · SW 0/1`). Counts are derived from the runtime World, not a second UI state.
- The summary is shown on compact and standard layouts. The compact Echo list is moved below it to prevent overlap.
- This is a small usability pass, not new puzzle mechanics. Source-only review; build and runtime checks not yet performed.
- See `docs/gameplay/GDD_C8_GAME_FEEL.md` and `docs/quality/C8_STATUS.md`.

## C9 — Campaign quality & puzzle progression (implementation pending validation)

- Chapter 3's final switch is now placed after the two plate-gated regions; Chapter 6's final switch is placed after its three plate gates. This makes the intended sequence part of level topology rather than optional prose.
- All six always-visible hints were rewritten from literal command sequences to conceptual, non-spoiler clues.
- Campaign learning-curve intent and level-design acceptance criteria are documented.
- Source-level review only; no build, tests, or playtest performed.
- See `docs/gameplay/GDD_C9_CAMPAIGN_QUALITY.md` and `docs/quality/C9_STATUS.md`.

## C10 — Premium game feel & feedback (implementation pending validation)

- Exit/trigger tile now has a slow breathing beacon outline; activated switches have a cyan pulse to strengthen state readability.
- Chapter completion screen adds chapter position, persistent completion progress, and next-chapter/campaign-complete orientation.
- No new assets or dependencies.
- Source-level only; no build or runtime validation.
- See `docs/gameplay/GDD_C10_GAME_FEEL.md` and `docs/quality/C10_STATUS.md`.


## C11 — UI/UX polish (implementation pending validation)

- Chapter Select cards show explicit `CLEARED`, `AVAILABLE`, or `LOCKED` status, with objective copy constrained to avoid the status column.
- Victory screen selection now highlights only the active action during keyboard/controller-style navigation.
- No gameplay or persistence changes; source-only review, not compiled or runtime-verified.
- See `docs/gameplay/GDD_C11_UI_UX.md` and `docs/quality/C11_STATUS.md`.


## C12 — Echo-only plate mechanic (pending validation)

- Added a pressure plate that activates only while an enabled Echo occupies it; Players cannot hold it.
- FOURFOLD's central plate now uses this mechanic; the HUD and tile visual distinguish it.
- Added gameplay unit coverage and a campaign solution assertion. Tests/build have not been run.
- See `docs/gameplay/GDD_C12_ECHO_PLATE.md` and `docs/quality/C12_STATUS.md`.


## C13 — AFTERIMAGE (implementation pending validation)

- Campaign chapter 7 adds two Echo-only plate gates and a final live-operated switch gate.
- Deterministic full-solution coverage asserts both Echoes hold their gates, the switch opens the final gate, and the exit is reached.
- Profile validation accepts seven unlockable chapters and seven completion bits without changing the existing profile byte layout/version.
- See `docs/gameplay/GDD_C13_AFTERIMAGE.md` and `docs/quality/C13_STATUS.md`.

## Chantier 4 systems
- bounded grid World and generation-checked entity handles
- deterministic movement, occupancy collision and sorted queries
- switch, door, pressure plate, trigger
- tick/order commands and stable callback phases
- validated level placements
- SDL-free InputMapper, SDL keyboard adapter (W/A/S/D + E)
- GameplayRecorder converts player logical commands into action tapes; Echo actor uses existing Replay and can move/interact
- TLES v1 save/load with CRC, bounded parser and Echo tape persistence

Echo recordings currently encode five action identifiers in TLER v1 ValueDelta payloads; this is an explicitly documented compatibility bridge, not the future typed gameplay command schema.

## CI & Quality
- C6 desktop Build/Test workflow: **9/9 jobs passed** on commit `5f929f0`; headless **127/127** tests.
- Quality follow-up: **6/6 passed** on `5f929f0`; canonical Linux/Windows bytes matched.
- Benchmarks: 34.1M simulation ticks/s (microbenchmark mean) and 117.5k ticks/s in the 4-Echo gameplay benchmark on CI runners.
- SBOM/OSV: zero findings for packages enumerated by the generated SBOM (Android toolchain inventory is incomplete).
- Windows package artifact and packaged launch smoke passed. Android compile initially exposed a missing SDL header; fixed in current branch, but latest Actions attempts failed before logs/steps were available.
- C1–C5 baseline: 119 tests and quality gates. C6 initially added eight tests (127 total); the current branch adds three touch-layout regression tests (130 test cases defined). Latest-head execution is pending CI recovery.

Quality docs: `docs/quality/QUALITY_STRATEGY.md`, `TESTING_GUIDE.md`, `VALIDATION_MATRIX.md`, `SECURITY_AUDIT.md`, `FUZZING_GUIDE.md`, `PERFORMANCE.md`, and `docs/architecture/ARCHITECTURE_REVIEW.md`.

## Run the game
Build with a game-enabled preset, then run the traceloom_game executable. Controls: WASD/arrows move, E/F/Space interact, R records/finalizes an Echo track, Esc/P pauses, X requests restart confirmation, F11 fullscreen. Android uses on-screen directional, interact, record and pause buttons; menu touch navigation includes Back, and haptics are enabled. See `docs/engine/GAMEPLAY_C6.md`. Android APK: run `android-project/scripts/build-android.sh` with ANDROID_HOME set; see `docs/engine/BUILDING.md`. Background/focus transitions pause gameplay.

## Docs
`docs/engine/BUILDING.md`, `CONVENTIONS.md`, `SIMULATION.md`, `RECORDING_REPLAY.md`, `GAMEPLAY_SYSTEMS.md`, `SAVE_FORMAT.md`, `docs/architecture/FOUNDATION.md`, and `docs/decisions/`.

## License
MIT. See LICENSE; dependencies retain upstream licenses.


## C14 — SECOND VOICE (implementation pending validation)

- Chapter 8 teaches that Echoes can operate switches, not only occupy plates; the player then completes a second live-switch route.
- Added deterministic campaign solution coverage for Echo interaction and both doors.
- Profile bounds now accommodate eight chapters and completion bits without changing its binary layout.
- See `docs/gameplay/GDD_C14_SECOND_VOICE.md` and `docs/quality/C14_STATUS.md`.


## C15 — RESONANCE (implementation pending validation)

- Chapter 9 combines an Echo-held plate, a second Echo-operated switch, and a final player-operated switch.
- Profile format version 2 expands campaign completion storage to 16 bits and migrates legacy version-1 profiles on load.
- See `docs/gameplay/GDD_C15_RESONANCE.md` and `docs/quality/C15_STATUS.md`.


## C16 — CONTRAPASS (implementation pending validation)

- Chapter 10 adds sequential Echo coordination: an Echo switch opens the first gate, a second Echo holds a plate beyond it, and the player opens the final gate.
- Added a deterministic campaign solution test and ten-level campaign assertion.
- See `docs/gameplay/GDD_C16_CONTRAPASS.md` and `docs/quality/C16_STATUS.md`.
