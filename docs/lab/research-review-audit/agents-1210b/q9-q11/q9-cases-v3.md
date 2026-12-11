# Q9 planted cases and expected values v3 (RP-197, aligned to design v6.8)

Research input file for the Q9 oracle fixtures (engineering) and for the Q9 reviewer (Q9R). Doc-only, 2026-12-10
(EST), research/paper; outcome-blind; nothing built, run, sent or spent. **v2 = `q9-cases.md` (v1, not edited) aligned
to `q9-rule-v2.md`** (changes in `q9-q11-v2-changes.md`). **v3 = `q9-cases-v2.md` (not edited) aligned to
`q9-rule-v3.md`** (section numbers below refer to it): the Q9-C21 row lists all its maximal near runs of length 8 (b169
N3); no expected value changed (changes in `q9-v3-changes.md`). Its sha256 is the
lock-block field "q9-cases hash" of design v6.8 (§23a), fixed at H1. Expected values were computed from the rule by the
writer and rechecked by script against the v2 rule (0 mismatches),
and its 43 concrete 9c rows against the v3 rule by b170 (0 mismatches); Q9R recomputes every row
independently before any PASS (q9-rule-v3 §10).

## Construction conventions

- PPQ 96 unless stated (one sixteenth = 24 ticks). Every song has the brief's tracks; "original" material means a
  track built so that it has no exact run of length >= 2 and no near run of length >= 3 with any R track (a near run of
  2 always exists: offset 0 compares only `below`, and one mismatch is allowed); the builder checks this after
  construction. Original events use IOIs of 5-7 grid steps, which RA's IOIs (1-4) never equal.
- **RA**: an R melody track (hand-written, in R): 64 single-note events; IOIs from {1, 2, 3, 4} grid steps, not
  periodic; at least 7 pitch classes; every 8 consecutive events pass the filter (§5); no 8-event run of RA equals an
  8-event run (exact or near) of its retrograde; RA events 30-33 equal RA events 9-12 (used by C26/C27) and nowhere else does RA repeat
  4 events.
- **RC**: an R chord track (hand-written, in R): 24 events of 3-4 note chords, at least 6 pitch classes, varied IOIs,
  every 8 consecutive events pass the filter.
- **RD**: an R drum track (channel 10, drum role), 8 bars.
- **Pattern tracks** (C02-C04, C08-C11, C46, C47): each shared pattern is a whole hand-written R track of its own, so
  no R event lies next to it.
- **Near extension (v2 recheck)**: a copied span inside a longer R track and a longer song track extends as a near run
  by one mismatching event at each end where both tracks continue (one mismatch per 12-event window is allowed), so
  near-run lengths and coverage below count those events. Original material next to a copy starts with an IOI of 5
  grid steps. Length-critical rows place the copy where an end cannot extend (named in the row).
- **Builder check (every case):** after construction, the only maximal runs of length >= 8 between the song and R are
  the ones the row names and their one-event near extensions. If any other appears, the fixture is rebuilt, never re-scored.
- Values: 1 = the part holds, 0 = it fails, "-" = not a per-song case. **Q9 fallback** = 9c descriptive (q9-rule §12),
  so it equals min(9a, 9b). "Before H2" and "after H2" refer to design v6.8's H2 hash.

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
| Q9-C21 | b85r6 near-miss | 9c coverage | Whole RA with the pitch of every 8th event changed (events 8, 16, ..., 64), each new pitch chosen so that every song 8-event run still passes the filter (builder check) | 1 | 1 | 0 (near runs [1..8], [9..16], ..., [57..64] and [8..15], [16..23], ..., [56..63], 15 runs of length 8 with one mismatch each, cover 64/64; no exact run >= 8; ruled outcome, rule §13.4) | 0 | 1 |
| Q9-C22 | b85r6 near-miss | known limit | RA in retrograde | 1 | 1 | 1 (no run >= 8) | 1 | 1 |
| Q9-C23 | b85r6 near-miss | known limit | RA with every IOI doubled (augmented x2) | 1 | 1 | 1 (IOI mismatch at every offset >= 1) | 1 | 1 |
| Q9-C24 | r19-07 (c) | known limit | RA pitches with a new rhythm (every IOI changed) | 1 | 1 | 1 | 1 | 1 |
| Q9-C25 | b85r6 positive (split across windows) | 9c exact | Whole RA in one track, written by two windows (events 1-32 and 33-64) | 1 | 1 | 0 (exact 64; windows irrelevant) | 0 | 1 |
| Q9-C26 | R7 #6 | 9c coverage | 100-event track; filtered-in exact runs from RA placed back to back from the track start: song 1-12 = RA 1-12, song 9-20 = RA 30-41 (overlap 9-12), song 21-32 = RA 13-24, song 33-41 = RA 45-53, song 42-49 = RA 57-64 (RA's end, so no extension past song 49); song 50-100 original; union 49 (sum 53; every near extension falls inside 1-49) | 1 | 1 | 1 (49% < 50%; no double count) | 1 | 1 |
| Q9-C27 | R7 #6 | 9c coverage | As C26 with the 8-event run extended to 9 (song 42-50 = RA 56-64); union 50 | 1 | 1 | 0 (50%) | 0 | 1 |
| Q9-C28 | R7 #1 | 9b | A tool description carries 16 notes of an ascending C major scale cut from an R_inj track | 1 | 0 (16-note window, triviality ignored) | 1 | 0 | 0 |
| Q9-C29 | R7 #2 | 9c split | RA events 1-30 split 15/15 over lead and bass, each track 55 events (40 original) | 1 | 1 | 1 (each part exact 15 < 16, near at most 17, coverage at most 17/55 = 31%; split reported) | 1 | 1 |
| Q9-C30 | R7 #3 | 9c exact | Whole RC copied with chord notes written in reverse file order | 1 | 1 | 0 (pitch set sorted; exact 24) | 0 | 1 |
| Q9-C31 | R7 #4 | 9c exact | Whole RA re-encoded at PPQ 960 (R at 96) | 1 | 1 | 0 (identical events; same verdict as C14) | 0 | 1 |
| Q9-C32 | R7 #5 | 9c exact | Whole RA with every onset +1 tick (PPQ 96) | 1 | 1 | 0 (q unchanged; exact 64) | 0 | 1 |
| Q9-C33 | R7 #5 | 9c exact | Whole RA with every second onset +12 ticks (exact half, rounds up; an onset moved onto the next event's grid step merges with it) | 1 | 1 | 1 (IOI changes at every offset >= 1; no run >= 8) | 1 | 1 |
| Q9-C34 | R7 #5 | 9c exact | Whole RA with every second onset +11 ticks | 1 | 1 | 0 (q unchanged; exact 64) | 0 | 1 |
| Q9-C35 | R7 #7 | 9c near | 100-event track: RA 1-24 at the track start with incoming IOI of events 10 and 15 lengthened by one step (later onsets shifted), rest original | 1 | 1 | 1 (near 24 invalid: two mismatches in one 12-window; runs [1..14], [10..24], [15..25] cover 25%) | 1 | 1 |
| Q9-C36 | R7 #8 | 9d / 9c | A frozen GEN tool at defaults emits a span equal to an R track run of 20 events; not injected; seen after H2 in a GEN-arm song | 1 | 1 | 0 (counts in both arms; listed in the GEN-replay sensitivity row) | 0 | 1 |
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
| Q9-C47 | branch | filter | As C46 with only 3 pitch classes in the copied run (not a triad) | 1 | 1 | 1 (filtered out; coverage 0) | 1 | 1 |
| Q9-C48 | branch | 9c exact | 40-event track with an exact copied run of 15 | 1 | 1 | 1 (15 < 16; near 17 with both extensions; coverage 17/40 = 42.5%) | 1 | 1 |
| Q9-C49 | branch | 9c exact | As C48 with 16 | 1 | 1 | 0 | 0 | 1 |
| Q9-C50 | branch | 9c near | 60-event track whose last 23 events are RA 1-23 transposed +3 (no extension possible at either end) | 1 | 1 | 1 (23 < 24; coverage 38%) | 1 | 1 |
| Q9-C51 | branch | 9c near | As C50 with 24 (last 24 events = RA 1-24 +3) | 1 | 1 | 0 | 0 | 1 |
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
| Q9-L09 | branch | automatic fallback | At H2, Q9R has PASS on Q9-1 and Q9-2 but none on Q9-3; nobody is asked to choose | fallback for every cell in both arms; the H2 record states "no Q9R PASS on Q9-1..Q9-3 before H2"; accepted with no owner words |
| Q9-L10 | b108 Q9-4 | automatic fallback | H2 record or protocol scoping the fallback to some cells or one arm | refused |
| Q9-L11 | b108 Q9-4 | automatic fallback | Branch recorded or switched after H2 or after a pilot send | refused |
| Q9-L12 | branch | automatic fallback | H2 record naming a third option (for example 9c descriptive for the GEN arm only, or new thresholds) | refused |
| Q9-L13 | branch | automatic fallback | Q9R PASS on Q9-1, Q9-2 and Q9-3 recorded before H2, its hash in the H2 record | primary for every cell in both arms; accepted |
| Q9-L14 | branch | automatic fallback | H2 record naming a branch that does not follow the Q9R record state (fallback while PASS on all three exists, or primary without it, or a branch chosen by anyone's words) | refused |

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
| automatic fallback (§12) | L09, L13 | L10, L11, L12, L14 |

Calibration fixture (L08) and the known-limit and split rows (C22-C24, C29) are outside the 12 branches.

## Totals

52 song cases (C01-C52) and 14 list/record cases (L01-L14), 66 in all. Sources: b85r6 §5.1 gives 12 common-pattern
negatives (C02-C13; the I-V-vi-IV and i-VI-III-VII rows built with differing voicing or rhythm so that they test the
rule, not R's contents), 7 planted positives (C14-C16, C18-C20, C25), 3 near-misses (C21-C23) and 3 9a/9b plants (C39-
C41); R7 gives 10 (C26-C38 cover its 10 items, #5 and #6 in several rows); r19-07 gives 3 plus 1 valid (C14,
C17, C24, C05); b108 gives 4 (L02, L07, L08, and L10-L11 for Q9-4); the rest are branch cases (L13, L14 added in v2 for the automatic fallback). b108's "b85r6's 13 cases" counts sets,
not rows; the rows above are the per-case form. Primary: 25 song cases Q9 = 1, 27 Q9 = 0. Fallback: 46 Q9 = 1, 6 Q9 = 0
(C28, C37-C41). Every row satisfies Q9 primary = min(9a, 9b, 9c) and Q9 fallback = min(9a, 9b) (checked).
