# TRACELOOM — Presentation Architecture and Visual System

**Status:** target architecture for the reboot.  
**Rendering backend:** SDL3 retained.  
**Principle:** presentation reads gameplay state; it never owns or mutates simulation truth.

## 1. Visual thesis

**A quiet machine built to remember movement.**

TRACELOOM should feel like an abandoned precision instrument: architectural, tactile, restrained and legible. The world is a designed facility, not a debug grid dressed in colors.

### Art direction

- Environment: brutalist research archive with human-scale rooms, heavy thresholds, observation glass, rails, recessed consoles and suspended machinery.
- Camera: orthographic top-down with subtle 3/4 depth cues. Gameplay geometry remains grid-aligned and unambiguous.
- Materials: matte graphite stone, worn dark metal, pale ceramic, smoked glass and small areas of warm copper.
- Lighting: broad low-contrast ambient field plus localized pools around objectives. Avoid bloom-heavy neon.
- Player: compact but expressive operator silhouette with a warm present-tense light source.
- Echo: recognizable translucent double silhouette with a thin temporal contour and restrained trailing imprint. Shape and motion differentiate it even in monochrome.
- Mechanisms: distinct silhouettes for pressure receiver, rotary switch, relay gate, signal conduit and archive terminal.
- Environmental storytelling: the facility changes as systems are restored; lights, rails and doors produce readable state changes.

### Initial semantic palette

| Token | Role | Value |
|---|---|---|
| world.void | deepest background | #0B1015 |
| world.structure | walls/architecture | #17212A |
| world.floor | primary floor | #27333A |
| world.floor.alt | secondary floor | #303D43 |
| ui.surface | interface panels | #151E25 |
| ui.text | primary text | #E8E4D9 |
| ui.muted | secondary text | #A4B0B2 |
| state.present | live operator | #D39A57 |
| state.echo | temporal actor | #8BCBD0 |
| state.active | mechanism active | #B8C9A4 |
| state.blocked | blocked/error | #C87968 |

Color is never the sole state signal. Critical mechanisms also use shape, label, animation or position.

## 2. UI principles

- The game world is the primary visual surface; HUD is a quiet instrument panel.
- One dominant action per screen.
- Strong typographic hierarchy; avoid tiny bitmap labels and all-caps paragraphs.
- Use spacing and alignment rather than nested rounded cards.
- No generic gradients, glassmorphism, oversized pill buttons, decorative charts or constant glow.
- Motion communicates cause and effect: recording begins, Echo appears, switch changes, gate opens, objective completes.
- Hover, focus, pressed, disabled and selected states are distinct and keyboard accessible.
- Reduced motion and high contrast are first-class settings.
- Arabic RTL changes alignment, reading order, navigation order and punctuation handling.

## 3. Screen map

### Main menu
- Left: wordmark, concise premise and primary action.
- Right: live miniature room composition showing one operator and one Echo performing complementary actions.
- Primary actions: Continue, New Run, Level Archive, Options.
- Credits and quit are secondary.
- Avoid a full-screen stack of generic panels.

### Level archive
Show a curated set of sectors as an architectural map. Each unlocked sector communicates its unique puzzle idea and completion state. The first vertical slice contains three rooms only.

### Gameplay HUD
- Top rail: sector identifier and one-line objective.
- Instrument strip: Echo roster, track count/capacity, each Echo state (replaying, complete, failed).
- Contextual input hint for the next useful action.
- World-space: objective target, mechanism state and actor affordances.
- No permanent full control legend, debug tick counter or redundant mechanism count.

### Echo management
Each committed Echo gets a stable track identity. Show its current state and contribution. Undo-last-take is explicit. Do not build a complex DAW-like timeline editor for the first slice.

### Pause
Resume, restart attempt, undo last take, options, level archive, quit to title. Destructive actions are clear and confirmed.

### Victory
A restrained environmental resolution: subsystem wakes, a light path propagates, an archive aperture opens. Concise completion statement and next-room action. No confetti, arbitrary score or fake star economy.

## 4. SDL presentation architecture

The current single-file frontend is not an acceptable long-term boundary. Refactor incrementally into cohesive modules:

- game/presentation/Theme.hpp/.cpp — semantic color, spacing, typography and motion tokens.
- game/presentation/Geometry.hpp — rectangles, insets, anchors and safe-area constraints.
- game/presentation/Layout.hpp/.cpp — pure viewport-to-layout calculation; no SDL calls.
- game/presentation/UiModel.hpp — screen, focus, modal and transient message state.
- game/presentation/InputRouter.hpp/.cpp — normalized keyboard, mouse and touch actions.
- game/presentation/Widgets.hpp/.cpp — text, button, setting row, modal, icon and Echo track row.
- game/presentation/WorldRenderer.hpp/.cpp — world-space rendering only.
- game/presentation/ScreenRenderer.hpp/.cpp — screen composition only.
- game/presentation/TextService.hpp/.cpp — shaping, localization, measurement, cache and fallback.
- game/GameController.hpp/.cpp — orchestration between World, EchoSystem, profile, audio and presentation.

These are target boundaries, not a demand to create empty abstractions. Extract one cohesive unit at a time, test pure layout/input behavior, and keep the build green after each extraction.

### Dependency rules

- Presentation reads a read-only gameplay view model.
- Game controller coordinates gameplay and presentation interfaces.
- Gameplay has no SDL, font, audio or renderer dependencies.
- Rendering never mutates World state.
- UI hit testing uses the same computed geometry as drawing.
- Input events are normalized once, not independently interpreted by each screen.

## 5. Responsive contract

- Compute a viewport profile from drawable size, DPI scale and safe margins.
- Use layout constraints and minimum target sizes, not fixed reservations.
- World area gets first claim on available space.
- HUD reflows from top rail plus side rail to top rail plus bottom strip when width is constrained.
- Touch controls reserve their own safe region and never overlap objective or actor-critical geometry.
- Text wraps using shaped glyph metrics.
- Modal size is bounded by safe area and scrolls if content exceeds it.
- Reference profiles: 1920x1080, 1600x900, 1280x720, 1024x768, 900x600 and 720x900.

## 6. Accessibility and localization

- No color-only encoding of actor/mechanism state.
- Keyboard focus always visible.
- Mouse hover never removes keyboard focus unexpectedly.
- Minimum pointer/touch target: 44 logical px.
- Reduced motion and high contrast options.
- Arabic shaping and RTL tested with long strings, mixed Latin keys and numbers.
- Text wrapping based on shaped glyph metrics, not byte count.

## 7. Presentation acceptance

- A grayscale screenshot still communicates operator, Echo, mechanisms, routes and objective.
- No overlap, clipping or unreadable text in supported viewport profiles.
- Every clickable region matches its visible geometry.
- HUD is understandable within five seconds without a manual.
- Motion never changes deterministic simulation state.
- No animation runs indefinitely without communicating a state or event.
