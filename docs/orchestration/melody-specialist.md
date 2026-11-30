# Melody specialist role (MG-205)

`include/midigenesis/orchestration/melody_specialist.h` is part of mg_core, so it has no Qt and no transport. The
melody specialist proposes exact-note melodic material and revises themes under constraints. Its output reaches the
score only as an MG-202 proposal that the user approves.

## Candidates

All candidates are generated in scale degrees of the requested key. Degree 0 is the tonic nearest the lower third of
the range. Rhythms are built beat by beat from a small original cell vocabulary. Each attempt uses its own seeded
stream, so results are deterministic per seed.

| Kind | Rules (verified before a candidate is returned) |
|---|---|
| hook (1..2 bars) | stepwise walk with gap-filled leaps; ends on a long note on the tonic, third or fifth; in range and scale |
| phrase_arc (2..4 bars) | interpolated ascent to one apex placed at 60-75% of the notes; descent to the tonic; the apex pitch occurs once |
| contrast | against a theme: overall direction reversed (contour correlation <= 0), density at least 1.5x different, register centre at least 3 semitones away, same total length |
| revision | see below |

Each candidate carries exact notes, MGL pitch names and durations, the MG-153 motif identity, the mean MG-225
expectancy, a leap-recovery rate, the apex index, the range in semitones and a score:

score = 0.5 x expectancy + 0.3 x leap recovery + 0.2 x stable ending

The score is a model estimate used for ranking, not a listening result. Candidates are deduplicated by identity,
ranked by score, and at most 16 are returned.

## Constrained revision

`reviseTheme(theme, constraints, request)` changes only free notes. Locked positions, the preserved head (the first
k notes) and rests stay exactly as they are, and all lengths are kept. Free notes may move by scale steps, then:

- they are snapped to the scale and the range;
- the highest free note is raised by the requested number of steps, if asked;
- the last note moves to the nearest tonic, if asked;
- leaps above the limit are smoothed.

Every candidate is checked against every constraint and must differ from the original.

Impossible requests are refused with `orch.melody.infeasible`, naming the blocking constraint:

- a locked or preserved last note that is not the tonic when a tonic ending is required;
- locked neighbours that already leap beyond the limit;
- nothing left free to raise.

The helpers `headPreserved` (equal lengths and intervals, so transposition is allowed), `lockedPreserved` and
`contourCorrelation` check motif relations.

## Proposals

`melodyProposal(snapshot, theme, candidate)` creates one MGL replace_motif transaction authored by
`melody_specialist`. The MG-202 state stages it and applies it only after user approval. MGL re-tiles the tracks
that play the theme and keeps their locked notes. Phrases derived from the theme follow the new motif. A locked
theme track refuses the change, and the state is left unchanged.

## Provider policy

An enabled provider may suggest up to four hooks as scale degrees and note values:

- **Request**: symbolic only (key, meter, bars, count), one bounded call.
- **Validation**: degrees must be in -7..14, the values must fill the bars exactly, and the notes must stay in range.
- **Use**: valid ideas are scored like offline candidates and marked `mock` or `model`. Mock ideas are labelled as
  protocol tests, never as real models.
- **Fallback**: invalid answers fall back to the offline candidates, and the reason is recorded.

## Sources

- **S004 and S005**: implication-realization and its simplified reading; gap-fill after leaps.
- **S003 and S006**: expectation as learned and probabilistic, which is the basis for the MG-225 model used in scoring.

The rules, cells and thresholds are original. No melody or corpus is reproduced.

Tests: `test_orch_melody`, `core.orchestration_standalone`.
