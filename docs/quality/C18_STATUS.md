# C18 Status — Profile Persistence Hardening

## Outcome
C18 resolves the audit's testability gap for the user profile persistence format. No gameplay feature added and no PR merged.

## Changes
- Extracted the profile data model and binary encode/decode into SDL-independent `traceloom::content::profile`.
- Added `ProfileCodec.hpp/.cpp` to `traceloom_content`.
- `ProfileStore` in the SDL app delegates to codec. Valid v1 files are loaded into memory and subsequently written in v2 format.
- Added seven unit cases covering v2 round-trip/full 16-bit mask, v1 migration/re-encode, v1 CRC corruption, v2 CRC corruption, truncated/unexpected lengths, v1/v2 bounds and invalid flags/unknown version.

## Validation status
- Source and test files reviewed via GitHub API.
- Layout/CRC offsets reviewed against legacy v1 (15 bytes) and v2 (16 bytes).
- Independent Python reference calculation confirmed the legacy fixture is 15 bytes (CRC `0xf391f32d`) and the v2 layout is 16 bytes with CRC stored at bytes 12–15 (CRC `0x5ffe0259`). This checks the expected layout, not the C++ implementation. C++ compilation and actual test execution **not performed**.
- CI result not claimed.

## Remaining gates
- Execute the new codec tests and full headless suite on a real CI runner.
- Full C7–C18 build/test; campaign human playtest; Android runtime, signing and clean-install.
