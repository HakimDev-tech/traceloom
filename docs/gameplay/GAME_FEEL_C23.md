# C23 — Game Feel & Feedback Polish

## Design goals
TRACELOOM is a deliberate, grid-based puzzle. Feedback should clarify causality and reinforce time/memory themes without obscuring the board or compromising deterministic simulation.

## Existing feedback inventory (source review)
- Movement/interact input emits short tones and Android haptics.
- Recording start and Echo creation emit confirmation tones/haptics.
- Door, plate, EchoPlate, Switch, Echo and goal visuals have state colors/outlines; some active mechanisms pulse using SDL time.
- Blocked simulation commands show a transient "ACTION BLOCKED" message and haptic.
- Level completion has a victory theme, tones and haptic.
- Pause/focus loss protects the gameplay state by pausing.

## Delivered in C23
- Rejected/blocked simulation actions now emit a distinct low-frequency, short feedback tone (165 Hz, 75 ms, low strength) in addition to the existing transient message and haptic.
- The feedback is frontend-only and does not alter tick order, command results, recording data, save format, or gameplay state.

## Audit findings / follow-up
- Tone feedback currently fires at input queue time for ordinary move/interact; because simulation resolution happens later, rejected commands can receive both input and rejection feedback. The new low tone intentionally marks rejection; evaluate mix/overlap in runtime.
- Audio synthesis is basic sine-wave feedback; it may sound mechanical. A future pass should evaluate envelope, timbre, mix levels, and event overlap on real speakers/headphones.
- Visual active-state pulses use wall-clock SDL ticks, appropriately outside deterministic simulation, but they need frame-rate, visibility, and high-contrast checks.
- Echo creation/reset is a key emotional beat: consider a restrained visual confirmation and an accessible textual message. Do not add camera shake or flashing without accessibility testing.
- No camera shake added; grid precision and readability take priority.

## Acceptance / playtest checklist
1. Movement and interaction tones are distinguishable but quiet; repeated actions do not become fatiguing.
2. Blocked action feedback is perceptibly distinct without drowning the input tone.
3. Record start, record finish, Echo playback, switch activation, door opening, and level completion are clear without relying on color alone.
4. Active pulses remain subtle, do not flicker, and are visible in high-contrast mode.
5. Touch users receive equivalent feedback; haptics are optional and never required to understand the event.
6. Screen-reader/accessibility options are considered; critical state is conveyed by text or shape as well as color.
7. No effects obscure the tile grid, change the logical tick, or affect recording determinism.

## Validation status
- Source edit and static review only.
- C++ compilation, unit tests, SDL runtime/audio device, Android haptic device and playtesting not run.
- The PR CI infrastructure issue remains unresolved; do not interpret this as a verified sound improvement.
