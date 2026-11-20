# C6 Integration Architecture

## Chosen frontend
TRACELOOM's integration frontend is native C++20 + SDL3. Godot 4/GDExtension was evaluated but not adopted for this delivery.

### Rationale
- The repository already pins SDL3, has a native SDL application target, and uses CMake/CI on Windows and Linux.
- TLE gameplay is a deterministic C++ library and can remain the authority for World, commands, collisions, mechanisms, Echo playback, and TLES persistence.
- An SDL-native UI avoids introducing a second project/build/ABI lifecycle before gameplay is complete.
- Android with SDL3 requires a Java/Gradle wrapper, NDK packaging, touch input and lifecycle validation. The branch now includes an Android Gradle project, arm64 APK build, x86_64 emulator build and a scripted touch smoke playthrough; physical-device compatibility is still unproven.

## Runtime boundaries
- traceloom_content: SDL-free campaign definitions, links, and LevelData.
- tle_gameplay: authoritative World/Entity/Mechanism/Level/Echo/Save.
- tle_recording: deterministic TLER capture/replay.
- tle_simulation: existing simulation timeline used by the recorder/replay.
- tle_platform: SDL window/platform support and existing keyboard adapter.
- traceloom_game: SDL renderer, UI state, physical input dispatch, audio presentation, profile IO orchestration.

The renderer is a read-only projection of World entity positions and mechanism flags. It does not move actors or toggle doors. UI actions enqueue GameplayCommand for the next TLE tick. The frontend may animate or synthesize audio, but presentation state is not written into the deterministic World.

## Tick and recording
A fixed presentation accumulator schedules 125 ms gameplay ticks. Input is queued to World.Tick()+1; recorder actions capture the same accepted command/tick. While tracks are rehearsed, a clean LevelData instance is used. Finalization stores the tape, initializes a fresh world at tick zero, spawns all staged Echo controllers and starts live play. EchoSystem schedules replay actions and advances the World exactly once per game tick.

## Echo completion semantics
Completed Echoes are stationary enabled actors. This is necessary for puzzle logic: pressure plates use actor occupancy and must remain held after a tape has no more commands. Stopped Echoes remain disabled. Save validation accepts either the legacy disabled Completed actor state or the new enabled state; restoration normalizes Completed to enabled.

## Persistence
- Campaign profile is separate from gameplay TLES.
- Profile data is a small fixed-length binary record, versioned and CRC-protected; it is atomically written.
- TLES remains authoritative for the saved gameplay World/Echo state and is restored transactionally through existing APIs.
- No rendering, SDL event, audio, or callback state is serialized.

## Platform status
| Platform | Implementation | Evidence |
|---|---|---|
| Windows | SDL3 frontend, keyboard/mouse, CMake Release package | Current-head CI and clean-machine installation pending |
| Linux | SDL3 frontend, keyboard/mouse, CMake Release target | Current-head CI pending |
| Android | Gradle/NDK wrapper, arm64 Release APK, touch controls, x86_64 emulator smoke workflow | Current-head build/emulator CI pending; no physical-device test |

## Decisions and residual risks
See ADR-0009. This frontend is intentionally a direct SDL presentation layer, not a second gameplay engine. Typed recording, release signing, clean-machine packaging, composed audio, physical Android validation, and human playtest balance remain future work.
