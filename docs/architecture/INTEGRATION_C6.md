# C6 Integration Architecture

## Chosen frontend
TRACELOOM's integration frontend is native C++20 + SDL3. Godot 4/GDExtension was evaluated but not adopted for this delivery.

### Rationale
- The repository already pins SDL3, has a native SDL application target and CMake/CI on Windows and Linux.
- TLE gameplay remains the authority for World, commands, collisions, mechanisms, Echo playback and TLES persistence.
- An SDL-native UI avoids introducing a second project/build/ABI lifecycle before gameplay is complete.
- Android with SDL3 uses a Java/Gradle wrapper, NDK packaging, touch input and lifecycle validation. The branch includes Android arm64 Release build and x86_64 emulator/touch smoke workflows, but latest Android build/emulator validation remains pending.

## Runtime boundaries
- `traceloom_content`: SDL-free campaign definitions, links and LevelData.
- `tle_gameplay`: authoritative World/Entity/Mechanism/Level/Echo/Save.
- `tle_recording`: deterministic TLER capture/replay.
- `tle_simulation`: existing simulation timeline used by recorder/replay.
- `tle_platform`: SDL window/platform support and existing keyboard adapter.
- `traceloom_game`: SDL renderer, UI state, physical input dispatch, audio presentation, haptics and profile IO orchestration.

The renderer is a read-only projection of World entity positions and mechanism flags. It does not move actors or toggle doors. UI actions enqueue GameplayCommand for the next TLE tick. Presentation animations, synthesized audio and Android haptics do not write into deterministic World state.

## Tick and recording
A fixed presentation accumulator schedules 125 ms gameplay ticks. Input queues commands to `World.Tick()+1`; recorder actions capture the same accepted command/tick. Tracks are rehearsed in a clean LevelData instance. Finalization stores the tape, initializes a fresh world at tick zero, spawns staged Echo controllers and starts live play. EchoSystem schedules replay actions and advances World exactly once per game tick.

## Echo completion semantics
Completed Echoes are stationary enabled actors. This is required for puzzle logic: pressure plates use actor occupancy and remain held after a tape has no commands. Stopped Echoes remain disabled. Save validation accepts legacy disabled Completed actor state or the new enabled state; restoration normalizes Completed to enabled.

## Persistence
- Campaign profile is separate from gameplay TLES.
- Profile is a small fixed-length binary record, versioned and CRC-protected; it is atomically written.
- TLES remains authoritative for saved gameplay World/Echo state and is restored transactionally through existing APIs.
- No rendering, SDL event, audio, haptic or callback state is serialized.

## Platform validation
| Platform | Implementation | Evidence |
|---|---|---|
| Windows | SDL3 frontend, keyboard/mouse, CMake Release package | Debug/Release CI 9/9 on commit `5f929f0`; packaged launch smoke and artifact passed. |
| Linux | SDL3 frontend, keyboard/mouse, CMake Release | Debug/Release CI passed on `5f929f0`. |
| Android | Gradle/NDK wrapper, arm64 Release APK, touch controls, haptics, x86_64 emulator smoke | Initial haptic build failed on wrong SDL header; fixed to SDL_system.h. Latest workflow attempts failed before steps/logs were available, so corrected APK/emulator is unverified. No physical-device test. |

## Decisions and residual risks
See ADR-0009. This frontend is intentionally a direct SDL presentation layer, not a second gameplay engine. Typed recording, Android release signing, clean-machine packaging, authored audio, physical Android validation and human playtest balance remain future work.
