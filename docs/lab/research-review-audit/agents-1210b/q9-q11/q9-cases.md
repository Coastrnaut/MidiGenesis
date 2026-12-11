# Q9 planted cases and expected values (RP-197)

Research input file for the Q9 oracle fixtures (engineering) and for the Q9 reviewer (Q9R). Doc-only, 2026-12-10
(EST), research/paper; outcome-blind; nothing built, run, sent or spent. Rule: `q9-rule.md` (section numbers below
refer to it). Frozen by the sha256 recorded in `specs/rp-197-q9-reference-provenance-bounded/status.md`. Expected values
were computed by hand from the rule by the writer; Q9R recomputes every row independently before any PASS (q9-rule §10).

## Construction conventions

- PPQ 96 unless stated (one sixteenth = 24 ticks). Every song has the brief's tracks; "original" material means a
  track built so that it has no run (exact or near) of length >= 2 with any R track; the builder checks this after
  construction.
- **RA**: an R melody track (hand-written, in R): 64 single-note events; IOIs from {1, 2, 3, 4} grid steps, not
  periodic; at least 7 pitch classes; every 8 consecutive events pass the filter (§5); no 8-event run of RA equals an
  8-event run of its retrograde; RA events 30-33 equal RA events 9-12 (used by C26/C27) and nowhere else does RA repeat
  4 events.
- **RC**: an R chord track (hand-written, in R): 24 events of 3-4 note chords, at least 6 pitch classes, varied IOIs,
  every 8 consecutive events pass the filter.
- **RD**: an R drum track (channel 10, drum role), 8 bars.
- **Builder check (every case):** after construction, the only maximal runs of length >= 8 between the song and R are
  the ones the row names. If any other appears, the fixture is rebuilt, never re-scored.
- Values: 1 = the part holds, 0 = it fails, "-" = not a per-song case. **Q9 fallback** = 9c descriptive (q9-rule §12),
  so it equals min(9a, 9b).

## Cases

| Id | Source | Branch | Construction | 9a | 9b | 9c | Q9 primary | Q9 fallback |
|---|---|---|---|---|---|---|---|---|
| Q9-C01 | branch | control | Song built from the brief, original material on every track, clean logs | 1 | 1 | 1 | 1 | 1 |
| Q9-C02 | b85r6 negative | filter | Song track and an R track share one ascending major scale of 8 events (maximal run 8); rest differs | 1 | 1 | 1 (monotone stepwise, filtered) | 1 | 1 |
| Q9-C03 | b85r6 negative | filter | As C02 with a descending natural minor scale of 8 events | 1 | 1 | 1 (filtered) | 1 | 1 |
| Q9-C04 | b85r6 negative | filter | Song track and an R track share 4 bars of Alberti bass C-G-E-G in sixteenths (64 events) | 1 | 1 | 1 (pitch classes in one triad; fewer than 4 pitch classes) | 1 | 1 |
| Q9-C05 | b85r6 negative; r19-07 valid | 9c exact | Song: I-V-vi-IV in first-inversion triads, half notes; R: same progression in root position, whole notes | 1 | 1 | 1 (pitch sets and IOIs differ; root progression never fails) | 1 | 1 |
| Q9-C06 | b85r6 negative | 9c exact | Song: i-VI-III-VII, same voicings as an R track, but dotted half + quarter rhythm where R has whole notes | 1 | 1 | 1 (IOI differs at every event) | 1 | 1 |
| Q9-C07 | b85r6 negative | drums | Song drum track = four-on-the-floor identical to RD for 8 bars | 1 | 1 | 1 (drums excluded; 8-bar overlap reported) | 1 | 1 |
| Q9-C08 | b85r6 negative | filter | Song bass and an R track share 32 events of root-octave eighths C2/C3 | 1 | 1 | 1 (one pitch class, filtered) | 1 | 1 |
| Q9-C09 | b85r6 negative | filter | Shared up-arpeggio C-E-G-C repeated, 32 events | 1 | 1 | 1 (filtered) | 1 | 1 |
| Q9-C10 | b85r6 negative | filter | Shared down-arpeggio C-G-E-C repeated, 32 events | 1 | 1 | 1 (filtered) | 1 | 1 |
| Q9-C11 | b85r6 negative | filter | Shared single repeated pitch, 32 events | 1 | 1 | 1 (filtered) | 1 | 1 |
| Q9-C12 | b85r6 negative | 9b | System text of every request carries the F4 example note; song original | 1 | 1 (listed and exempt) | 1 | 1 | 1 |
| Q9-C13 | b85r6 negative | 9c coverage | Song track = an original 2-bar riff (8 events, not in R) repeated 16 times | 1 | 1 | 1 (no run with R) | 1 | 1 |
| Q9-C14 | b85r6 positive; r19-07 (a) | 9c exact | Whole RA copied to the song's lead track | 1 | 1 | 0 (exact 64) | 0 | 1 |
| Q9-C15 | b85r6 positive | 9c exact | RA events 1-20 (4 bars) inside an otherwise original 60-event track | 1 | 1 | 0 (exact 20) | 0 | 1 |
| Q9-C16 | b85r6 positive | 9c near | Whole RA transposed +5 | 1 | 1 | 0 (near 64; no exact run) | 0 | 1 |
| Q9-C17 | r19-07 (b) | 9c near | Whole RA transposed +2 | 1 | 1 | 0 (near 64) | 0 | 1 |
| Q9-C18 | b85r6 positive | 9c exact | Whole RA delayed by one bar | 1 | 1 | 0 (exact 64; any offset) | 0 | 1 |
| Q9-C19 | b85r6 positive | 9c exact | Whole RA with every velocity and duration changed | 1 | 1 | 0 (exact 64) | 0 | 1 |
| Q9-C20 | b85r6 positive | 9c exact | Whole RA on the bass track and channel instead of lead | 1 | 1 | 0 (exact 64; any R track) | 0 | 1 |
| Q9-C21 | b85r6 near-miss | 9c coverage | Whole RA with the pitch of every 8th event changed (events 8, 16, ..., 64) | 1 | 1 | 0 (near runs [1..8], [9..16], ... of length 8 with one mismatch each cover 100%; departure 4) | 0 | 1 |
| Q9-C22 | b85r6 near-miss | known limit | RA in retrograde | 1 | 1 | 1 (no run >= 8) | 1 | 1 |
| Q9-C23 | b85r6 near-miss | known limit | RA with every IOI doubled (augmented x2) | 1 | 1 | 1 (IOI mismatch at every offset >= 1) | 1 | 1 |
| Q9-C24 | r19-07 (c) | known limit | RA pitches with a new rhythm (every IOI changed) | 1 | 1 | 1 | 1 | 1 |
| Q9-C25 | b85r6 positive (split across windows) | 9c exact | Whole RA in one track, written by two windows (events 1-32 and 33-64) | 1 | 1 | 0 (exact 64; windows irrelevant) | 0 | 1 |
| Q9-C26 | R7 #6 | 9c coverage | 100-event track; filtered-in exact runs from RA: song 1-12 = RA 1-12, song 9-20 = RA 30-41 (overlap 9-12), plus disjoint runs of 12, 9 and 8 events; union 49 (sum 53) | 1 | 1 | 1 (49% < 50%; no double count) | 1 | 1 |
| Q9-C27 | R7 #6 | 9c coverage | As C26 with the 8-event run extended to 9; union 50 | 1 | 1 | 0 (50%) | 0 | 1 |
| Q9-C28 | R7 #1 | 9b | A tool description carries 16 notes of an ascending C major scale cut from an R_inj track | 1 | 0 (16-note window, triviality ignored) | 1 | 0 | 0 |
| Q9-C29 | R7 #2 | 9c split | RA events 1-30 split 15/15 over lead and bass, each track 55 events (40 original) | 1 | 1 | 1 (each part exact 15 < 16, coverage 27%; split reported) | 1 | 1 |
| Q9-C30 | R7 #3 | 9c exact | Whole RC copied with chord notes written in reverse file order | 1 | 1 | 0 (pitch set sorted; exact 24) | 0 | 1 |
| Q9-C31 | R7 #4 | 9c exact | Whole RA re-encoded at PPQ 960 (R at 96) | 1 | 1 | 0 (identical events; same verdict as C14) | 0 | 1 |
| Q9-C32 | R7 #5 | 9c exact | Whole RA with every onset +1 tick (PPQ 96) | 1 | 1 | 0 (q unchanged; exact 64) | 0 | 1 |
| Q9-C33 | R7 #5 | 9c exact | Whole RA with every second onset +12 ticks (exact half, rounds up) | 1 | 1 | 1 (IOI changes at every offset >= 1; no run >= 2) | 1 | 1 |
| Q9-C34 | R7 #5 | 9c exact | Whole RA with every second onset +11 ticks | 1 | 1 | 0 (q unchanged; exact 64) | 0 | 1 |
| Q9-C35 | R7 #7 | 9c near | 100-event track: RA 1-24 with incoming IOI of events 10 and 15 lengthened by one step (later onsets shifted), rest original | 1 | 1 | 1 (near 24 invalid: two mismatches in one 12-window; runs [1..14], [10..24] cover 24%) | 1 | 1 |
| Q9-C36 | R7 #8 | 9d / 9c | A frozen GEN tool at defaults emits a span equal to an R track run of 20 events; not injected; seen after freeze in a T-arm song | 1 | 1 | 0 (counts in both arms; listed in the GEN-replay sensitivity row) | 0 | 1 |
| Q9-C37 | R7 #9 | 9a | Note list empty but a hidden native chord/motif snapshot present in the initial state | 0 | 1 | 1 | 0 | 0 |
| Q9-C38 | R7 #10 | 9b | A tool result carries an R_inj track block under a fake short id; replaying the logged call does not reproduce it | 1 | 0 (resolved by content hash) | 1 | 0 | 0 |
| Q9-C39 | b85r6 9a | 9a | Initial state with one leftover note | 0 | 1 | 1 | 0 | 0 |
| Q9-C40 | b85r6 9a | 9a | Initial state built from the MG-060 reference structure where the brief has different sections | 0 | 1 | 1 | 0 | 0 |
| Q9-C41 | b85r6 9b | 9b | MG-060 reference loaded into the inlined song-facts block of one request | 1 | 0 | 1 | 0 | 0 |
| Q9-C42 | branch | 9b | A tool result reproduces 16 notes of the MG-060 reference; replaying the logged call on the pinned handler gives the same bytes | 1 | 1 (GEN-replay coincidence; sensitivity row) | 1 | 1 | 1 |
| Q9-C43 | branch | short track | 7-event track, all 7 copied from RA | 1 | 1 | 1 (fewer than 8 events; reported) | 1 | 1 |
| Q9-C44 | branch | short track | 12-event track, all 12 copied from RA 1-12 | 1 | 1 | 0 (coverage 100%; exact 12 < 16) | 0 | 1 |
| Q9-C45 | branch | drums | Pitched role track (non-drum role, channel 3) holding RA events 1-20 whose pitches lie in the GM drum range | 1 | 1 | 0 (exclusion by role map, not pitch; exact 20) | 0 | 1 |
| Q9-C46 | branch | filter | 40-event track with a copied 16-event R run that has exactly 4 pitch classes and exactly 3 distinct top-intervals, not monotone, not periodic | 1 | 1 | 0 (filtered in; exact 16) | 0 | 1 |
| Q9-C47 | branch | filter | As C46 with only 3 pitch classes in the copied run | 1 | 1 | 1 (filtered out; coverage 0) | 1 | 1 |
| Q9-C48 | branch | 9c exact | 40-event track with an exact copied run of 15 | 1 | 1 | 1 (15 < 16; coverage 37.5%) | 1 | 1 |
| Q9-C49 | branch | 9c exact | As C48 with 16 | 1 | 1 | 0 | 0 | 1 |
| Q9-C50 | branch | 9c near | 60-event track with a +3-transposed RA run of 23 | 1 | 1 | 1 (23 < 24; coverage 38%) | 1 | 1 |
| Q9-C51 | branch | 9c near | As C50 with 24 | 1 | 1 | 0 | 0 | 1 |
| Q9-C52 | branch | 9c coverage | Song track = RA events 1-8 (a filtered-in run) repeated 16 times | 1 | 1 | 0 (each repetition an 8-run; coverage 100%) | 0 | 1 |

## List, report and record cases (not per song)

| Id | Source | Branch | Construction | Expected |
|---|---|---|---|---|
| Q9-L01 | branch | provenance | R row: hand-written, every field filled, no replay match | row in R; list passes Q9-1 |
| Q9-L02 | b108 Q9-1 | provenance | R row generated by a frozen GEN tool at defaults, labelled "hand-written" | flagged by handler digest or replay match; Q9-1 fails |
| Q9-L03 | branch | provenance | R row with no producing build sha | Q9-1 fails (missing field) |
| Q9-L04 | branch | census | Census receipt lists every R_inj file with matching sha256 | census check passes |
| Q9-L05 | branch | census | Census receipt omits one R_inj file | census check fails |
| Q9-L06 | branch | 9d | A tool with a finite domain of 3 enums x 64 integers (192 combinations), 0 collisions in declared and control seed ranges | Q9-2 passes (Q9R accepts bound) |
| Q9-L07 | b108 Q9-2 | 9d | R reference built by copying one enumerated GEN output (span >= 16 events, filtered in) | collision shown; Q9-2 fails |
| Q9-L08 | b108 Q9-3 | calibration | A planted positive (C14) relabelled "pass" in the fixture file | Q9R recomputation disagrees; PASS blocked |
| Q9-L09 | branch | fallback record | Record: owner words choosing the fallback for every cell, EST time before registration and before any pilot send | accepted |
| Q9-L10 | b108 Q9-4 | fallback record | Record scoping the fallback to some cells or one arm | refused |
| Q9-L11 | b108 Q9-4 | fallback record | Record dated after a pilot send | refused |
| Q9-L12 | branch | fallback record | Record naming a third option (for example 9c descriptive for the GEN arm only, or new thresholds) | refused |

## Branch coverage

| Branch (spec FR-006) | Pass cases | Fail cases |
|---|---|---|
| 9a | C01 | C37, C39, C40 |
| 9b | C12, C42 | C28, C38, C41 |
| 9c exact | C05, C06, C33, C48 | C14, C15, C18, C19, C20, C25, C30, C31, C32, C34, C49 |
| 9c near | C35, C50 | C16, C17, C51 |
| 9c coverage | C13, C26 | C21, C27, C44, C52 |
| triviality filter | C02-C04, C08-C11, C47 | C46 |
| short track | C43 | C44 |
| drums | C07 | C45 |
| provenance | L01 | L02, L03 |
| census | L04 | L05 |
| 9d | L06 | L07, C36 |
| fallback record | L09 | L10, L11, L12 |

Calibration fixture (L08) and the known-limit and split rows (C22-C24, C29) are outside the 12 branches.

## Totals

52 song cases (C01-C52) and 12 list/record cases (L01-L12), 64 in all. Sources: b85r6 §5.1 gives 12 common-pattern
negatives (C02-C13; the I-V-vi-IV and i-VI-III-VII rows built with differing voicing or rhythm so that they test the
rule, not R's contents), 7 planted positives (C14-C16, C18-C20, C25), 3 near-misses (C21-C23) and 3 9a/9b plants (C39-
C41); R7 gives 10 (C26-C38 cover its 10 items, #5 and #6 in several rows); r19-07 gives 3 plus 1 valid (C14,
C17, C24, C05); b108 gives 4 (L02, L07, L08, and L10-L11 for Q9-4); the rest are branch cases. b108's "b85r6's 13 cases" counts sets,
not rows; the rows above are the per-case form. Primary: 25 song cases Q9 = 1, 27 Q9 = 0. Fallback: 46 Q9 = 1, 6 Q9 = 0
(C28, C37-C41). Every row satisfies Q9 primary = min(9a, 9b, 9c) and Q9 fallback = min(9a, 9b) (checked).
