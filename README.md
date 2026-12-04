# TRACELOOM

**TRACELOOM** is a deterministic 2D puzzle game built on TLE, a modular C++20 engine.

> **Development status:** C1–C5 are merged into `main`. C6 (PR #7) is open as a Draft and has a detailed Linux sandbox validation report in its PR description; hosted Actions currently fail before exposing runner steps/logs (root cause unresolved; GitHub Status reports Actions operational). C7–C16 are stacked Draft PRs with campaign/features implemented and route/source reviews, but **their builds and tests have not been executed**. C17 audits the integration chain and corrects CI branch triggers; C18 extracts the profile codec and adds migration/corruption unit tests (execution pending). Android runtime/physical-device and human playtesting remain release gates.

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

Echo recordings use TLER v1 ValueDelta payloads as a compatibility envelope: movement uses compact action codes, while new interactions also persist the resolved target EntityId. Legacy untargeted interaction tapes remain readable; a future typed gameplay command schema can replace this bridge.

## CI & Quality
- **C1–C5 baseline:** 119 tests and quality gates were passed on the merged baseline.
- **C6 (#7):** PR description reports a Linux sandbox Debug/Release build, 133 passing tests + 1 environment skip, ASan/UBSan, GCC analyzer, fuzz smoke and Android APK builds. Android runtime/physical-device checks remain unverified. Hosted Actions on current C6 head failed before runner steps.
- **C7–C16 (#8–#18):** deterministic solution tests and source/route reviews were added, but these branches have no verified build/test execution yet.
- **C17:** found that CI's PR trigger only targeted `main`, so stacked PRs targeting feature branches were not eligible for the configured workflows. Trigger configuration is being corrected; see `docs/quality/STACKED_PR_AUDIT.md`.
- No current campaign-head green CI result is claimed.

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


## C17 — Integration audit

- Audited the stacked PR chain (C6–C16) and integration order.
- CI now triggers for pull requests to any base branch and feature branch pushes.
- Corrected the repository status and recorded release/integration gates.
- **Open blockers:** run C18 profile codec tests; full C7–C16 head build/test; campaign playtesting; Android runtime/signing.
- See `docs/quality/STACKED_PR_AUDIT.md` and `docs/quality/C17_STATUS.md`.


## C18 — Profile persistence hardening

- Extracted the profile binary codec from SDL-dependent application code into a standalone content module.
- Added automated coverage for v2 round-trip, legacy v1 migration, 16-bit completion mask, CRC failures, malformed lengths, invalid flags and bounds.
- The application now delegates profile encode/decode to the codec; legacy profiles are migrated in memory and saved in v2 on the next save.
- Test execution is pending CI recovery; no build/test pass is claimed.
- See `docs/quality/C18_STATUS.md`.


## C19 — PARALLAX (implementation pending validation)

- Chapter 11 expands the campaign with a three-stage route: an Echo-held pressure plate, a second Echo-only relay beyond the first crossing, and a final player-operated switch.
- Profile v2 already supports 16 chapter completion bits; this level requires no profile format change.
- Added deterministic route coverage and raised campaign catalog validation to eleven levels. Chapter Select now uses width/height-aware compact/expanded geometry, consistent hitboxes, and automatic scrolling for short viewports. Build/test/runtime validation remains pending.
- See `docs/gameplay/GDD_C19_PARALLAX.md` and `docs/quality/C19_STATUS.md`.


## C20 — LAST THREAD (implementation pending validation)

- Campaign finale, Chapter 12, combines Echo-operated switch, Echo-only relay, and final player-operated switch in a sequential three-gate route.
- Added catalog count and deterministic full-route coverage; no new engine rules or profile-format changes.
- Static review only. Build/test/runtime and playtest remain unverified.
- See `docs/gameplay/GDD_C20_LAST_THREAD.md` and `docs/quality/C20_STATUS.md`.


## C21 — Onboarding & Tutorial (implementation pending validation)

- Main menu adds optional **HOW TO PLAY** with five concise pages covering the objective, recording, persistent Echoes, switches, and layered puzzle planning.
- Keyboard, pointer, and mobile touch navigation; tutorial can be revisited and does not auto-interrupt.
- No simulation, campaign, or save-format changes. Source review only; build/runtime/usability checks pending.
- See `docs/gameplay/GDD_C21_ONBOARDING.md` and `docs/quality/C21_STATUS.md`.


## C22 — Balance & Difficulty Audit (evidence-gated)

- Audited the 12-chapter progression and identified a potential structural repetition risk in chapters 9–12; this is a hypothesis pending player testing.
- Added provisional pacing tiers, blind-playtest protocol, measurements, and diagnostic thresholds.
- No puzzle geometry changed without playable build and playtest evidence. Build/test/runtime validation remains unverified.
- See `docs/quality/C22_BALANCE_AUDIT.md` and `docs/quality/C22_STATUS.md`.


## C23 — Game Feel (implementation pending validation)

- Reviewed existing input tones, haptics, mechanism pulses, Echo/recording and victory feedback.
- Blocked simulation commands now add a distinct low-volume rejection tone alongside the transient message and haptic.
- No camera shake or simulation timing changes; tile readability and determinism prioritized.
- SDL/audio/device testing remains pending. See `docs/gameplay/GAME_FEEL_C23.md` and `docs/quality/C23_STATUS.md`.


## C24 — UI/UX Audit (evidence-gated)

- Audited frontend geometry, input paths, responsive layout assumptions, tutorial, settings, modals and chapter navigation.
- Flagged narrow-screen gameplay board/sidebar geometry as the highest-priority responsive risk; also recorded HUD width-mode, options label collision and touch-target verification.
- Added a viewport/input acceptance matrix. No speculative visual rewrite or gameplay change made before a rendered baseline is available.
- Static source review only; build, screenshots, device and usability checks pending. See `docs/quality/C24_UI_UX_AUDIT.md` and `docs/quality/C24_UI_ACCEPTANCE_MATRIX.md`.


## C25 — Responsive Gameplay UI (implementation pending validation)

- Added a compact gameplay HUD and centered board fitting on narrow/short viewports (width < 960 or height < 640).
- Wide HUD/sidebar retained; board fit now uses both available dimensions.
- Android touch controls use the same compact breakpoint for layout and hit testing, with bottom space reserved for controls.
- Simulation and persistence behavior unchanged. Source review only; build/runtime/device validation pending. See `docs/quality/C25_RESPONSIVE_GAMEPLAY.md` and `docs/quality/C25_TEST_CHECKLIST.md`.
