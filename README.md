# TRACELOOM

**TRACELOOM** is a deterministic 2D puzzle game built on TLE, a modular C++20 engine.

> **Development status:** C1–C5 are integrated. C6 adds an SDL3 native playable frontend, three puzzle chapters, recording and multi-Echo cooperation, progression, per-level TLES saves, menus/options, touch controls and Android packaging. C6 current-head CI, Android emulator touch playthrough and Windows package checks are pending; no release-ready or physical-device validation is claimed.

## Technology
- C++20, CMake 3.25+, Ninja / Visual Studio 2022
- SDL3 platform window and keyboard
- GoogleTest / CTest
- GitHub Actions: Windows/MSVC and Ubuntu/GCC Debug/Release, headless, Clang sanitizers, fuzz smoke and GCC static analysis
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
- Main menu, level select, options, credits, gameplay HUD, pause, victory flow
- Three handcrafted TLE LevelData puzzles with progression and unlocks
- Rehearsal recording, staged tracks (up to four), concurrent Echo playback
- Completed Echoes remain enabled and stationary so pressure plates stay held
- Procedural original tile/actor/mechanism graphics, pixel UI, four original synthesized themes, ambient/SFX
- Versioned profile plus per-level TLES gameplay save/load
- Restart/load/return-to-menu confirmation prompts; high-contrast mode
- Android touch controls and emulator smoke workflow (validation pending)
- See docs/gameplay/GDD_C6.md and docs/architecture/INTEGRATION_C6.md

## Chantier 4 systems
- bounded grid World and generation-checked entity handles
- deterministic movement, occupancy collision and sorted queries
- switch, door, pressure plate, trigger
- tick/order commands and stable callback phases
- validated level placements
- SDL-free InputMapper, SDL keyboard adapter (W/A/S/D + E)
- GameplayRecorder converts player logical commands into action tapes; Echo actor uses existing Replay and can move/interact
- TLES v1 save/load with CRC, bounded parser and Echo tape persistence

Echo recordings currently encode five action identifiers in TLER v1 ValueDelta payloads; this is an explicitly documented compatibility bridge, not the future typed gameplay command schema. The integrated frontend renders the World, campaign mechanisms and Echo actors; see C6 docs for scope and validation limits.

## CI & Quality
The Chantier 5 PR validation passed all nine jobs: Windows/MSVC and Ubuntu/GCC Debug/Release, 119 headless tests, Clang ASan/UBSan, GCC `-fanalyzer`, engine coverage and 1,500-run TLER/TLES libFuzzer smoke campaigns. Coverage was 91.0% lines, 94.3% functions and 59.2% branches (engine modules, excluding SDL platform code). The GCC analyzer has known libstdc++ allocator warning noise; see the quality report.

Quality docs: `docs/quality/QUALITY_STRATEGY.md`, `TESTING_GUIDE.md`, `VALIDATION_MATRIX.md`, `SECURITY_AUDIT.md`, `FUZZING_GUIDE.md`, `PERFORMANCE.md`, and `docs/architecture/ARCHITECTURE_REVIEW.md`.

## Run the game
Build with a game-enabled preset, then run the traceloom_game executable. Controls: WASD/arrows move, E/F/Space interact, R records/finalizes an Echo track, Esc/P pauses, X requests a restart confirmation, F11 fullscreen. Android uses on-screen directional, interact, record and pause buttons. See docs/engine/GAMEPLAY_C6.md. Android APK: run android-project/scripts/build-android.sh with ANDROID_HOME set; see docs/engine/BUILDING.md. Touch controls are included; lifecycle/background transitions pause gameplay.

## Docs
`docs/engine/BUILDING.md`, `CONVENTIONS.md`, `SIMULATION.md`, `RECORDING_REPLAY.md`, `GAMEPLAY_SYSTEMS.md`, `SAVE_FORMAT.md`, `docs/architecture/FOUNDATION.md`, and `docs/decisions/`.

## License
MIT. See LICENSE; dependencies retain upstream licenses.
