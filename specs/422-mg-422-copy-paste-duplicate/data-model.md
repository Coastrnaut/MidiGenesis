# Data model: MG-422 Copy paste duplicate

No song schema change; no persistence.

- **NewNote** (edit path): + `articulation` (appended, default Normal).
- **ClipNote**: `sourceTrack`, `offset` (>= 0, from the group's earliest start), `duration` (>= 1), `pitch` 0..127, `velocity` 1..127, `articulation`.
- **NoteClipboard**: `notes` (ordered by offset, pitch, source track, original id), `inBarOffset` (>= 0), `firstBar`, `lastBar` (>= firstBar), `sourceTracks` (ascending, distinct). Empty until the first copy; replaced by each copy.
- **TrackMapping**: `mode` SameTracks | ActiveTrack | Explicit; `activeTrack`; `pairs` source -> target (Explicit).
- Paste result: one Create edit; new IDs are allocated when the edit is applied (unique, ascending in creation order).
