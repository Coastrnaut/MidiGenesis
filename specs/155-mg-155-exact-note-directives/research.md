# Research: MG-155 Exact note directives

## R-155-1 MIDI value ranges
- **Decision**: pitch 0..127, velocity 1..127 (velocity 0 is note-off in MIDI), controller and value 0..127, pitch bend −8192..8191 (14-bit centred).
- **Source**: MIDI 1.0 Detailed Specification (MIDI Manufacturers Association): channel voice messages; matches `mg::Note`/`ControlEvent` conventions and the existing SMF writer.

## R-155-2 Region semantics
- **Decision**: whole-bar half-open tick regions; region-wide operations touch only events wholly inside; boundary-crossing notes untouched (warning).
- **Rationale**: guarantees the acceptance property "no unintended changes beyond region" by construction (a note crossing the boundary is partly outside); mirrors DAW "edit within range" behaviour without splitting notes.
- **Alternatives**: split notes at boundaries (rejected: changes material outside the region); include notes by start tick only (rejected: their tails lie outside).

## R-155-3 Transactions and locks
- **Decision**: apply to a copy, commit only on success; locks refuse with typed errors.
- **Rationale**: project hard rule on locks and transactional changes; MG-159 will generalize transactions.

## R-155-4 Same-tick controller replacement
- **Decision**: a CC (same controller) or bend at the same tick replaces the existing event.
- **Rationale**: two values for one controller at one tick are ambiguous in SMF ordering (`eventOrderRank` keeps deterministic order but the last value wins on playback).

## R-155-5 Same-pitch overlaps (convergence T013)
- **Decision**: a NOTE directive that overlaps an existing note of the same pitch on the track is refused (`mgl.patch.overlap`).
- **Rationale**: MIDI pairs note-on/note-off by channel and key; two overlapping notes of one pitch cannot be represented
  unambiguously in an SMF (the first note-off ends both), so the exported file would not round-trip — a direct
  consequence of FR-005 ("valid MIDI"). CLEAR the region first to replace notes.
- **Alternatives**: truncating the earlier note (rejected: changes existing material, possibly outside the region).

Provenance: MIDI specification conventions only; no novel technique claimed; no external code or data.
