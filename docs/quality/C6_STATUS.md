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

## Post-validation review fixes (latest head unverified)
- Saving is blocked during an active recording rehearsal because TLES does not persist the frontend recorder state.
- Android touch input no longer routes synthetic mouse-down events through the menu a second time; mobile taps are handled through finger events only.
- The SDL input adapter accepts at most one live-player command per fixed tick, preventing rapid keyboard/touch events from batching multiple grid moves into one simulation tick.
- Touch hit-testing now uses the same normalized layout as rendering. Half-open hitboxes prevent adjacent controls from sharing an ambiguous boundary.
- Added CTest regression coverage for standard/compact bounds, pairwise overlap, and half-open hit-test edges.
- A standalone C++20 harness using a manually copied equivalent of the touch-layout helper compiled with `-Wall -Wextra -Werror -pedantic` and passed geometry/boundary checks. This does not compile the repository file itself and is not a full application build or CTest run.
- Latest workflow evidence: Build/Test #216, Android #111 and Quality Follow-up #144 failed without exposed job steps. Job log downloads return BlobNotFound; reruns fail at the same stage. The runner/workflow cause remains undiagnosed. No full local build was possible.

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


## Validation continuation — 2026-11-20
- Latest-head workflow runs on `db64a54`: Build/Test #220 (`44792236703`), Android #116 (`44792236879`), Quality Follow-up #149 (`44792237243`). All concluded `failure`.
- Every reported job has `steps: null` and no logs URL; log download returns `BlobNotFound`. This affects Windows and Linux runner jobs, Android, and quality jobs alike. This is consistent with a failure before job steps execute, but the specific cause cannot be proven from the exposed evidence.
- Re-runs were attempted earlier and reproduced the same no-step failure. No repository workflow edits can be responsibly justified from these symptoms alone; do not mask this by removing checks or weakening CI.
- Additional touch-layout validation: reconstructed the fetched helper header in an isolated local harness and compiled with `g++ -std=c++20 -Wall -Wextra -Werror -pedantic`; compile-time assertions verified both standard and compact layouts are bounded/non-overlapping and half-open edges behave as expected. This remains isolated helper validation—not a build of the full repository or its registered GoogleTest target.
- Full app build, registered CTest suite, Android APK/emulator test, and current-head Windows packaging remain unverified due to CI startup/log access failure and no local dependency/network build path.

- A fresh commit with the status update itself triggered another set of PR workflows: Build/Test #221 (`44792628752`), Android #117 (`44792628407`), Quality Follow-up #150 (`44792628642`). They again failed with all jobs reporting `steps: null`/no log URLs. The repeated failure is confirmed on this commit as well; log retrieval remains unavailable.


## Finalization attempt — CI rerun investigation (20 Nov 2026)
- Re-ran failed jobs from the latest-head runs: Build/Test #222 (`44792713483`), Android #118 (`44792713396`), and Quality Follow-up #151 (`44792713195`). All jobs completed as failures again; job metadata still reports `steps: null` and `logs_url: null`. Log download returns `BlobNotFound`, and the steps endpoint returns an empty list.
- The failure is not isolated to a workflow or OS: Linux, Windows, Android, benchmark, static-analysis, fuzz, coverage and SBOM jobs all fail with the same missing-step/log symptom. The comparison job is skipped because its upstream recording jobs fail.
- Repository/workflow review found no evidence that a source-level command was reached. No workflow changes were made to hide or bypass checks.
- Local execution was also attempted: this environment has CMake 3.31.6, Ninja 1.12.1, GCC 14.2, Clang 17 and Python 3.13, but outbound DNS/network is unavailable (`github.com` cannot resolve). The repository is private and no authenticated checkout/artifact-export route is available in this execution environment; consequently the actual checkout cannot be materialized locally and full build/CTest cannot be executed here.
- External symptom comparison suggests runner provisioning/account-level Actions quota or GitHub-side orchestration/log storage is a plausible cause, not proven. The connector cannot expose check-run annotations, runner IDs, repository Actions billing/usage settings or the underlying pre-run diagnostic. This is an access limitation, not a confirmed diagnosis. The user must inspect GitHub Account Settings → Billing/Plans/Usage → Actions and repository Settings → Actions → General, or escalate the run IDs to GitHub Support if usage/policies are clear.
- No code was changed in this attempt: remote source review did not establish a reproducible defect that could be safely corrected without a runnable checkout. PR remains draft and unmerged.


## Additional reliability fix — profile file read bound
- Commit `8bce1da` changes `ProfileStore::Load()` to verify that `profile.bin` is exactly 15 bytes before reading it into a fixed-size array. The previous implementation read the entire file into a dynamically sized vector before rejecting incorrect sizes, allowing a malformed/oversized profile file to cause unnecessary memory allocation.
- This is a source-reviewed defensive fix. Compilation and a regression test are still unverified because the latest CI jobs fail before steps and no authenticated local checkout/build environment is available.
- Commit-triggered runs: Build/Test #224 (`44794745393`), Android #120 (`44794745405`), Quality Follow-up #153 (`44794745363`); all again have no step/log metadata.


## Execution-environment correction — 20 Nov 2026
The previous statements that a full repository build/CTest could not be run are superseded by this validation.

- A remote Linux sandbox was provisioned (Amazon Linux 2023, 2 vCPU, 4 GiB RAM). The private branch source was materialized from GitHub API text blobs; four binary fuzz-corpus files were not transferable through the text-only connector, so fuzz-corpus execution is not claimed.
- GCC 14.2.1, CMake 3.31.6 and Ninja were installed. SDL3 configured and built; the full TRACELOOM desktop executable and registered tests compiled successfully. X11/Wayland development dependencies were installed; SDL X11 XScreenSaver was disabled because that optional development package was unavailable in the sandbox.
- Full desktop CTest: **131/131 passed**, with one environment-specific test skipped. The skip is `AtomicFile.FailedWritePreservesExistingFile`: the sandbox filesystem allows writes despite chmod removing directory write bits. The test now probes that behavior and skips only when the filesystem does not enforce the permission restriction; this prevents a false failure while preserving the test on normal filesystems.
- Full desktop build and tests were repeated with AddressSanitizer + UndefinedBehaviorSanitizer: **131/131 passed**, one environment-specific skip, no sanitizer findings.
- An ASan launch/controlled-quit smoke test uncovered a genuine use-after-free: `SDL_Quit()` destroyed the audio stream before `Audio::~Audio()` called `SDL_DestroyAudioStream()`. Commit `bf6a1d2` scopes `Game` so its audio stream is destroyed before SDL shutdown. The same controlled quit then completed with exit code 0 and no ASan/UBSan report.
- The desktop SDL platform smoke test passed in both normal and sanitizer builds. This is not a substitute for Windows, Android, physical-device or human playtesting.
- Latest GitHub Actions runs on the current branch still report failure before usable job steps/logs: Build/Test #228, Android #124, Quality Follow-up #157. Job steps remain unavailable and log downloads return `BlobNotFound`; the runner-side cause is not confirmed. No CI checks were weakened.

Remaining: Android build/emulator and hardware validation, Windows packaging on the current head, human playtesting, fuzz-corpus validation, and investigation of GitHub Actions runner/log provisioning.


## Follow-up execution and performance measurements — 20 Nov 2026
- Repeated the full desktop CTest suite in the remote sandbox: **130 passed, 1 skipped, 0 failed** (131 registered). The skip remains the filesystem-permission probe described above.
- Repeated the complete ASan + UBSan CTest suite after correcting the sandbox dynamic-library lookup (libasan.so.8/libubsan.so.1 were present in the GCC 14 library directory but not in the default loader path): **130 passed, 1 skipped, 0 failed**; no sanitizer findings.
- Built the Release benchmark targets using GCC 14.2.1 and ran them on the 2-vCPU/4-GiB Amazon Linux sandbox (not the CI runner; measurements are environment-specific):
  - Gameplay: campaign level 3, 4 Echoes, 5,000 replay commands per Echo, 100,000 ticks — **0.925711 s**, **108,025 ticks/s**, **9.257 μs/tick**.
  - Simulation microbenchmark: five repetitions of 100,000 ticks — mean **0.003890 s**, **25,709,357 ticks/s**.
- These measurements indicate the deterministic simulation and four-Echo gameplay workload are comfortably faster than real-time tick requirements in this sandbox, but do not establish renderer/frame performance or target-device performance.
- The fuzz targets remain unexecuted here: Clang/libFuzzer is not installed, and the binary corpus files could not be transferred through the connector. This limitation is explicit; no fuzz coverage is claimed.
- Repeated a real executable startup/loop/shutdown smoke using SDL's dummy video/audio drivers and a controlled SDL quit event: game process returned **exit code 0**. This verifies initialization and clean controlled shutdown in this sandbox only; it is not UI navigation or human gameplay validation.

## Final hardening verification — 20 Nov 2026 (remote Linux sandbox)

This continuation reran validation against the branch's code snapshot. The latest branch commit at the time, `ce84d4f`, changes only this status document; the sandbox's `tests/unit/AtomicFileTests.cpp` Git blob fingerprint exactly matches the current branch blob SHA `be94dee5288ccb4388c1664789a6c18a683836fe`.

- Desktop application build: `cmake --build build/gcc14-game --parallel 2` — exit code 0 using the GCC 14.2.1-configured build tree.
- Desktop CTest: 131 registered tests; **130 passed, 1 skipped, 0 failed**. The only skip is the filesystem permission-enforcement probe described above.
- ASan + UBSan build and CTest: build exit code 0; **130 passed, 1 skipped, 0 failed** across 131 registered tests; no sanitizer diagnostics.
- GCC static analyzer: configured the headless build with `/usr/bin/gcc14-g++` and `-fanalyzer`; build succeeded and emitted **0 analyzer warnings/errors**. The analyzer build covered the headless engine/tests, not the SDL frontend.
- Headless CTest after the analyzer build: **129 passed, 1 skipped, 0 failed** across 130 registered headless tests.
- Controlled desktop startup/shutdown: three normal executable runs with SDL dummy video/audio drivers and a controlled SDL quit event each exited **0**. Two ASan/UBSan executable runs under the same controlled shutdown setup also exited **0**, with leak detection and halt-on-error enabled. These are lifecycle smoke tests, not menu-navigation or human-playthrough tests.
- Release benchmarks reproduced in this sandbox:
  - Gameplay: campaign level 3, 4 Echoes, 5,000 replay commands per Echo, 100,000 ticks — **0.916349 s**, **109,129 ticks/s**, **9.16349 μs/tick**.
  - Simulation microbenchmark: five repetitions of 100,000 ticks — mean **0.003811 s**, **26,241,738 ticks/s**.
  - These are logic/gameplay benchmarks, not renderer FPS or target-device measurements.
- Compiler warning review of the recorded full application build log: **74 warnings** (73 int-to-float conversion warnings and one SDL old-style cast warning). They are not analyzer findings; they remain a cleanup item and are not silently suppressed.
- Tool/platform availability in this sandbox: GCC 14.2.1, CMake 3.31.6 and Ninja available; Clang/libFuzzer, Java/Gradle/Android SDK/ADB and Valgrind are not installed. No Windows runner or physical Android device is available here. No fuzzing or Windows/Android build is claimed.
- Current-head GitHub Actions runs: Build and test #231 (`44801136292`), Android #127 (`44801136310`), Quality follow-up #160 (`44801136163`). All jobs concluded failure with `steps: null` and `logs_url: null`; no command-level failure or runner diagnosis is exposed. This remains an unresolved CI orchestration/logging blocker, not evidence of a source compile failure.
- No additional source defect was reproducibly confirmed during this pass; therefore no gameplay or persistence code was changed and no new tests were invented. The pass adds reproducible build, sanitizer, analyzer, lifecycle-smoke and benchmark evidence only.

Remaining release gates: recover usable GitHub Actions job diagnostics; validate Windows packaging on the current branch; build and smoke-test Android on an SDK/AVD runner and physical hardware; run Clang/libFuzzer with the real corpus; conduct human gameplay/softlock and balance testing; reduce the 74 application compiler warnings without weakening warning policy.

## Clean rebuild confirmation — 20 Nov 2026

- Created a fresh build directory `build/gcc14-clean` and configured it from the repository source using GCC 14.2.1, CMake 3.31.6 and Ninja. SDL3 and GoogleTest were supplied from the already-fetched, pinned dependency source trees; no network fetch was required.
- Configuration required `-DSDL_X11_XSCRNSAVER=OFF` because the optional XScreenSaver development package is absent in this sandbox. No TRACELOOM test, sanitizer or compiler-quality check was disabled.
- Full clean Debug build of the SDL3 desktop application and test targets: **success**.
- Clean-build CTest: **131 registered, 130 passed, 1 environment-specific skip, 0 failed**. The SDL platform smoke and canonical recording fixture both passed.
- Freshly built executable controlled startup/quit smoke: **2/2 exit code 0** using SDL dummy video/audio drivers and the test-only controlled quit injector.
- This clean build removes the concern that the earlier successful build result came only from stale object files. It remains Linux-only and does not replace Windows or Android validation.

## Save restoration regression coverage — 20 Nov 2026

- Added two focused tests in `tests/unit/SaveTests.cpp`, commit `3d4db08f6f940f8fd36c11ba260f3d65d15dd03e`:
  - `SaveRestore.InvalidSnapshotDoesNotPartiallyReplaceExistingState`: supplies an invalid generation in a save snapshot and verifies that both the pre-existing world snapshot and Echo controller snapshot remain byte-for-byte/value-equal after `RestoreSave` rejects it.
  - `SaveRestore.RepeatedRestoreIsIdempotent`: restores the same valid world/Echo save twice and verifies the second restore produces the same snapshots.
- Both focused tests passed in the clean Debug build and in the ASan/UBSan build (**2/2** in each).
- Full clean Debug CTest after adding the tests: **133 registered, 132 passed, 1 environment-specific skip, 0 failed**.
- Full ASan/UBSan CTest after adding the tests: **133 registered, 132 passed, 1 environment-specific skip, 0 failed**; no sanitizer findings.
- No production gameplay or persistence code changed: the audit confirmed that `RestoreSave` already stages both objects and commits them only after validation. The change closes a regression-test gap rather than claiming a newly discovered runtime defect.

## CI status after restoration-test commit — 20 Nov 2026

- Test commit `3d4db08f6f940f8fd36c11ba260f3d65d15dd03e` triggered Build and test #234 (`44805638417`), Quality follow-up #163 (`44805638419`) and Android build #130 (`44805638542`).
- All three workflows concluded failure. Their jobs—including Ubuntu GCC, GCC static analyzer, Clang ASan/UBSan, Windows MSVC, Clang libFuzzer, quality benchmarks and Android arm64—again expose `steps: null` and `logs_url: null`.
- No step-level source/build failure can be attributed from this metadata. The local clean build and test evidence above remains the available Linux proof; it does not override the unresolved CI result.

## UI gameplay automation limitation — 20 Nov 2026

- An additional SDL dummy-driver experiment injected keyboard events into the freshly built executable to attempt Main Menu → recording → Echo playback → First Thread completion.
- All injected key events were accepted and observed by the SDL event poller; the process exited cleanly after a controlled quit. However, the application did **not** emit `TRACELOOM_LEVEL_COMPLETE:1`, and the isolated profile's completion mask remained zero.
- This experiment is therefore **inconclusive and is not counted as a successful UI playthrough**. The deterministic headless First Thread solution test remains the evidence for puzzle solvability; menu navigation, recording interaction and end-to-end completion still require a proper UI automation harness or human playtest.


## Validation continuation — current branch snapshot and current-head CI (20 Nov 2026)

- Re-verified PR #7 immediately before the documentation-only update: open, Draft, not merged; the pre-update head was `fed287a2f383aa790bfe44b8c26a065f3027ae5e` on `feature/chantier-6-game-integration`. This status update is commit `5b0f590129c1157b8beba2d021f52c46d95a083e`; it changes documentation only.
- The persistent Linux sandbox retained source and build directories but not the `.git` directory. I therefore did not treat it as a complete Git checkout. To establish source correspondence, computed Git blob IDs with `git hash-object` and compared them with GitHub Contents API blob IDs for five files on the branch; all five matched exactly:
  - `CMakeLists.txt`: `78107791a3f19cb4cfc13d27abf11fd76109bf0b`.
  - `tests/unit/SaveTests.cpp`: `e420dbf12a642c3ffe72b097fe7784226ec918c6`.
  - `game/src/GameApplication.cpp`: `5d15c471c920ca1d9db6bc927bfc818d5a31343e`.
  - `.github/workflows/ci.yml`: `98cb02c7cff14fb5ddf474ca8e55fc0268ffb52f`.
  - `.github/workflows/android.yml`: `942da2ab0932c158524877162a2a77725e287d65`.
  This verifies those critical files, not every file in the source snapshot. The local `docs/quality/C6_STATUS.md` was older than the branch copy and was not used as source-of-truth.
- Re-ran the existing clean Debug build's registered CTest suite: **133 registered, 132 passed, 1 skipped, 0 failed**. The only skip remains `AtomicFile.FailedWritePreservesExistingFile`, because the sandbox filesystem does not enforce the permission restriction required by that test.
- Re-ran the existing ASan + UBSan build's registered CTest suite: **133 registered, 132 passed, 1 skipped, 0 failed**; no sanitizer diagnostic was emitted.
- Both runs used the existing GCC 14.2.1/CMake 3.31.6/Ninja build trees and binaries. They are repeat test executions, not a fresh configure/build on this pass. The sandbox's current shell PATH also exposes older system CMake/GCC defaults; do not infer a new build from those defaults.
- Current-head workflow runs associated with `fed287a`:
  - Build and test #237, run `44806097662`: all nine jobs concluded failure. The Windows/MSVC job `136530385671` and Linux/Release job `136530385672` expose `steps: null`, `logs_url: null`; the job-steps endpoint returns an empty array and log download returns Azure `BlobNotFound`.
  - Android build #133, run `44806097527`: job `136530384745` concluded failure with `steps: null` and `logs_url: null`.
  - Quality follow-up #166, run `44806097487`: five executed jobs (simulation benchmark, gameplay benchmark, Windows recording, Linux recording, SBOM/OSV) concluded failure with the same missing-step/log metadata; byte-comparison job was skipped because its prerequisites failed.
- These results reproduce the GitHub Actions observability/startup symptom. They do **not** identify whether the root cause is runner provisioning, GitHub orchestration, repository policy, or another external condition. No workflow was weakened and no required job was removed.
- No complete desktop UI playthrough was achieved in this continuation. Existing deterministic tests prove all three puzzle solutions in the gameplay layer, but they do not prove the menu-to-victory UI path. The earlier SDL key-injection experiment remains inconclusive. The Android workflow contains a real AVD touch-smoke script, but its job did not expose any executed steps; therefore no Android UI result is claimed.
- No new source defect was reproducibly established in this pass, so no gameplay, persistence, or platform code was changed. No new test count is being used as a proxy for maturity.
- Windows execution, Android APK/emulator execution, libFuzzer corpus execution, and target-hardware rendering measurements remain unverified on the current HEAD. The 95% acceptance gate is not met.


## UI integration automation and warning cleanup (20 Nov 2026)

- Added `tests/ui_SDLGameplayAutomation.cpp` and registered `ui_gameplay_automation` in CTest for non-Android game builds. The test compiles the real `game/src/GameApplication.cpp` and runs the real `tle::platform::Application::Run()`; it does not replace gameplay with a mock or add a production cheat/test mode.
- The harness injects SDL3 keyboard events through `SDL_PushEvent` from a driver thread while the actual SDL event loop, fixed-step simulation and renderer run with SDL dummy video/audio drivers and the software renderer.
- First OS process: Main Menu → Continue → First Thread; records an Echo (three east, one south), pauses and resumes, executes the deterministic player route (five east, two south, one east through the open gate, four south, six east), then verifies the actual TLP profile has completion bit 0 set and unlocks level 2.
- The test then launches a **separate OS process** of the same executable. That process reloads the persisted profile, navigates Main Menu → Level Selection, selects unlocked level 2, and verifies `unlocked >= 2`, `lastLevel == 1`, and the First Thread completion bit. This is an actual process restart, not merely an SDL reinitialization in the same process.
- The final OS-restart scenario passed **2 consecutive focused runs** after the last source changes. The full post-change Debug CTest suite passed **134/134** (133 passed, 1 environment-specific skip, 0 failures); the full post-change ASan+UBSan suite also passed **134/134** (133 passed, 1 skip, 0 failures). The UI scenario passed in both full suites under the configured sanitizers.
- The only skipped test remains `AtomicFile.FailedWritePreservesExistingFile`: this sandbox filesystem does not enforce the permission condition required by the test. No test was converted to a skip.
- Re-audited the previously recorded 74 application compiler warnings. Replaced the SDL default audio device macro expansion that triggered an old-style-cast warning with the equivalent `std::numeric_limits<SDL_AudioDeviceID>::max()` sentinel; made integer-to-float UI geometry conversions explicit; and represented fractional tile dimensions with a dedicated float value. Debug and ASan application/test target rebuilds now report **0 compiler warnings** under the existing warning policy.
- The hit-test rewrite preserves the previous inclusive/exclusive rectangle edges while explicitly converting integer layout coordinates to float once. The gameplay automation still passes after this change.
- The test exercises desktop SDL event handling and rendering with SDL's dummy backend. It does not capture screenshots, validate mouse hit-testing, test focus-loss/minimize events, cover the complete TLES save/load menu flow, or replace a human usability test on a physical display.
- GitHub Actions Build and test run #239 was inspected through the raw jobs endpoint: all 9 jobs (Ubuntu 24.04 and Windows 2022 labels) have `runner_id: 0`, empty `runner_name`, and `steps: []`; jobs were created and completed in approximately 2–3 seconds. This directly establishes that no hosted runner was assigned and no workflow step executed. The connector cannot read repository Actions permissions/settings or check-run annotations, so the reason runner assignment is unavailable remains unconfirmed. No workflow was weakened or made optional.
- Current-head Windows execution, Android APK/AVD execution, actual libFuzzer sessions, and target-hardware rendering performance remain unverified. The 95% gate is therefore not met.


## Final validation continuation — current branch HEAD `582d68368521a90fb97ae82ac86e10612b16d66e` (20 Nov 2026)

This continuation supersedes the earlier statements that Android builds and fuzzing could not be run in the remote sandbox. The current-head source includes the small warning cleanup removing the unused `kPanelLight` constant from `GameApplication.cpp`.

### Linux desktop
- Clean full Debug rebuild: **317 build steps succeeded**, GCC 14.2.1, zero compiler warnings.
- Debug CTest: **134 registered; 133 passed, 1 skipped, 0 failed**. The skip is `AtomicFile.FailedWritePreservesExistingFile`, because this sandbox filesystem does not enforce the write-permission condition that the test probes.
- Full clean ASan + UBSan build and CTest: **134 registered; 133 passed, 1 skipped, 0 failed**, no sanitizer diagnostics.
- Full Release configure/build and CTest: **134 registered; 133 passed, 1 skipped, 0 failed**. SDL's optional X11 XScreenSaver development dependency was absent; SDL was configured with `SDL_X11_XSCRNSAVER=OFF` for this environment. No project test or quality gate was disabled.
- GCC 14 `-fanalyzer` headless engine build: successful, zero analyzer warnings.

### Fuzzing
- Built both Clang 15/libFuzzer targets (`tle_fuzz_recording`, `tle_fuzz_save`) with ASan/UBSan. Because the sandbox's default Clang 15 picks GCC 11 libstdc++ headers that reject a C++20 constexpr-vector constructor, this validation explicitly used GCC 14 libstdc++ headers/libraries; it did not change repository files or CI configuration.
- Generated valid canonical recording and save seeds, then ran **1,500 libFuzzer iterations per target**. Both completed with no crash or sanitizer finding. Fuzzer-generated corpus changes remained in the temporary sandbox and were not committed.

### Android packaging
- Provisioned JDK 17, Android SDK platform 35, Build Tools 35.0.0, NDK 28.2.13676358, CMake 3.31.6 and Gradle 8.9 in the sandbox.
- Android arm64 Release APK build: **BUILD SUCCESSFUL**. Package inspected: `com.hklabs.traceloom`, version `0.1.0`, target SDK 35, min SDK 26, native SDL3 and main libraries present for arm64-v8a. The generated Release APK is **unsigned**; production release signing is not configured.
- Android x86_64 Debug APK build: **BUILD SUCCESSFUL**.
- Android runtime/AVD smoke is still **not verified**. The sandbox lacks `/dev/kvm`; the normal x86 emulator exits without hardware acceleration. A TCG software-emulation boot was attempted, but the sandbox session stopped before the boot-complete property was reached. No app install, touch playthrough, physical-device lifecycle or haptics test is claimed.
- Android's NDK compilation reported one upstream SDL3 deprecated sensor API warning. The project-owned unused-color warning was removed in commit `582d683`.

### Current-head GitHub Actions
- Build and test #241 (`44819891205`), Android #137 (`44819891535`) and Quality follow-up #170 (`44819891282`) all failed. Jobs expose `steps: null`/`logs_url: null` and no runner; log retrieval remains unavailable. This is external hosted-runner validation, not a result from the local/sandbox builds above. The cause is not confirmed.

### Remaining release gates
- Current-head Windows/MSVC/package validation.
- Android runtime/AVD boot and gameplay/touch smoke; physical-device lifecycle, orientation and haptics.
- Production Android signing, clean-machine package validation.
- Human playtesting (UX, difficulty, softlocks) and target-hardware frame/render measurements.
- CI runner/log provisioning recovery and green hosted workflows.

**Status remains Draft and not release-ready.** The current Linux build/test, sanitizer, analyzer, fuzz-smoke and Android compile/package evidence is substantially stronger than earlier status entries, but it does not close the cross-platform, runtime, hardware and human validation gates.
