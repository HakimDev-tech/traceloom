# C24 — UI/UX Audit & Polish

## Scope
Source-based frontend audit of the C6 SDL renderer and subsequent UI changes. This chantier is evidence-gated: avoid speculative visual rewrites before a runnable build and screenshots/device measurements are available.

## Current strengths verified from source
- Chapter Select uses shared sizing helpers for render and pointer hit-testing, plus a scroll window for short viewports.
- Tutorial has five pages, keyboard navigation and pointer/touch button targets.
- Options persist volume, fullscreen and high-contrast settings.
- Pause/confirmation flows are explicit; restart/load/main-menu actions are guarded by confirmation.
- Keyboard and Android touch inputs are routed separately to avoid duplicate synthesized mouse events.
- Window focus/minimize transitions pause gameplay and clear pending commands.
- Chapter Select statuses distinguish CLEARED / AVAILABLE / LOCKED.

## Findings (source review; runtime impact not confirmed)
### UX-01 — Gameplay board/sidebar assumes a wide viewport (High)
DrawBoard computes cell size using `(width - 440) / level.width`, clamps to a minimum cell size, uses a fixed x-origin (36), and positions the sidebar after the board. At widths below the assumed board-plus-sidebar budget, the clamp can keep the board wider than the available area and sidebar width can become zero/negative. This is a concrete geometry risk in the source, but the exact user-visible behavior needs screenshots/runtime.
**Recommended fix:** introduce a real narrow-screen layout (board centered and sized against safe width/height, compact HUD separate from board) rather than merely clamping the sidebar width. Render and hit-test touch controls from one geometry source.

### UX-02 — Compact gameplay HUD is selected by height only (High)
The compact HUD branch is activated by `height < 600`; width is not considered. A narrow portrait/short desktop viewport can therefore use the wide-layout HUD assumptions. Make layout mode depend on both dimensions and safe content area.

### UX-03 — Minimum window dimensions are not enforced (Medium)
SDL window is resizable but no minimum size is set. Menu button widths and modal geometry assume usable width. Define supported desktop minimum dimensions or robustly scale every screen below them; do not rely on arbitrary minimum clamps alone.

### UX-04 — Tutorial copy is dense on short screens (Medium)
The tutorial panel is based on `height - 100`, has fixed vertical positions and a four-line body cap. It should be verified at compact sizes and with longest page text. Ensure buttons and instructional copy never collide.

### UX-05 — Options value labels can collide with button labels (Medium)
Values (fullscreen, volume, contrast) are drawn over the right side of the same button row. At narrower widths, label/value separation is not guaranteed. Consider two-column setting rows or separate value alignment after runtime visual review.

### UX-06 — Confirmation dialogs and Victory buttons require touch target review (Medium)
Hitboxes are shared with visible geometry, but compact confirmation buttons remain 140px and victory buttons use width derived from viewport. Test finger target sizes and spacing on portrait devices.

### UX-07 — Mouse hover / focus semantics (Low)
Pointer navigation triggers actions on click, but does not visibly move keyboard selection on hover. Decide whether hover should preview selection; keyboard selection remains the primary visible focus state.

## C24 delivery
- Recorded source-grounded findings and prioritization.
- Defined viewport and input acceptance matrix.
- No gameplay, simulation, persistence or save-format changes.
- No source changes made: the highest-risk responsive gameplay issue needs a real rendered baseline before changing the board/HUD geometry.

## Validation status
- Static source audit only.
- No build, tests, SDL screenshots, window resizing, Android device/emulator, touch usability or accessibility review performed.
