# Research: MG-435 Section range selection

Sources: S510, S513. Notes: docs/round3/research/section-range-selection.md.

## Decision 1: Half-open tick ranges with start-based membership

- **Decision**: [begin, end) ticks; a note belongs when its start is inside; notes sounding into the range are counted
  as held over.
- **Rationale**: matches MG-432 clip ownership and avoids double-counting across adjacent ranges; held-over counts keep
  partially covered notes visible instead of silently ignored.
- **Alternatives**: overlap membership (adjacent ranges share notes; edits would touch notes outside the bars).

## Decision 2: Fingerprint-checked, re-derivable scope

- **Decision**: scopes carry the MG-432 fingerprint; consumers validate; `remapScope` re-derives IDs on a new snapshot.
- **Rationale**: Round 3 stale-revision refusal; never apply an old note list to a changed song.

## Decision 3: Click, shift-click and keys (no drag required)

- **Decision**: S510 (Ableton 6.9) uses drag to select time with shift-click to extend; S513 (WCAG 2.2 SC 2.5.7)
  requires a single-pointer alternative, so click + shift-click + Shift+arrows are the primary paths.

## Decision 4: Versioned scope document

- **Decision**: `mg.timelineScope` v1 with IDs and counts only, canonical JSON.
- **Rationale**: an AI instruction or edit command receives exactly the selected IDs; nothing personal or textual.
