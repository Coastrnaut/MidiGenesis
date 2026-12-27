# Research: MG-3052

## R1 Identity bytes
- Decision: blank cosmetic fields and lock state on a copy, serialize with the existing `toJson(Composition)`, hash with `sha256Hex` over a "mg.music_identity/1\n" prefix.
- Rationale: reuses the canonical score serialization (same as the score hash); the prefix keeps it from ever equalling a score hash.
- Alternative: a new BlobKind "music"; rejected (BlobKind mirrors the stored blobs CHECK list).

## R2 Cosmetic-only rule
- Decision: content differs AND music identity, lock hash, constraint hash and plan hash equal, against the first parent only.

## R3 Ids across renames
- Decision: no code change: tracks and notes carry StableIds; the test asserts `diffEnvelopes(parent, child)` shows one TrackChange (fields == ["name"]) or no track change (section or title rename) and zero NoteChanges.

## R4 Surface
- Decision: `studio revision show` only; `history list` unchanged (clarification).
