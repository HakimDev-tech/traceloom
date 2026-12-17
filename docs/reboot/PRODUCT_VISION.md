# TRACELOOM — Product Vision 1.0

**Status:** proposed creative direction; prototype validation required.  
**Platform:** Windows desktop first. Android is not a constraint for the first vertical slice.

## Product promise

**Build a team out of your past actions.** Record what you do, let your Echoes repeat it in the same world, and perform a new sequence that only becomes possible because your past selves are still working.

This is the product. The grid, switches, plates and doors are implementation details, not the promise.

## Product identity

TRACELOOM is a deterministic temporal-cooperation puzzle game. The player is a lone operator inside a silent, abandoned temporal archive. Its rooms were designed to preserve, route and replay human action.

The player restores dormant systems. Each room is an operational puzzle: stabilize a relay, synchronize mechanisms, route a signal, recover an archive core or bring an isolated sector back online.

The story is delivered through architecture, machine behavior, environmental changes and concise system messages. Avoid long exposition, collectible text dumps and generic save-the-world stakes.

## Core fantasy

The player experiences the satisfaction of watching a past version of themselves complete a task while the present self performs another task.

An Echo is not an AI clone. It is a deterministic recording of accepted player actions, replayed as a physical actor in the shared simulation. It does exactly what was recorded, at the exact tick, against the same rules.

Emotional progression:
1. Discovery: I can leave a version of myself behind.
2. Trust: my Echo repeats its task reliably.
3. Coordination: I can work while my past self works.
4. Composition: I can choreograph multiple past selves.
5. Mastery: I understand the room as a timed system.

## Design pillars

### 1. Temporal cooperation, not trial-and-error punishment
Recording should make experimentation cheap. Failed takes are easy to discard. The player is encouraged to observe, revise and compose.

### 2. Deterministic fairness
Same level state plus same accepted command tapes must produce the same simulation result. No hidden randomness, physics jitter or frame-rate-dependent gameplay. An Echo must never silently diverge from its tape.

### 3. Readable spatial reasoning
At any moment, the player understands actor positions, active mechanisms, blocked routes and the next meaningful objective. Animation enriches the scene but never obscures state.

### 4. Every Echo earns its place
A level must require a specific contribution from each active Echo. If an Echo can be removed without changing the solution, the level has not justified it.

### 5. Restraint and authored atmosphere
The facility feels quiet, precise and slightly uncanny. No gratuitous particles, neon overload, constant screen shake, generic gradients or noisy HUD.

## Core loop

1. Read the room, objective, actors, mechanisms and routes.
2. Rehearse a new take. Previously committed Echoes replay while the live operator acts.
3. Commit the take. The game rebuilds the canonical room and replays all committed tapes together.
4. Observe whether the new Echo performs its intended contribution.
5. Compose another take, wait for an earlier Echo, exploit a mechanism state or revise the attempt.
6. Resolve the room's operational objective.
7. Receive a concise result and enter a room with a new spatial or mechanical idea.

The current R-to-start/R-to-finalize control can remain during the prototype, but the interface must distinguish a live rehearsal from a committed Echo.

## What TRACELOOM is not

- Not a Sokoban clone with a time-travel skin.
- Not a platformer, combat game or speedrun game.
- Not a game about managing health, lives or resources.
- Not a level-count competition.
- Not a generic cyberpunk neon interface.

Do not add enemies, health bars, inventory, crafting or combat unless they reinforce temporal cooperation.

## Target experience

- Audience: players who enjoy deliberate puzzles, spatial planning and systems-driven games.
- Session: 10–25 minutes, with short focused attempts.
- First-run comprehension: the player learns the Echo rule through interaction, not a manual.
- Challenge: low friction to experiment, high satisfaction from a correct composition.
- Initial release target: Windows desktop, keyboard and mouse first. Android follows only after the desktop slice is proven.

## Success criteria

A vertical slice succeeds only if:
- A first-time player can explain what an Echo is after the first room.
- A first-time player voluntarily creates a second Echo in the second room.
- The third room makes the player plan a sequence rather than merely add another plate.
- A failed take is understandable and cheap to replace.
- The visual presentation communicates the world and Echo mechanic without a wall of text.
- Testers describe the central mechanic, not merely the door/plate puzzle.
- Simulation, recording and replay remain deterministic under automated tests.

## Positioning

Keep TRACELOOM as the product name. Use THE ECHO PROTOCOL as the first campaign/vertical-slice subtitle, not a replacement brand.

Store description candidate:
"Your past selves are still here. Record an action, leave an Echo behind, and coordinate with every version of yourself to restore a silent temporal archive."

Do not finalize marketing copy, logo or store identity until the visual vertical slice has been validated.
