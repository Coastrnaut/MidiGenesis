# Q9 rule: scoped reference overlap and injection (RP-197)

Research input file for the 400 USD study design (design v6.5 §5, §6, §8) and for engineering (MG-1145 census; the Q9
oracle and fixtures). Doc-only, 2026-12-10 (EST), research/paper. Outcome-blind: no run output, cells file,
MidiGenesis-out folder or rulings file read. Nothing built, run, sent or spent. Frozen by the sha256 recorded in
`specs/rp-197-q9-reference-provenance-bounded/status.md`; any change gets a new hash and a dated note, and no change is
made after arm data exists. Sources (folder `agents-1210b/`): b98/part-4-endpoint.md §1 (748f80a4b), b108-q9-q11-receipt-
plans.md §Q9 (5ab4c8bfd), b85r6/part-5-6-9.md §5.0-§5.1 (616dc8ddc), b76/r19-07-primary-rubric-cases.md (bfca31c9d),
b105/part-1-design-v6.5.md §5, §8 (f8ed5578f). Cases: `q9-cases.md`. Fallback record: `q9-fallback-record.md`.

## 1. Scope and wording

Q9 is "no scoped reference overlap or injection under the registered rule". Q9 = 1 for a song iff 9a, 9b and 9c all
hold (primary rule), or iff 9a and 9b hold (uniform fallback, §12). 9d is a screen run once before freeze, not a per-song
check. Reports give 9a/9b (injection, process) and 9c (overlap alarm) separately per arm.

Results may say only "no listed reference material above the stated threshold" (primary) or "no injection of listed
reference material" (fallback). They never claim that a song is original, never claim copyright clearance and never
claim the absence of copied material in general. Q9 searches no sealed, restricted or external data.

## 2. Reference lists and provenance

Two lists, both frozen and hashed before any writer input (pricing gate):

- **R_inj (injection list, used by 9a and 9b):** every MIDI or MGL file the study route or its tests can load: the
  MG-060 reference as produced by the pinned build, every repository dev fixture used by the route or its tests, and
  the planted positive sources of `q9-cases.md`.
- **R (overlap list, used by 9c and 9d):** the entries of R_inj that pass the provenance test below. Only synthetic
  references built independently of every frozen note-producing tool of either arm.

**Row fields** (one row per reference track; engineering writes `q9-reference-list.json`): path; sha256 of the file;
track index; role; producing build sha ("none" for hand-written); producer ("hand-written" or a named generator);
parameter record of the producer (empty for hand-written); list membership (R_inj only, or R_inj and R); flagged.

**Provenance test.** A row is flagged iff any of: (a) its producer is a tool in either arm's frozen tool set; (b) the
producer's handler digest equals the digest of such a tool; (c) replaying any frozen note-producing tool over its 9d
domain (§9) gives an output with a 9c match (§6 thresholds, filter applied) against the row's track. A flagged row is in
R_inj only, never in R. A row with a missing field fails the list.

**Expected row count.** Rows of R_inj = the number of non-drum tracks summed over all R_inj files; the census (§11) gives
the file count. R must hold at least one file with at least three non-drum tracks that every planted positive can be
cut from (the planted source tracks RA and RC of `q9-cases.md`); otherwise Q9-1 fails.

**Pass (Q9-1):** every row has every field; no row in R is flagged; the list hash is the same in both arms' protocol
copies.

## 3. Event representation (per non-drum track of the song and of each R track)

1. Read note-on/off pairs per (track, channel, pitch); a note-on with velocity 0 is a note-off.
2. Quantise each onset tick t to the sixteenth grid with integer arithmetic for any PPQ:
   q(t) = floor((8t + PPQ) / (2 PPQ)), which is round(4t / PPQ) with exact halves rounded up. No floating point.
3. An **event** is the group of all notes of the track with the same q. Its pitch set P is the sorted set of distinct
   MIDI pitches (file order of chord notes is irrelevant; duplicate pitches at one onset collapse).
4. Event attributes: P; top = max(P); below = the sorted intervals top - p for every other p in P; IOI_in(i) = q(i) -
   q(i-1) for every event but the first. Velocity, duration, channel, track name and program are ignored.

## 4. Matching

Compare a song run s..s+k-1 (one song track) with an R run r..r+k-1 (one R track), any s, any r, any R track.

- **Offset 0** (the first event of the run): compare P (exact) or below (near) only.
- **Offset j >= 1:** exact compares P and IOI_in; near compares (top(s+j) - top(s+j-1)), below and IOI_in.
- An event **mismatches** if a compared value differs.
- **Exact run:** no mismatching event. **Near run:** every window of 12 consecutive events inside the run holds at most
  one mismatch (a run shorter than 12 holds at most one mismatch in total). The rule never depends on where windows
  are anchored.
- Runs are maximal: extended in both directions while the rule holds. No time scaling, retrograde or inversion.

## 5. Triviality filter (applied to each maximal run before thresholds)

The filter is evaluated on the song's events of the run. A run counts only if all hold: at least 4 distinct pitch
classes; at least 3 distinct values of top(i) - top(i-1) inside the run; not monotone stepwise (all |top(i) -
top(i-1)| <= 2 with one sign); not a single repeated pitch; not periodic, where periodic means some p >= 1 with event
i equal to event i+p (P and IOI_in) for every i in the run and the span q(s+p) - q(s) <= 16 grid steps (one 4/4 bar);
pitch-class union not contained in one major or minor triad. Filtered runs are reported per arm and never fail.

## 6. 9c fail rule (per song track)

Order: quantise -> events -> maximal runs -> filter -> thresholds. A track fails 9c iff any of:

- a filtered-in exact run of length >= k_e = 16;
- a filtered-in near run of length >= k_n = 24;
- **coverage:** the union of the track's event indices that lie inside filtered-in runs (exact or near) of length >= 8
  covers >= 50% of the track's events. Union means each event counts once however many runs contain it.

Short tracks: a track with fewer than 8 events cannot fail 9c (reported); a track with 8-15 events can fail only by
coverage. Drums: tracks of the drum role (channel 10 by the sealed role map, not by pitch range) are excluded from the
fail rule; exact drum overlap of 4 or more bars is reported. Chord-symbol or root-progression equality never fails; a
harmony track fails only through equal pitch sets and IOIs. A copy split over two song tracks is judged per track; the
split is reported. Any failing track fails 9c for the song.

## 7. 9a: empty initial state

The oracle rebuilds the initial state from the brief's structured fields alone: zero notes on every track; tempo,
meter, bar count, sections and role list equal to the brief; envelope hash equal to the route's recorded initial hash.
9a fails on any leftover note, on an initial state whose structure comes from an R_inj file where the brief differs,
and on any hidden native chord or motif snapshot even when the note list is empty.

## 8. 9b: no injected reference

Scope: every request's system text, user turns, tool descriptions, inlined song-facts blocks and every snapshot the
route writes (harness-written content), and every tool result (tool-written content).

9b fails iff harness-written content contains, from any R_inj file: (i) its file bytes or the sha256-identified note
block of any of its tracks, whole or in part; or (ii) any 16 consecutive notes of one of its tracks (same pitches, same
relative onsets) inside any note list found there (JSON note arrays, MGL), triviality ignored; or (iii) a note list that
would fail §6 against R_inj. The same three tests apply to tool results, except that a tool-result match that is
reproduced exactly by replaying the logged tool call on the pinned handler is a **GEN-replay coincidence**: it does not
fail 9b and goes to the pre-specified sensitivity row "9c failures that replay from a GEN tool call". A reference id
in any content is resolved by content hash through R_inj; a fake, aliased or truncated id gives no exemption. The F4
example note (pitch 62, or 36 on drums, one quarter, velocity 96 at the window start) is listed and exempt.

## 9. 9d: arm-neutral tool screen and bounded domain (before freeze, 0 USD)

Every note-producing tool offered to either arm is run over its declared parameter domain, and every output goes
through §6 against R. The domain per parameter:

| Parameter kind | Domain |
|---|---|
| boolean or enum | every value |
| integer range of width <= 128 | every value |
| wider integer or real, with the tool's own discretisation | every discretised value |
| wider integer or real, no discretisation | min, max, default, 16 evenly spaced points, 16 seeded random points |
| seed | a declared range of 32 seeds, plus a disjoint control range of 32 seeds |

Combinations: the full cross product when it has at most 100,000 elements; otherwise a covering design in which every
pair of parameter values occurs at least once, with its size stated. The report never claims exhaustiveness for a
continuous or unbounded parameter. **Pass (Q9-2):** 0 collisions in the declared range and 0 in the control range; Q9R
accepts the bound in writing. A collision is resolved before freeze by changing R's synthetic construction or
restricting the tool, recording the loss of treatment scope; never by suppressing a genuine injected reference, never
by re-parameterising after the pilot, never by dropping GEN-only failures.

## 10. Calibration and threshold-move log

Q9R (a research reviewer who is not this file's writer and is blind to arm outcomes) runs or receives the calibration
on disjoint synthetic sets: (a) at least 100 independent synthetic songs from briefs and seeds disjoint from R,
including outputs of each arm's note-producing tools as named strata (GEN-tool stratum, P+ stratum); (b) the
common-pattern negatives of `q9-cases.md`; (c) the planted positives of `q9-cases.md`; (d) a separate final validation
set of at least 50 songs plus every planted case. **Pass (Q9-3):** 0 false fails in (a) overall and in each stratum;
every planted positive fails; (d) reproduces every expected value; Q9R's independent recomputation agrees with every
expected value in `q9-cases.md`; both arms' fixture verdicts hashed. "0 of 100" is reported as "bounds the false-fail
rate below about 3% (one-sided 95%)", never as "zero".

Starting values k_e = 16, k_n = 24 and the 50% coverage share are fixed before (a) is scored. Only these three may
move, and only upward (toward fewer fails); the 12-event mismatch window, the length-8 coverage floor and the filter
are fixed. Every move is logged with EST time, calibration run id and reason, before any arm data exists. Every planted
positive must still fail after a move.

## 11. Census receipt check

Input: engineering's committed census receipt (MG-1145, B2 G1) with schema and handler digests. The receipt must list
every reference source the route or its tests can load. The check passes iff the set of files in R_inj equals the set
of reference sources in the receipt (same paths and sha256); a source in either set but not the other fails it, as does
a file count that differs from the R_inj file count in `q9-reference-list.json`.

## 12. Fallback (uniform, owner-fixed)

If Q9R has not passed Q9-1, Q9-2 and Q9-3 by registration, the owner may fix, in dated words (EST) before registration
and before any arm data: "9c descriptive for every cell in both arms; 9a and 9b stay in Q; results say 'no injection of
listed reference material' only." No third option, no per-cell or per-arm scope, no choice after a pilot send. Without
a Q9R PASS or the owner's words, registration is blocked; no branch is chosen by default. The record is
`q9-fallback-record.md`. In both branches the sensitivity row "9c failures that replay from a GEN tool call" is
pre-specified in the protocol.

## 13. Departures from b98 part 4 §1

1. R is split into R_inj (9a/9b) and the GEN-free R (9c/9d), following design v6.5 §8 M2; b98 used one list that
   included the engine-made MG-060 reference.
2. 9b on tool results exempts replay-confirmed GEN coincidences (they go to the sensitivity row); b98 had no exemption,
   which would let 9b fail GEN for material its tools can regenerate.
3. 9d covers the declared domain of §9 (v6.5 §5 M2) instead of a seeded grid sample.
4. Offset-0 comparison (§4) is stated explicitly. With it, b85r6's near-miss "one note in 8 altered" fails by coverage
   (case Q9-C21), where b85r6 expected a pass; Q9R confirms or the rule is revised before calibration.
5. Threshold moves only upward (§10); b98 left the direction open.
6. Drum exclusion is by the sealed role map, not by pitch range.

## 14. Known limits (stated in every report)

Retrograde, inverted, augmented or diminished, retimed, fragmented or reordered material; material below the
thresholds; copies split over tracks with each part below threshold; drum patterns (reported only); harmony shared at
the level of chord symbols or roots.
