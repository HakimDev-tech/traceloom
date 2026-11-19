# Performance Notes

No benchmark suite or measured performance claim is included in this chantier. The current bounds keep worst-case inputs finite; algorithmic observations below guide future measurement.

- Spawn scans alive entities and checks collisions; O(N).
- Entity destruction scans links and queued commands; O(N + Q).
- Collision queries scan slots; O(N), with stable sort of matches.
- Interactions scan candidates and sort by distance then EntityId; O(N log N).
- World advancement currently copies the complete World into a transactional candidate before each tick (slots, free indices, blocked cells, commands and system descriptors), then scans queued commands and sorts due commands; copy cost is O(world state), command work O(Q + D log D), plus systems. This is an explicit reliability trade-off and should be benchmarked before scaling entity counts.
- Pressure plate actor checks currently scan World slots per plate; worst-case O(N²).
- Snapshot validation checks solid overlaps pairwise; O(N²).\n- `EchoSystem::Advance` takes a World snapshot for rollback, adding another bounded state copy per Echo step.
- Save parsing/serialization is linear in encoded bytes and bounded by 32 MiB.

Limits are currently 4096 entity slots, 10000 queued gameplay commands, 64 systems, and 1024x1024 world dimensions. Future profiling should use realistic levels and include spawn/restore, collision, mechanisms, command-heavy ticks, and Echo-heavy saves before optimizing.
