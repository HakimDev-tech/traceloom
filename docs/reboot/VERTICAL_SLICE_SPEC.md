# TRACELOOM — Vertical Slice Specification

**Target duration:** 8–12 minutes for a first-time player.  
**Scope:** three rooms, one complete visual identity sample, one menu, one HUD and one victory transition.  
**Release target:** Windows desktop prototype.  
**Excluded:** twelve-level campaign, Android port, controller mapping, online features, voice acting and complex cutscenes.

## 1. Slice narrative

The player enters an inactive archive facility. A system prompt requests restoration of the first relay. The player discovers that a recorded action can persist as an Echo. Each restored room reveals more of the facility through environmental state, not exposition.

The player is not told the full mystery. The slice ends when the central archive responds to the first successful three-part synchronization.

## 2. Room sequence

### Room 01 — RESIDUE
**Teaches:** record one action and leave an Echo behind.

- One pressure receiver and one relay gate.
- The route to the receiver is short and visually obvious.
- Player records moving onto the receiver.
- On commit, the Echo appears and holds the receiver while the live operator crosses.
- Completion feedback shows the machine physically responding.

Pass condition: a new player discovers recording and understands why the Echo stays.

### Room 02 — HANDOFF
**Teaches:** an earlier Echo can prepare a mechanism for a later take.

- One Echo-operated switch and one latched gate.
- The player waits for the first Echo to activate the switch, then performs a route unavailable before.
- The objective is to restore a secondary relay, not merely reach an exit tile.
- The dependency is visually clear before recording.

Pass condition: the player intentionally waits for an earlier Echo and understands the temporal dependency.

### Room 03 — CHORUS
**Teaches:** compose multiple traces with different responsibilities.

- Two spatially separated mechanisms and one final operator-only action.
- Echo A stabilizes the first subsystem.
- Echo B reaches and activates the second subsystem after the first route is available.
- The live operator performs the final action and reaches the archive core.
- Resolution changes room architecture/lighting in a memorable but restrained way.

Pass condition: the player can explain each Echo's contribution and why the live operator acts last.

## 3. Level design requirements

Every room specifies:
- the new rule it teaches;
- what the player observes before acting;
- the required contribution of each Echo;
- the intended recording sequence;
- at least one plausible failed attempt;
- how failure is communicated;
- how the player recovers without restarting the whole room;
- why the room is not interchangeable with another.

Reject a room if its solution is only a longer corridor with another plate, an Echo is redundant, an undocumented timing trick is required, the interaction target is hidden, or a failure requires replaying a long sequence without an undo affordance.

## 4. UX flow

Title screen → start → Room 01 → short transition → Room 02 → short transition → Room 03 → facility restoration moment → slice complete.

Pause is available in all rooms. Restart clears all takes for the current room. Undo-last-take removes only the newest committed Echo. No unfinished take is silently saved.

## 5. Required content

- Three authored room definitions.
- One operator silhouette and one Echo treatment.
- At most four mechanism silhouettes: pressure receiver, switch, gate and archive core.
- One world material kit.
- One wordmark and symbol usage.
- One title screen composition.
- One gameplay HUD.
- One pause modal and one victory/transition composition.
- Sound design for record, commit, Echo spawn, switch, gate and objective completion. Music is not required for this slice.

## 6. Playtest protocol

Test with at least five people who have not read the GDD. Do not explain the Echo mechanic.

Record:
- time until first recording;
- time until first successful Echo contribution;
- failed takes;
- times the player asks what an Echo is doing;
- whether the player notices prior Echoes during the second take;
- whether the player can describe each Echo's role in Room 03;
- where the player hesitates or misreads the environment.

Prototype gates:
- at least 4/5 understand the recording/replay loop without verbal help;
- at least 4/5 complete Room 01;
- at least 3/5 complete Room 03 without a hint;
- no repeated confusion about whether an Echo remains active;
- no critical UI/text collision at supported viewport profiles.

These thresholds are prototype gates, not claims about commercial viability.

## 7. Technical acceptance

- deterministic gameplay regression suite passes;
- recording/replay tests cover accepted/rejected actions and exact target identity;
- save/load preserves committed tape schedule;
- Windows Debug and Release build;
- CTest passes on the exact candidate commit;
- no fatal SDL resource or font initialization errors;
- same commit SHA is used for build, tests and manual playtest.

## 8. Exit criteria

Do not expand the campaign until all three rooms pass playtest and technical gates. If players do not enjoy composing their past selves, revise the core mechanic before investing in final art or more content.
