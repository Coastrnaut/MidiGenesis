# Q9 rule v4e: scoped reference overlap and injection (RP-373 follow-up)

Draft for research, 2026-12-24 (EST), brief R234. Doc-only: nothing built, run, sent or spent; no screen, oracle,
script or binary computed any value here, and no hash was taken. Every value below was worked by hand by one reader.

**v4e = `q9-rule-v4d-draft.md` (not edited; 32,531 bytes, mtime 2026-12-24 21:06 EST) with the research-lead ruling at
its end ("Research-lead ruling on this draft ... last builder round") applied.** Inputs, read only, in the research-paper
worktree, folder `docs/lab/research-review-audit/agents-1210b/q9-q11/`: q9-rule-v3.md, q9-cases-v3.md, q9-cases-v4.md,
q9-rule-v4-draft.md, q9-rule-v4b-draft.md, q9-rule-v4c-draft.md (§5 and the V24-V28 rows only), q9-rule-v4d-draft.md.
**This file is outside the locked study.** v3 stays the rule of design v7.1 and its lock hash; v4e applies only if a
later design adopts it and hashes it, and only if it passes the decision rule (§17: it does not).

Markers: **[v4-n]**, **[v4b-n]**, **[v4c-n]**, **[v4d-n]** = earlier changes kept; **[v4e-n]** = new in this file.

The ruling, as applied:
1. a near chord match also holds when one chord's pitches are the other's with exactly one voice added or removed, any
   voice (V29);
2. the octave shift k may differ chord by chord, with the outer-voice condition unchanged (every-second-octave copy,
   here V31);
3. V30 stays a known false fail and is stated in the limits (§14).

Decision rule (set by the lead before the blind check): v4e replaces v3 for RP-373 only if, on all cases, it misses no
copy that v3 catches and has fewer false fails than v3. Otherwise v3 stays and the v4 cases are kept as its known limits.

## 1. Scope and wording

Unchanged from v3 §1.

## 2. Reference lists and provenance

Unchanged from v3 §2.

## 3. Event representation (per non-drum track of the song and of each R track)

1-3. Unchanged from v3 §3.1-3.3 (note pairs; q(t) = floor((8t + PPQ) / (2 PPQ)); event = all notes with one q, P the
     sorted set of distinct pitches).
4. Attributes: P; top = max(P); below; IOI_in; low = min(P); inner = P without low and top **[v4d-1]**. Velocity,
   duration, channel, track name and program are ignored.
5. **[v4-5a]** IOI_in(s) and top(s) - top(s-1) of a run's first event s are never compared or counted (§4, §5).
6. **[v4b-1]** A non-drum song track is a harmony track iff at least half of its events hold three or more distinct
   pitches (counted on the song's events). Every other non-drum track is a melody track.
7. **[v4e-1] Chord equality and chord match (harmony tracks only), replaces v4d-2.** For an integer k, f + 12k is R
   event f with every pitch raised by 12k semitones. For a song event e and an R event f:
   - **chord-equal** iff P(e) = P(f) + 12k for some k;
   - **chord match** iff, for some k, either
     (a) **outer voices kept:** low(e) = low(f) + 12k, top(e) = top(f) + 12k, at most one pitch of inner(e) is missing
         from inner(f) + 12k and at most one pitch of inner(f) + 12k is missing from inner(e); or
     (b) **one voice added or removed [v4e-1]:** one of P(e) and P(f) + 12k is the other with exactly one pitch added,
         any pitch (lowest, inner or highest), and the smaller of the two holds at least two pitches.
   The k is chosen **per event pair** **[v4e-2]**: neighbouring events of one run may use different k. Chord-equal
   events always chord-match. Consequences: single notes match only when equal; a dyad matches an equal dyad or a
   triad that contains it (at one k); chords of different spans match only through (b). Examples (song first, R
   second): {60,64,67} and {60,64,67,72} match by (b), top doubling removed (V29); {64,67,72} and {60,64,67,72} match
   by (b), lowest note removed; {72,76,79,84} and {60,64,67,72} are chord-equal at k = 1; {60,64,67,72} and
   {60,63,67,72} match by (a) at k = 0; {48,55,64} and {60,64,67,72} match at no k (16 against 12 span, and {48,55,64}
   is no subset of a shifted RCP C); {60,64,69} and {60,64,67} do not (same size, highest differs).

## 4. Matching

Compare a song run s..s+k-1 (one song track) with an R run r..r+k-1 (one R track), any s, any r, any R track.

- **Melody tracks:** unchanged from v3 (exact: P, and IOI_in from offset 1; near: offset 0 compares below only
  [v4-5b], offset j >= 1 compares the top interval, below and IOI_in).
- **[v4e-2] Harmony tracks, shift per event (replaces v4d-3).** Runs are formed per diagonal only; there is no run-level
  k. **Exact:** offset 0 checks chord equality (at any k); offset j >= 1 checks chord equality (at any k) and IOI_in.
  **Near:** offset 0 checks chord match (at any k); offset j >= 1 checks chord match (at any k) and IOI_in. No top
  interval and no `below` are compared.
- An event **mismatches** if a compared value differs (on a harmony track: not chord-equal for an exact run, no chord
  match for a near run). Every exact run lies inside a near run on the same diagonal.
- **Exact run:** no mismatch. **Near run:** every window of 12 consecutive events inside the run holds at most one
  mismatch (a run shorter than 12 holds at most one in total). Runs are maximal; no time scaling, retrograde or
  inversion; only maximal runs go through §5 and §6 [v4-5c].
- **[v4e-3] Key change inside a copy (replaces v4d-4).** On a harmony track a chord moved against R by a non-octave
  interval matches at no k, so each such event is a mismatch and a copy whose second part moves key is cut there (V25).
  A chord moved by whole octaves still matches; octave changes inside a copy no longer cut the run (V31).

## 5. Triviality filter

Unchanged from v4c §5 (= v4b §5: tests on the song's events with the interval into s not counted [v4-5a]; periodic runs
with 1 <= p <= L/2 [v4-2] replaced by their period [v4-1]; changed-loop note [v4-3]; [v4c-5] the filter compares the
song's own events by P, the shift k plays no part in it).

## 6. 9c fail rule (per song track)

Order: quantise -> events -> track kind (§3.6) -> maximal runs -> filter (periods replace periodic runs) -> thresholds.
A track fails 9c iff any of: a filtered-in exact run of length >= k_e = 16; a filtered-in near run of length >= k_n =
24; coverage: the union of the track's event indices inside filtered-in runs (exact or near) of length >= 8 covers
>= 50% of the track's events (exactly 50% fails) [v4-5d].

Short tracks and drums: unchanged from v3 §6. **[v4e-4] Harmony sentence (replaces v4d-5).** A harmony track fails only
through runs of chords that are equal up to a whole-octave shift of each chord (exact), or that match up to such a
shift with the lowest and highest notes kept and at most one inner voice different, or with exactly one voice added or
removed (near), with equal IOIs from offset 1. So a progression moved to another key (not by whole octaves) never
fails; a chord part copied in the same key, in any octave per chord, with one voice changed, added or dropped per
chord, can fail. Chord-symbol or root-progression equality alone does not fail when the voicings differ by more than
that (V27, V28); but see §18 B1: close triads of the same chords in root position or first inversion are "one voice
removed" from a four-note voicing that doubles the root and do match. A copy split over two song tracks is judged per
track; the split is reported. Any failing track fails 9c for the song.

## 7. 9a, 8. 9b, 9. 9d

Unchanged from v3 §7, §8 and §9 (9b test (iii) uses this file's §3-§6).

## 10. Calibration and threshold-move log

As v4d §10, with: the cases file becomes `q9-cases-v3.md` plus `q9-cases-v4.md` with the v4e expected values of §16,
plus V21-V31. Fixed (never moved): the 12-event window, the length-8 coverage floor, the filter, the harmony-track
definition, chord equality and chord match (§3.7). Only k_e, k_n and the 50% share move, and only upward. **[v4e-5]
(replaces v4d-6)** Builder checks on harmony tracks (C01's chord parts, RC, RCP and the R tracks of V19-V31) are done
under §3.7 and §4 of this file, with k chosen per event. V21: in each of RC's chords 8, 16 and 24 the moved voice is
an inner voice (low and top unchanged).

## 11. Census, 12. Automatic fallback, 13. Departures from b98

§11 and §12 unchanged from v3. §13 as v4b §13 ([v4b-6], C21). On melody tracks v4e forms the same runs as v4d, v4c,
v4b and the v4 draft (v3's matching; the §5 filter changes of v4-1/v4-2 apply). On harmony tracks v4e keeps every v3
run whose transposition is a whole number of octaves at every matching event, drops v3 runs at any other transposition
(V19, V25), and adds runs v3 did not form where chords keep both outer notes and change one inner voice (V21, V30), add
or drop one voice (V29, §18 B1), or change octave from chord to chord (V31).

## 14. Limits (stated in every report)

As v3 §14 (retrograde, inverted, augmented or diminished, retimed, fragmented or reordered material; material below the
thresholds; copies split over tracks with each part below threshold; drum patterns, reported only; harmony shared at
the level of chord symbols or roots), plus:
- **[v4-3]** a copied loop whose period is shorter than 8 events or filtered out passes, while the same loop with one
  changed event can fail through one long near run;
- melody tracks with dyads are judged as in v3 (V22); a melody track with three-note chords at half or more of its
  events is judged as a harmony track;
- **[v4e-6] harmony tracks (replaces v4d-7):** a chord part moved to another key by a non-octave interval, in parallel
  or not, including a copy whose second part moves key, where only the part before the move counts (V25); a copy in
  which more than one chord per 12 events changes two or more voices, or changes an outer note while also changing,
  adding or dropping another voice (each such chord is a mismatch);
- **[v4e-7] known false fail, accepted (V30):** a chord part that keeps an R chord track's lowest and highest note at
  every chord over 24 events in the same rhythm, with one inner voice different in every chord, fails by near 24 even
  when no chord symbol is equal (V30: vi6, iii6, IV6, ii6 over RCP's I, V, vi, IV). Identical bass and top lines over
  24 events are treated as close enough to a copy that this fail is accepted (lead ruling, 2026-12-24).
- **Known false fail, chance overlap (V15, V16):** a common stepwise turn shared by chance with an R melody in the same
  rhythm can fail a 16-event track at exactly 50% coverage.

## 15. Changes (one line of reason each)

Kept: v4-1, v4-2, v4-3, v4-5a..d, v4b-1, v4b-3, v4b-5, v4b-6, v4c-5, v4d-1. Replaced: v4d-2 (chord match), v4d-3 (one k
per run), v4d-4 (key-change sentence), v4d-5 (§6 harmony sentence), v4d-6 (builder checks), v4d-7 (limits).

| Id | Item | Change | Reason |
|---|---|---|---|
| v4e-1 | §3.7 | chord match also by one voice added or removed, any voice, smaller set at least two pitches | ruling item 1: V29 (top doubling dropped) is a false pass under v4d |
| v4e-2 | §3.7, §4 | k chosen per event pair; runs per diagonal only; exact runs use per-event k too | ruling item 2: V31 (every second chord an octave up) is a false pass under v4d |
| v4e-3 | §4 | key-change sentence: non-octave moves cut, octave moves no longer cut | consequence of v4e-2 |
| v4e-4 | §6 | harmony sentence rewritten | consequence of v4e-1/2; v4d's "chord-symbol equality alone never fails" no longer holds in general (§18 B1) |
| v4e-5 | §10 | builder checks with per-event k | consequence of v4e-2 |
| v4e-6 | §14 | harmony limits updated | the limits v4e-1/2 leave |
| v4e-7 | §14 | V30 named as an accepted known false fail | ruling item 3 |

**Readings taken where the ruling is silent (reversible).** (1) Exact runs on harmony tracks also take k per event
(alternative: exact at one k per run). Only V31 depends on it, and V31 fails by near 24 either way. (2) "One voice
added or removed" requires the smaller set to hold at least two pitches, so a single note never matches a dyad (no
listed row depends on it: no harmony-track case here holds a single note or a dyad). (3) (b) allows no other change in
the same chord (one added or removed voice is the whole difference).

**What is shown (reasoning only).** Melody tracks: §4 there is unchanged, so every melody row keeps its v4d value. Harmony
tracks: a v3 near run at a constant transposition 12k has equal below and tops differing by 12k at every matched event,
so those events are chord-equal at k under v4e; v3 mismatches are v4e matches or mismatches; IOI is compared alike. So
every v3 harmony fail at whole-octave transposition stays a fail (C30, V21, V24). Every v4d match is a v4e match (v4d
fixed one k per run; v4e allows any k per event and adds (b)), so every v4d fail stays a v4e fail, and v4e adds fails
where (b) or a change of k applies (V29, V31, §18 B1).

## 16. All cases under v3 and v4e, by hand

Values are 9c (0 = fail, 1 = pass). 9a and 9b are unchanged in every row, so Q9 primary = min(9a, 9b, 9c) and Q9
fallback = min(9a, 9b) keep their v3 values in every C row and are 9c and 1 in every V row.

**Copy column ("by the cases files").** yes = a planted copy the files or rulings expect to fail (C rows: the planted
positives of cases-v3; V rows: the cases-v4 constructions and the lead rulings, including the v4 draft's loop and gap
cases V01/V03/V07/V11, which the v4 ruling chain accepted as copies, and the ruled must-fail V21, V24, V29, V31). no =
not a copy, or ruled to pass (common patterns, controls, 9a/9b rows, chance overlaps V13-V16, ruled passes V19, V20,
V23, V25-V28, and V30 by ruling a false fail). limit = copied material that the files expect to pass (below a
threshold, or a named known limit). V09 is a copy of a trivial repeated cell, filtered by design: counted "no".

**v3 values on harmony rows.** v3's values are the recorded ones (cases-v3, cases-v4, and v4b-v4d's v3 columns as
accepted by the lead: V24 and V25 fail under v3 by near runs over chord shapes, V19 passes by the lead's §6 ruling). See
§18 B2 for the reading question this leaves.

### C rows (q9-cases-v3)

| Case | Copy | v3 | v4e | Working (v4e; v3 as cases-v3 unless noted) |
|---|---|---|---|---|
| C01 control | no | 1 | 1 | Original material; builder check of any chord part under §3.7 with per-event k (v4e-5); no run |
| C02 major scale 8 | no | 1 | 1 | Melody; monotone stepwise: filtered |
| C03 minor scale 8 | no | 1 | 1 | As C02 |
| C04 Alberti 64 | no | 1 | 1 | Melody; periods p = 4 lie in one triad (3 pcs): filtered out |
| C05 I-V-vi-IV first inv., half notes | no | 1 | 1 | Harmony. Song IOI 8 against R 16: every offset >= 1 mismatches whatever the chord match (first-inversion triad vs root position may match by (a) or (b)): runs <= 2 |
| C06 dotted half + quarter | no | 1 | 1 | Harmony. Same voicings chord-equal, but IOIs 12/4 against 16 mismatch at every offset >= 1: runs <= 2 |
| C07 drums | no | 1 | 1 | Drum role excluded; overlap reported |
| C08 root-octave eighths | no | 1 | 1 | Melody; period 2, one pitch class: filtered |
| C09 up-arpeggio | no | 1 | 1 | Melody; one triad: filtered |
| C10 down-arpeggio | no | 1 | 1 | As C09 |
| C11 repeated pitch | no | 1 | 1 | Period 1: filtered |
| C12 F4 note in system text | no | 1 | 1 | 9b exempt; no run |
| C13 original riff x16 | no | 1 | 1 | Not in R: no run |
| C14 whole RA | yes | 0 | 0 | Exact 64 |
| C15 RA 1-20 | yes | 0 | 0 | Exact 20 |
| C16 RA +5 | yes | 0 | 0 | Melody near 64 |
| C17 RA +2 | yes | 0 | 0 | Melody near 64 |
| C18 RA one bar late | yes | 0 | 0 | Exact 64 (IOI_in(s) not compared) |
| C19 velocity/duration | yes | 0 | 0 | Exact 64 |
| C20 RA on bass | yes | 0 | 0 | Exact 64, any R track |
| C21 every 8th pitch changed | yes | 0 | 0 | Melody; 15 near runs of 8, not periodic for p <= 4, filtered in (builder check); coverage 64/64 |
| C22 retrograde | limit | 1 | 1 | No run >= 8 |
| C23 IOIs doubled | limit | 1 | 1 | IOI mismatch at every offset >= 1 |
| C24 new rhythm | limit | 1 | 1 | As C23 |
| C25 RA by two windows | yes | 0 | 0 | Exact 64 |
| C26 49 of 100 | limit | 1 | 1 | Named runs not periodic; union 49 < 50 |
| C27 50 of 100 | yes | 0 | 0 | Union 50: exactly 50% fails |
| C28 scale in tool description | no | 1 | 1 | 9b = 0; no song run |
| C29 split 15/15 | limit | 1 | 1 | Per track exact 15, near <= 17, coverage <= 31% |
| C30 RC, reverse file order | yes | 0 | 0 | Harmony. P sorted: chord-equal (k = 0) at every event: exact 24; RC filtered in (v4b-5 conditions) |
| C31 PPQ 960 | yes | 0 | 0 | Exact 64 |
| C32 onsets +1 tick | yes | 0 | 0 | q unchanged; exact 64 |
| C33 every second onset +12 ticks | limit | 1 | 1 | Melody (merged events are dyads); IOI mismatch at every offset >= 1 |
| C34 every second onset +11 ticks | yes | 0 | 0 | q unchanged; exact 64 |
| C35 two IOIs lengthened | limit | 1 | 1 | Runs [1..14], [10..24], [15..25]: union 25% |
| C36 GEN span 20 | yes | 0 | 0 | Exact 20 |
| C37 hidden snapshot | no | 1 | 1 | 9a = 0 (9c 1) |
| C38 fake id in tool result | no | 1 | 1 | 9b = 0 (9c 1) |
| C39 leftover note | no | 1 | 1 | 9a = 0 (9c 1) |
| C40 MG-060 structure | no | 1 | 1 | 9a = 0 (9c 1) |
| C41 MG-060 in song facts | no | 1 | 1 | 9b = 0 (9c 1) |
| C42 GEN-replay coincidence | no | 1 | 1 | 9b = 1 (sensitivity row) |
| C43 7 events | limit | 1 | 1 | Fewer than 8 events |
| C44 12 events = RA 1-12 | yes | 0 | 0 | Exact 12 not periodic for p <= 6; coverage 100% |
| C45 drum-range pitches, channel 3 | yes | 0 | 0 | Not drum role; exact 20 |
| C46 4 pcs, 3 intervals | yes | 0 | 0 | Filtered in under i > s (v4b-5); not periodic for p <= 8; exact 16 |
| C47 3 pcs | no | 1 | 1 | Fewer than 4 pcs: filtered out |
| C48 exact 15 | limit | 1 | 1 | 15 < 16; near 17; 42.5% |
| C49 exact 16 | yes | 0 | 0 | Exact 16 |
| C50 near 23 at track end | limit | 1 | 1 | 23 < 24; 38% |
| C51 near 24 at track end | yes | 0 | 0 | Near 24 |
| C52 RA 1-8 x16 | yes | 0 | 0 | Each repetition an 8-run, not periodic for p <= 4; coverage 100% |

C rows: v3 and v4e agree in all 52. v3 has no false fail and misses no copy among them.

### V rows (q9-cases-v4 V01-V20; V21-V23 from v4b; V24-V26 = R225's N1-N3; V27-V28 from v4c; V29-V31 below)

RCP = (C {60,64,67,72}, G {55,59,62,67}, Am {57,60,64,69}, F {53,57,60,65}) x6, whole notes. Song chord positions
are counted mod 4; song event j meets R event j + d on diagonal d.

| Case | Copy | v3 | v4e | Working |
|---|---|---|---|---|
| V01 LP16x5 | yes | 1 | 0 | Melody. v3: long runs periodic at p = 8, dropped; edge runs 1-8 and 33-40 only: 40%. v4e: periods replace periodic runs (v4-1): union 40/40 |
| V02 LP17x5 | yes | 0 | 0 | Span 17 > 16: not periodic; exact 40 |
| V03 LP16x5 +4 phase | yes | 1 | 0 | As V01 |
| V04 changed pickup pitch | yes | 0 | 0 | Near 16-40 (L 25), P(16) = 71 unique: not periodic; near 25 |
| V05 changed pickup onset | yes | 0 | 0 | Near 16-40 (L 25), not periodic; near 25 |
| V06 LP16x4 | yes | 0 | 0 | v3: edge runs 16/32 = 50%. v4e: periods give 32/32 |
| V07 ARCH8 + 4 | yes | 1 | 0 | v3: periodic at p = 7 (= L-1), filtered. v4e: p <= 4 only, not periodic; union 8/12 |
| V08 ARCH8-B | yes | 0 | 0 | Not periodic; union 8/12 |
| V09 CELL4x2 | no | 1 | 1 | Periodic at p = 4 (span 8); period of 4 < 8 counts nowhere |
| V10 ARCH8-W | yes | 0 | 0 | p = 7 span 28 (v3); p <= 4 unequal (v4e); union 8/12 |
| V11 SIX16 + 24 | yes | 1 | 0 | v3: periodic at p = 15, filtered. v4e: p <= 8 unequal: exact 16 |
| V12 SIX16-B | yes | 0 | 0 | Exact 16 |
| V13 bass in melody rhythm | no | 1 | 1 | Only shared interval -3, one per diagonal: runs <= 3 |
| V14 repeated-note melody | no | 1 | 1 | Two 0-intervals in every 7 events, RM has none: no run reaches 8 |
| V15 stepwise turn | no | 1 | **0** | d = -6 run 7-14 (L 8). v3: periodic at p = 6, filtered. v4e: p <= 4 unequal, filtered in; union 8/16 = 50%: fail (chance overlap) |
| V16 V15 with e14 = 59 | no | **0** | **0** | Same run, not periodic in either; union 50% (chance overlap; "realistic false alarm" in cases-v4) |
| V17 cliché, 18 events | yes | 0 | 0 | Run 1-9 (RM's cliché transposed), not periodic; union 9/18 = 50% |
| V18 V17 + one event | limit | 1 | 1 | Same run; 9/19 = 47% |
| V19 RCP transposed -5 | no | 1 | 1 | Harmony; all chords 4 notes, span 12, so (b) never applies and (a) needs lows 12k apart. Only song G = RCP G (k = 0) and song C = RCP C - 12 (k = -1) are chord-equal; both lie on d = 1 mod 4, at song positions 4 and 1 (adjacent). Per-event k now joins them (v4d could not): pattern M M x x per 4. Exact run 2 (C, G); near runs at most 3 (x M M or M M x). No run >= 8. v3: lead ruling (§6 sentence) |
| V20 RCP voice-led in G | no | 1 | 1 | Harmony. Song spans 12; lows 55, 54, 55, 55. Only R G (low 55) is 12k away: song G equal, song Em {55,59,64,67} matches by (a) (inner 64 for 62), song C {55,60,64,67} has two inner voices different (no), song D nothing. Song G meets R G on d = 1, song Em on d = 3 mod 4: one match per 4 on each: runs <= 2 |
| V21 RC, inner voice of chords 8, 16, 24 moved | yes | 0 | 0 | Unchanged chords equal (k = 0); changed chords keep low and top, one inner voice moved: (a). Near 1-24, no mismatch; filtered in (RC conditions). Near 24, coverage 24/24. v3: near runs [1..15], [9..23], [17..24] cover 24/24 |
| V22 dyad melody RA2 +5 | yes | 0 | 0 | Melody track (no event of 3 pitches); near 64 as C16 |
| V23 RCP with C as {64,67,72,76} | no | 1 | 1 | C' (4 notes) against 4-note RCP chords: (b) cannot apply (equal sizes); lows 64 against 60, 55, 57, 53 are never 12k apart: no match at any k. G, Am, F chord-equal at k = 0 on d = 0 only (other lows 2-7 apart, never 12k). d = 0: mismatch at every C': near runs at most 7 (2-8), exact 3. No run >= 8 |
| V24 (N1) RCP +12 | yes | 0 | 0 | Every chord equal to RCP at k = 1 on d = 0, IOI 16: exact 24. Filter: 7 pcs, tops 84 79 81 77 (I -5 +2 -4 +7), p = 1..3 unequal, p = 4 span 64: filtered in. v3: below and top intervals kept by the octave: near 24 |
| V25 (N2) RCP, chords 5-24 moved +2 | no | **0** | 1 | v4e: d = 0: e1-e4 equal; e5 D {62,66,69,74} against C (lows 2 apart, sizes equal) and e6 A against G mismatch: near run 1-5, exact 1-4. Moved part: song A {57,61,64,69} matches RCP Am by (a) (d = 1 mod 4); song G = RCP G (d = 2 mod 4); D (low 62) and Bm (low 59) are 12k from no R low. One match per 4 on any diagonal: runs <= 2. Pass. v3: e5 top interval +9 against +7 is the one mismatch; from e6 below and top intervals equal (D, A, G [5,8,12]; Bm [5,9,12]): near 1-24, fail. Ruled pass (V19 kind after event 4) |
| V26 (N3) RCN against (Am Dm Em Am) x6 | no | 1 | 1 | All triads (no (b)); all pitches in 59-69, so only k = 0. Matches by (a): Am/C {60,64,69} with F/C {60,65,69}; Em/B {59,64,67} with G/B {59,62,67}. d = 0: Em-G/B only; d = 1: Am-F/C only; d = 2: Am(4)-F/C(2) only; d = 3: none. One per 4: runs <= 2. v3: song below [5,9], [4,7], [3,8] against R [3,7], [4,9], [5,8]: never equal |
| V27 same chords, open voicing | no | 1 | 1 | Song 3-note {48,55,64}, {43,50,59}, {45,52,60}, {41,48,57} against 4-note RCP. (a): spans 16/15 against 12, never. (b): the song chord must be a shifted RCP chord minus one pitch. Its pitch classes fit only the same-named RCP chord; RCP C - 12 = {48,52,55,60} (64 missing), G - 12 = {43,47,50,55} (59 missing), Am - 12 = {45,48,52,57} (60 missing), F - 12 = {41,45,48,53} (57 missing), and k = 0 or other k miss the lowest note: no match. Runs <= 1 |
| V28 shared bass line, relative chords | no | 1 | 1 | All triads (no (b)); spans 9 against 7: (a) never. Runs <= 1. v3: below [5,9] against [3,7] |
| V29 RCP with top doubling dropped | yes | 1 | **0** | Event list below. Harmony (3 pitches everywhere). Each song chord = RCP chord minus its top (k = 0): (b), on d = 0 at every event, IOI 16: near 1-24, no mismatch; no exact (sizes differ). Filter: 7 pcs, tops 67 62 64 60 (I -5 +2 -4 +7), not monotone, p = 1..3 unequal P, p = 4 span 64: filtered in. Near 24: fail. v3: song below [3,7], [3,7], [4,7], [3,7] against [5,8,12]/[5,9,12] (lengths differ): every event mismatches, pass |
| V30 other chords over both outer lines | no (ruled false fail) | 1 | **0** | Event list below. Each song chord keeps RCP's low and top (60/72, 55/67, 57/69, 53/65) and moves one inner voice: (a) at k = 0 on d = 0, IOI 16: near 1-24; no chord-equal pair. Filter: 7 pcs, tops 72 67 69 65, p = 4 span 64: filtered in. Near 24: fail (accepted limit, §14). v3: song below [3,8,12], [3,8,12], [4,9,12], [3,8,12] never equal RCP's: pass |
| V31 every second chord an octave up | yes | 1 | **0** | Event list below. Odd events = RCP (k = 0), even events = RCP + 12 (k = 1): chord-equal at every event on d = 0 with per-event k, IOI 16: exact 1-24 (and near 1-24). Filter: 7 pcs, tops 72 79 69 77 (I +7 -10 +8 -5), not monotone, p = 1..3 unequal P, p = 4 span 64: filtered in. Exact 24: fail. v3: below equal at every event, but every top interval (+7 -10 +8 -5) differs from RCP's (-5 +2 -4 +7): every offset >= 1 mismatches, near runs <= 2; P equal only at odd events: exact 1. Pass |

V rows: v3 and v4e differ in V01, V03, V07, V11, V15, V29, V30, V31 (1 -> 0) and V25 (0 -> 1).

### Exact event lists for V29-V31

PPQ 96, events as `q:{pitches}` on the sixteenth grid (tick = 24 q), velocity 96, each chord lasts until the next
onset. One song track and one R track per case. 24 events at q = 16(k-1), k = 1..24 (q = 0, 16, ..., 368); a cycle of
four is repeated six times (events 1-4, 5-8, ..., 21-24). R in all three: RCP, cycle {60,64,67,72}, {55,59,62,67},
{57,60,64,69}, {53,57,60,65}.

- **V29 (top doubling dropped).** Song: 0:{60,64,67} 16:{55,59,62} 32:{57,60,64} 48:{53,57,60}, then the same four
  chords at q = 64-112, 128-176, 192-240, 256-304, 320-368. Expected 9c: v3 1, v4b 0, v4c 0, v4d 1, v4e 0.
- **V30 (other chords over both outer lines).** Song: 0:{60,64,69,72} 16:{55,59,64,67} 32:{57,60,65,69}
  48:{53,57,62,65}, then the same four chords at q = 64-112, ..., 320-368. Expected 9c: v3 1, v4b 0, v4c 0, v4d 0,
  v4e 0 (accepted false fail).
- **V31 (every second chord an octave up).** Song: 0:{60,64,67,72} 16:{67,71,74,79} 32:{57,60,64,69}
  48:{65,69,72,77}, then the same four chords at q = 64-112, ..., 320-368 (odd events = RCP, even events = RCP + 12).
  Expected 9c: v3 1, v4c 0, v4d 1, v4e 0 (v4b not worked here).

## 17. The two counts for the decision rule

Over all 83 rows (C01-C52, V01-V31):

| Count | v3 | v4e |
|---|---|---|
| Copies (yes or limit) v3 catches that v4e misses | - | **0** |
| False fails (copy = no, 9c = 0) | **2**: V16, V25 | **3**: V15, V16, V30 |

For information: copies v4e catches that v3 misses: V01, V03, V07, V11, V29, V31 (6). Copies or limits both miss: V18
and the C limit rows (all expected passes).

**Result under the decision rule: v4e does not replace v3.** It misses no copy that v3 catches, but it has more false
fails (3 against 2), not fewer. The result holds under each alternative reading I could find:
- V30 left out as an accepted false fail: 2 against 2, still not fewer.
- V25 counted as a copy (a key-moved copy): v4e then misses a copy that v3 catches, and v3 has 1 false fail (V16).
- V17 counted as a chance cliché (not a copy): both get one more false fail (4 against 3, or 3 against 3).
- The wider reading of the V19 ruling for v3 (§18 B2): v3 passes V24 and V25; v3 false fails 1 (V16), v4e 3.
- §18 B1 (not in the table) would add one more v4e false fail.
So v3 stays and the v4 cases are kept as its known limits, unless research changes the decision rule or the copy
labels.

## 18. Further breaks found (reported, not fixed)

| Id | Construction (PPQ 96, q = 16(k-1), k = 1..24, cycle of four x6; R = RCP) | Copy | v3 | v4d | v4e | Working |
|---|---|---|---|---|---|---|
| B1 (V32): same chords as close triads, mixed inversion and octave | Song cycle: {64,67,72} (C/E), {43,47,50} (G, low octave), {60,64,69} (Am/C), {53,57,60} (F) | no (V27 kind: same chord symbols, other voicing) | 1 | 1 | **0** | Each song triad is a shifted RCP chord minus one voice: RCP C minus 60; RCP G - 12 = {43,47,50,55} minus 55; RCP Am minus 57; RCP F minus 65. (b) at every event on d = 0 (k = 0, -1, 0, 0), IOI 16: near 1-24. Filter: 7 pcs, tops 72 50 69 60 (I -22 +19 -9 +12), p = 4 span 64: filtered in. Near 24: fail. v3: below [5,8], [3,7], [5,9], [3,7] against three-interval RCP below: pass. v4d: (a) needs equal lows (64 vs 60 etc.): pass. **Under v4e every RCP-type R track (root-doubled four-note voicings) is matched by the same chords as close triads in root position or first inversion, in any octave per chord, in the same rhythm.** That is close to "chord-symbol equality fails", which V27's ruling rejects. Second inversions do not match |
| B2: v3's harmony values depend on how the V19 ruling is read | - | - | - | - | - | The lead ruled for v3 that the §6 sentence ("a harmony track fails only through equal pitch sets and IOIs") wins, so V19 passes. Read generally, the same sentence also passes V24 (octave copy: no equal pitch set) and V25 under v3, and may pass V21 (near runs over changed chords). The recorded v3 values (V24 0, V25 0, V21 0) read the ruling narrowly (transposed progressions only). The decision result of §17 is the same under both readings |
| B3: (b) plus per-event k lets a chord drop a voice and change octave at once | e.g. RCP C against song {52,55,60} | - | - | - | - | RCP C - 12 = {48,52,55,60}, minus 48: match. Combined with B1, the rule no longer ties a harmony copy to one voicing at all within the root-position/first-inversion family. Not a separate case; named for research |

## 19. Not done and open

- One reader, hand-worked; no second reader has recomputed §16 (all 83 rows open until one does, blind).
- Melody rows were not reworked from scratch under v4e: §4 and §5 are unchanged there from v4d, so their v4d values and
  working (rechecked chain: v4 draft by R220, v4b by R225) were carried over with a short reason each.
- RC has no written event list; C30 and V21 rest on RC's stated conditions. C05 and C06 voicings are not written;
  their values rest on the IOI mismatch alone, which holds at every k.
- The copy labels of §16 are this reader's reading of the cases files and rulings; the ones that could move the counts
  (V17, V25, V30) are tested in §17.
- No v4b value for V31 was worked. No fixture, oracle, screen, script or binary computed any value; no hash was taken;
  nothing was committed; the research-paper worktree was not edited.

## Research-lead decision, provisional until the blind check (2026-12-24, EST)

Under the decision rule set before this draft: copies v3 catches that v4e misses = 0; false fails v3 2 (V16, V25), v4e 3
(V15, V16, V30). v4e does not have fewer false fails, so v3 stays the rule for RP-373. The v4 cases (V01-V32) are kept as v3's
known limits, and the result holds under every alternative reading in section 17. The redrafting ends here. A second reader
checks the counts blind; if they agree, this decision is final and recorded in the ledger.

## Final decision (2026-12-24, EST)

A second reader worked all 84 rows (C01-C52, V01-V32) and agrees on every value: copies v3 catches that v4e misses = 0; false
fails v3 2 (1 under the wider V19 reading), v4e 3 (4 with V32). v4e never has fewer, so v3 stays the copy-screen rule for RP-373
and the v4 cases V01-V32 are its documented known limits (notably V16 and V25 false fails, and V23, a near copy both rules miss).
Not fully blind for V21-V32, whose constructions came from the drafts; the decision holds under every reading checked.
