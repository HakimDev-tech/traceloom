# C6 delivery status

## Implemented
- Native SDL3 frontend: main menu, chapter selection, gameplay HUD, pause, options, credits, victory and destructive-action confirmation.
- Keyboard navigation and touch back controls are wired; options can be navigated with keyboard.
- Three distinct campaign puzzles. Convergence requires two separately staged Echoes to hold two plates and a live-player switch for a third gate.
- Fixed-step game adapter; TLE World, collision, mechanisms, command execution, Echo playback and saves remain authoritative.
- Recording/rehearsal, up to four staged tracks, concurrent Echoes and persistent completed Echo pressure-plate semantics.
- Rejected tick commands are surfaced to the frontend as temporary action feedback.
- TLES per-level save/load and versioned/CRC/atomic profile persistence.
- Procedural visuals and UI; active plates and Echoes pulse as presentation-only animations.
- Procedural soundtrack/ambient mix and action cues; Android haptics are implemented through SDL3 JNI/Vibrator.
- Windows Release package workflow and Android Gradle/NDK arm64 APK workflow; emulator debug APK and touch-smoke workflow are configured.
- 127 headless CTest tests, including full deterministic solutions for all three campaign levels and an Echo tick rejection-reporting test.

## Architecture
Native C++20 + SDL3 was selected over Godot/GDExtension for this integration; see ADR-0009. TLE remains authoritative for simulation, gameplay and persistence. SDL is a read-only renderer plus command adapter; haptics, audio and animation do not mutate the deterministic world.

## Verified evidence
- Desktop Build and Test workflow: **9/9 jobs passed** on commit `5f929f075052722f115f8d907dbd934d1ab5aabc` (Windows/Linux Debug and Release, packaged Windows launch smoke, static analysis, ASan/UBSan, fuzz smoke, coverage, headless gameplay).
- Headless gameplay CTest: **127/127 passed** on the same commit.
- Quality follow-up: **6/6 passed** on the same commit (Linux/Windows canonical recording, byte comparison, simulation/gameplay benchmarks, SBOM/OSV).
- Gameplay benchmark: four Echoes, 5,000 commands each, 100,000 ticks; 117,500 ticks/s on the CI runner.
- Simulation microbenchmark: mean 34,124,230 ticks/s over five 100,000-tick repetitions on the CI runner.
- OSV report: zero findings for the dependencies enumerated in the generated SBOM. The SBOM does not fully inventory the Android SDK/NDK/Gradle toolchain.
- Windows Release package artifact was produced and the packaged game launch smoke passed. Package contents: executable, SDL3.dll, README, LICENSE and gameplay guide.

## Android validation
- The Android Release build on commit `5f929f0` failed at compile time because the haptic code included the nonexistent `SDL3/SDL_android.h`. This was diagnosed and corrected to `SDL3/SDL_system.h`, which defines SDL3 JNI accessors.
- The branch now also uses RAII for JNI local references.
- Subsequent workflow attempts on the latest branch failed before any job steps/logs were available. Therefore the corrected Android build, emulator boot, touch playthrough and APK artifact are **not yet verified**.
- The AVD provisioning workflow now uses an explicit AVD home/path and captures boot diagnostics; the smoke script exercises Credits/Options/back navigation and First Thread completion. These changes have not yet been executed successfully.
- No physical Android device was available; haptics and lifecycle behavior on hardware remain untested.

## Post-validation review fixes (unverified on latest head)
- Saving is blocked during an active recording rehearsal because TLES does not persist the frontend recorder state.
- Android touch input no longer routes synthetic mouse-down events through the menu a second time; mobile taps are handled through finger events only.
- The SDL input adapter now accepts at most one live-player command per fixed tick, preventing rapid keyboard/touch events from batching multiple grid moves into one simulation tick.
- Android touch input now hit-tests the exact rectangles used to draw the controls, eliminating broad tap regions that could trigger adjacent actions; directional hitboxes were narrowed to remove overlap.
- Touch geometry is centralized as normalized layout data consumed by rendering and touch input. The hit-test uses half-open rectangles so shared boundaries cannot activate two adjacent controls. New headless tests cover compact/standard bounds, overlap, and boundary semantics; added to CTest, execution pending CI recovery.
- A standalone C++20 harness compiling the touch-layout helper with `-Wall -Wextra -Werror -pedantic` passed bounds, pairwise non-overlap and half-open boundary checks. This does not replace the project build or CTest.
- Touch control geometry is now normalized and shared by frontend rendering and touch hit-testing. New headless regression tests check standard/compact layout bounds, pairwise overlap, and hit-test edge semantics; registered in CTest, execution pending CI recovery.
- These fixes are committed after the `5f929f0` CI evidence and have not yet been validated. Latest attempts include Build/Test run 198 and Android run 94 were both rerun; both attempts failed again with no job steps/logs. Quality Follow-up run 127 was also rerun and failed without steps or logs. The latest head includes the touch-layout refactor and regression tests. All three workflows continue to fail before exposing job steps; job-log retrieval returns BlobNotFound. Root cause remains unknown, and no local build was possible in this environment.

## Residual release gaps
- Android build/emulator validation on the latest commit and physical-device testing.
- Human playtesting, difficulty/balance and broader softlock exploration.
- Clean-machine Windows installation (the package launch smoke is on the CI runner).
- Performance/frame pacing measurements on target hardware.
- Audio is synthesized procedurally; no authored recorded soundtrack or separate audio buses.
- No gamepad support, remapping, localization, cloud saves, analytics, achievements or level editor.
- Three compact puzzles only; the campaign is an integration slice, not a commercial-length game.
- Android release APK signing with a release keystore is not configured.

## Verdict
**C6 is integrated and playable on Windows; Android release validation remains incomplete.** Do not claim C6 fully closed or store-ready until the current Android build/emulator smoke and additional human playtesting are completed.
