# Performance Notes

No benchmark suite or measured performance claim is included in this chantier. The current bounds keep worst-case inputs finite; algorithmic observations below guide future measurement.

- Spawn scans alive entities and checks collisions; O(N).
- Entity destruction scans links and queued commands; O(N + Q).
- Collision queries scan slots; O(N), with stable sort of matches.
- Interactions scan candidates and sort by distance then EntityId; O(N log N).
- World advancement scans queued commands and sorts due commands; O(Q + D log D), then runs registered systems.
- Pressure plate actor checks currently scan World slots per plate; worst-case O(N²).
- Snapshot validation checks solid overlaps pairwise; O(N²).
- Save parsing/serialization is linear in encoded bytes and bounded by 32 MiB.

Limits are currently 4096 entity slots, 10000 queued gameplay commands, 64 systems, and 1024x1024 world dimensions. Future profiling should use realistic levels and include spawn/restore, collision, mechanisms, command-heavy ticks, and Echo-heavy saves before optimizing.
