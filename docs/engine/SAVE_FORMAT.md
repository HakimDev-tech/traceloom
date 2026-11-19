# TLES v1 Gameplay Save Format

Fixed-width little-endian encoding. Signed coordinates are int32 two's-complement bit patterns. No native structs, pointers or SDL types.

## Header — 40 bytes
| Offset | Size | Field |
|--:|--:|---|
| 0 | 4 | Magic ASCII TLES |
| 4 | 2 | Version 1 |
| 6 | 2 | Reserved zero |
| 8 | 4 | Width |
| 12 | 4 | Height |
| 16 | 8 | World tick |
| 24 | 4 | Slot count |
| 28 | 4 | Blocked cell count |
| 32 | 4 | Queued command count |
| 36 | 4 | Echo count |

## Slots
For ascending slot index: generation uint32, alive uint8 (0/1). Alive slot has 37-byte entity data: x/y int32; ActorKind uint8 (None=0, Player=1, Echo=2, Neutral=3); canInteract uint8; interactionRange uint32; collider enabled/solid/trigger uint8; category/mask uint32; MechanismKind uint8 (None=0, Switch=1, Door=2, PressurePlate=3, Trigger=4); active/open/enabled uint8; linked index/generation uint32. Dead slots retain generation and omit entity body; their in-memory entity must be default-initialized so omitted state cannot create non-canonical snapshots. Handle = slot index/generation. Invalid handles use the canonical zero pair (index=0, generation=0).

## Static cells
x:int32, y:int32 (8 bytes), in bounds, sorted lexicographically, unique.

## Commands — 34 bytes
Target tick uint64; order uint64; kind uint8 (Move=0, Interact=1); actor EntityId (index/generation uint32 each); target EntityId (index/generation uint32 each; generation 0 denotes auto target); direction uint8 (N=0,E=1,S=2,W=3). Must target future tick, reference live actor, have valid enums and unique tick/order. Canonical order is target tick/order.

## Echo records
37-byte prefix: actor ID 8; spawn cell x/y int32 (8); replay tick uint64 (8); command cursor uint64 (8); state uint8 (Running=0, Completed=1, Stopped=2, Failed=3); tape length uint32 (4); then embedded TLER recording bytes. Tape is validated by TLER and action payload is limited to codes 1–5. Echo actor references are live/unique. Canonical Echo order is EntityId.

## Footer
CRC-32/ISO-HDLC, 4 bytes little-endian over preceding bytes. Reflected polynomial 0xEDB88320, init/final xor 0xffffffff. Accidental-corruption detection, not authentication.

## Limits/validation
32 MiB file max; dimensions <=1024; slots <=4096; walls <= grid area; queued commands <=10,000; Echoes <=4; nested TLER constraints apply. CRC checked before parsing. Exact end, counts, booleans/enums, handles, positions, wall canonical order, duplicate command keys, Echo tick/cursor and nested recording are validated. Unknown versions rejected. Output commits only after full validation.

## File writes

`SaveFile` writes a unique same-directory temporary file, flushes its contents, then uses an atomic replacement operation. It never deletes the old destination as a fallback. Failure before the rename/replace commit point preserves the existing target. POSIX file fsync is performed and parent-directory fsync is best-effort; Windows uses `FlushFileBuffers` and replacement with write-through flags. Filesystem durability still depends on platform/filesystem behavior.

## Compatibility
Only v1 supported; layout changes bump version. Format decode compatibility does not guarantee game-semantic compatibility. Callbacks, input, renderer, platform state and external resources are omitted.
