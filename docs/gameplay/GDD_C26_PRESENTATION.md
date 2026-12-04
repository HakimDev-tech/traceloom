# C26 — TRACELOOM Identity, Frontend, Accessibility & Audio

## Status
Implementation branch: `feature/chantier-26-presentation-localization-audio`
Base: C25 head `23cba89211b65b0fcdb47d155bc32b085321590a`
This document is the acceptance contract. It does not claim the features below are already implemented.

## Product direction
TRACELOOM is a premium, deliberate time-and-memory puzzle game. The presentation must feel authored and cohesive, not like a debug tool. Preserve the deterministic C++20 gameplay engine and SDL3 frontend; do not migrate to another engine.

Visual direction: dark ink/navy surfaces, warm ivory typography, restrained cyan/teal for temporal/Echo states, amber for objectives and highlights, muted red only for blocked/danger states. Use a geometric woven-path emblem as the brand mark. Avoid generic gradients, glassmorphism, excessive rounded cards, and gratuitous screen shake.

## 1. Brand and typography
- Replace the three-rectangle placeholder mark with the TRACELOOM woven-path emblem.
- Replace the 5x7 bitmap glyph renderer as the primary text path with bundled, redistributable fonts.
- Primary family: Noto Sans for Latin scripts; Noto Sans Arabic for Arabic UI.
- Bundle the complete applicable SIL Open Font License notices.
- Minimum body text target: 16 logical px at 1080p reference scale; secondary labels must remain readable and never become 1px bitmap text. Scale typography against the drawable viewport, with explicit minimum/maximum sizes.
- Use SDL3_ttf with HarfBuzz shaping enabled for Arabic. RTL must affect layout direction, alignment, navigation order and punctuation handling, not just glyph order.
- Text measurement and wrapping must use shaped glyph metrics, not byte counts.

## 2. Interaction and motion system
- Centralize pointer hit-testing and widget state: idle, hover, pressed, focused, disabled.
- Mouse hover must visibly change the target (surface, border, icon/label emphasis); pointer cursor must match interactivity.
- Keyboard/gamepad focus and mouse hover must share a single focus model.
- Add reusable time-based transitions with easing and clamped delta time: screen enter/exit, modal reveal, button hover/press, selected level, Echo spawn, mechanism state, victory/failure.
- Animation is presentation-only and must never alter World ticks, command order, recording data, save bytes or deterministic tests.
- Respect reduced-motion preference; no rapid flashing or mandatory camera shake.

## 3. Display and preferences
- Window modes: windowed, borderless fullscreen, exclusive fullscreen.
- Resolution list must come from SDL display modes and include a safe desktop/native option; do not hard-code unsupported resolutions.
- Apply settings transactionally; restore previous mode/size if SDL rejects a change.
- Persist language, display mode, resolution, master volume, SFX volume, high contrast and reduced motion.
- Upgrade TLPR profile codec with a new version and backward-compatible decoding of v1/v2. Invalid values must fall back safely; never discard campaign progress because a setting is unknown.
- Language choices: Arabic, French, English, Spanish, German, Italian. All player-facing strings, tutorial text, options, errors and gameplay HUD labels must use translation keys. No untranslated UI fragments.
- Arabic requires RTL layout and Arabic font fallback. Keep level identifiers and key names directionally isolated (bidi-safe).

## 4. Audio
- No background music, melodies, chord progressions or musical themes.
- Replace the current generated music loop with non-musical, short-form sound design only: UI hover/click, move, interact, plate activation, switch, door, record start/stop, Echo spawn/finish, success, blocked action and failure.
- Use SDL3_mixer for decoded sample playback and overlapping one-shots. Bundle original or verified CC0 WAV effects, with a source/license manifest. No audio may be fetched at runtime.
- Add independent master and SFX volume controls, mute, graceful no-device fallback, and prevent duplicate/overlapping event spam.
- Audio cues must be optional feedback; all critical states remain visible in text/shape.

## 5. Gameplay presentation and HUD
- Remove the permanent instruction sidebar from the board layout. Put controls in a compact contextual help overlay/pause screen; keep the playfield visually dominant.
- HUD hierarchy: chapter + objective, player/turn status, Echo count/capacity and recording state, mechanism summary, contextual message, pause affordance.
- Show mechanism labels/icons and state text, not color alone.
- Add a compact action/attempt counter and restart affordance. Do not add arbitrary health/lives: the current puzzle rules contain no damage, enemies or lethal hazards. A health bar would be fictional. If later hazards are designed, define their gameplay rules first.
- Keep responsive layout: HUD may collapse into top/bottom rails on short viewports, never overlap board/touch controls.
- Use visual interpolation for the player and Echo between discrete cells, while simulation remains tick-based. Movement completion, not render frame count, determines logical state.

## 6. Gameplay correctness: plate and door persistence
- Level 1's first door is controlled by a pressure plate. It should remain open while any eligible actor occupies that plate.
- A completed Echo must remain on its final cell and continue holding a pressure plate; it must not disappear or reset when its recording completes.
- The door must close only when no linked pressure plate is active. If the user moves the live player away before an Echo is actually established on the plate, closure is expected.
- Door glyphs are explicit state indicators: `X` means closed and `O` means open. The tutorial must explain both markers; the glyph must always reflect `Door::open`.
- Add regression tests for: live player holds plate; completed Echo holds plate; Echo is moved off/reset; two linked sources OR-combine; closed door blocks and open door permits passage.
- Verify whether the reported “first X becomes O” issue is a genuine state bug or an expected consequence of leaving the plate. Do not change the mechanism rules until the reproduction is confirmed.

## 7. Acceptance gates
- Build and run on Windows with the supported compiler and CMake preset.
- Unit tests, campaign route tests, profile migration tests, SDL interaction tests and headless deterministic tests pass.
- Manual test: hover/focus/press feedback on every clickable control; all six locales; Arabic RTL and shaping; all display modes/resolutions; sound events with overlapping playback; no audio device; reduced motion; 16:9, 16:10, 4:3 and short window.
- No claim of completion until the user's local runtime test and CI confirm it.
