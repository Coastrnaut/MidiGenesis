# Music theorist role (MG-204)

`include/midigenesis/orchestration/theorist.h` is part of mg_core, so it has no Qt and no transport. The theorist
reviews the harmony of an MG-202 snapshot and explains each remark at the bar and chord it concerns. It never edits
the song. Its suggestions become a proposal, which the user approves through the composition state.

## Analysis

For every score chord event, the theorist uses the key in force:

- the MGL harmony realization, so modulations count, or
- the score key and key changes when there is no realization.

From that key it derives the bar (1-based, from the time map), the section, the roman numeral (cased by triad
quality, with the `o`, `+` and `7` suffixes and a `b` or `#` prefix for chromatic roots), the harmonic function
(tonic, predominant, dominant or chromatic) and diatonic membership. Minor keys admit the raised leading tone.

## Findings

Every finding carries the bar, chord index, chord symbol, roman numeral, function, section and key, plus a sentence
that names the bar and the chord. Findings are ordered by bar.

| Code | Severity | Meaning |
|---|---|---|
| theory.secondary_dominant | info, exception | chromatic V/x or V7/x resolving to its target |
| theory.unresolved_secondary | warning | V/x that does not resolve; nearest diatonic chord suggested |
| theory.borrowed_chord | info, exception | modal mixture from the parallel major or minor |
| theory.non_diatonic | warning | other chromatic chord; nearest diatonic triad suggested |
| theory.retrogression | warning | dominant followed by predominant; tonic suggested (idiomatic in rock, so it is a warning) |
| theory.static_harmony | info | the same chord for more than 8 bars (configurable) |
| theory.cadence | info | cadence at each section end (authentic, plagal, deceptive, half or none) |
| theory.cadence_goal_missed | warning | the section ends mid-progression and misses the MGL cadence goal; the progression length is named |
| theory.tonal_target / _met | warning / info | the piece does not end, or ends, on the tonic; an intent constraint containing "open ending" makes the warning an explained exception |

Locked chords carry no suggestion, and their explanation says so. At most 500 findings are kept (configurable), and
the review marks when it truncates.

## Proposal

`theoristProposal` maps each suggestion through the realization to its (harmony, harmony bar) and emits one MGL
revise_chord operation per bar, authored by `music_theorist`. Revising a bar changes every repetition of it, and the
rationale says so. Bars with any locked occurrence are skipped. The MG-202 state stages, lock-checks and applies the
proposal only after user approval. Explained exceptions are never proposed for change.

## Provider policy

An enabled provider may write a commentary of at most 600 characters. It sees only the symbolic findings (codes,
bars, chords, roman numerals); there is one bounded call, and the answer is validated. The findings themselves are
always offline and identical with or without the provider. Provenance labels a mock provider as a protocol test,
not a real model.

## Sources

- **S016**: key and harmony inference as complementary analyses.
- **S006 and S018**: expectation is learned and style-relative, so departures are explained rather than forbidden.
- **S001**: the treatment of dissonance by resolution.

The rule wording and the fixture are original.

Tests: `test_orch_theorist`, `core.orchestration_standalone`.
