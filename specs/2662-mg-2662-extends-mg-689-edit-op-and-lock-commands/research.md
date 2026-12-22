# Research: MG-2662

## R1 Studio route under test
- Decision: the studio route is the same as MG-689's equality check: roll::applyEdit on the document bridge's score in MultiTrack scope, then DocumentBridge::edit as one gesture.
- Rationale: it is the route the piano roll uses; reusing it keeps AC-1 comparable with MG-689's golden equality.

## R2 Invalid examples
- Decision: (1) transpose a note at pitch p by 128-p semitones (CLI: op `transpose` semitones within the schema's range, so the refusal is the edit rule, not the schema; studio: Move with deltaPitch) ; (2) remove note id 99999; (3) transpose a note of the locked Bass track.
- Rationale: one rule per class; (1) exercises executed range validation rather than file text.

## R3 Look-alike seeding
- Decision: commit, as the person, a copy of Lead bar 2's note with a fresh id (same track, start, duration, pitch, velocity) on a Plain fixture before the edits.
- Rationale: the fixture builder stays unchanged for the existing modes.

## R4 Identity outside targets
- Decision: compare track id list and order, section list (label, start, bars), and each untouched note (id and content) before and after; and the version's operation is `manual_edit`.
