# Research: MG-445 Timeline comparison

## R1 Juxtaposition, superposition, explicit encoding (S623)

- **Decision**: Offer side by side (juxtaposition, two timelines on one shared tick axis), overlay (superposition: the after timeline with differences drawn in the same coordinates) and an explicit text list of differences in both modes.
- **Rationale**: Gleicher (S623) groups comparison designs into juxtaposition (separate views), superposition (one shared coordinate system) and explicit encoding (the relationship computed and shown directly); combining them covers "where" and "what" changed.
- **Alternatives**: Only a textual diff (rejected: no spatial overview); only overlay (rejected: occlusion of dense tracks).

## R2 One time axis for both views

- **Decision**: Synchronize the integer zoom and scroll exactly (ticks), not proportionally.
- **Rationale**: The MG-436 viewport is exact; identical tick ranges make bar-for-bar comparison trustworthy even when the versions differ in length.

## R3 Read-only copies

- **Decision**: The panel shows private copies read with snapshots; it never attaches to or edits the workspace.
- **Rationale**: Round 3 rule - one authority for the song; read models stay read models (acceptance: no accidental branch mutation).
