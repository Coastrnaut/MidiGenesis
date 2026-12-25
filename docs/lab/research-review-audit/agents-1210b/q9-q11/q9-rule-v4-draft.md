# Q9 rule v4 draft: scoped reference overlap and injection (RP-373 follow-up)

Draft for research, 2026-12-24 (EST), brief R219. Doc-only: nothing built, run, sent or spent; no screen, oracle,
script or binary computed any value here. **v4 = `q9-rule-v3.md` (not edited; sha256 of its LF bytes
473dfbe7a8e62ef252178e310012cee71a9fe051f857a3b504c3ad64f4c559e1) with five changes** that close the edges found by
`q9-cases-v4.md` (sha256 LF 8158402dd0598ba4..., research/paper worktree at e41489c2ba) and its second reading (R218)
and lead ruling. **This file is outside the locked study.** v3 stays the rule of design v7.1 and its lock hash; v4
applies only if a later design adopts it and hashes it. Changed text is marked **[v4-n]**; the change list with one-line
reasons is §15; the re-worked V cases are §16. Sections without a marker are v3 text unchanged.

## 1. Scope and wording

Q9 is "no scoped reference overlap or injection under the registered rule". Q9 = 1 for a song iff 9a, 9b and 9c all
hold (primary rule), or iff 9a and 9b hold (automatic fallback, §12). 9d is a screen run once on the final binary
before H2, not a per-song check. Reports give 9a/9b (injection, process) and 9c (overlap alarm) separately per arm.

Results may say only "no listed reference material above the stated threshold" (primary) or "no injection of listed
reference material" (fallback). They never claim that a song is original, never claim copyright clearance and never
claim the absence of copied material in general. Q9 searches no sealed, restricted or external data.

## 2. Reference lists and provenance

Unchanged from v3 §2 (R, R_inj, row fields, provenance test (a)-(c), expected row count, pass Q9-1).

## 3. Event representation (per non-drum track of the song and of each R track)

1. Read note-on/off pairs per (track, channel, pitch); a note-on with velocity 0 is a note-off.
2. Quantise each onset tick t to the sixteenth grid with integer arithmetic for any PPQ:
   q(t) = floor((8t + PPQ) / (2 PPQ)), which is round(4t / PPQ) with exact halves rounded up. No floating point.
3. An **event** is the group of all notes of the track with the same q. Its pitch set P is the sorted set of distinct
   MIDI pitches (file order of chord notes is irrelevant; duplicate pitches at one onset collapse).
4. Event attributes: P; top = max(P); below = the sorted intervals top - p for every other p in P; IOI_in(i) = q(i) -
   q(i-1) for every event but the first. Velocity, duration, channel, track name and program are ignored.
5. **[v4-5a] First event of a run.** For a run whose first event is s, IOI_in(s) and top(s) - top(s-1) depend on an
   event outside the run. They are never compared or counted anywhere in this rule: not at offset 0 (§4), not in the
   interval count or the periodic test (§5).

## 4. Matching

Compare a song run s..s+k-1 (one song track) with an R run r..r+k-1 (one R track), any s, any r, any R track.

- **Offset 0** (the first event of the run): compare P (exact) or below (near) only. **[v4-5b]** Nothing else is
  compared at offset 0: no top interval and no IOI_in.
- **Offset j >= 1:** exact compares P and IOI_in; near compares (top(s+j) - top(s+j-1)), below and IOI_in.
- An event **mismatches** if a compared value differs.
- **Exact run:** no mismatching event. **Near run:** every window of 12 consecutive events inside the run holds at most
  one mismatch (a run shorter than 12 holds at most one mismatch in total). The rule never depends on where windows
  are anchored. **[v4-4a]** On a harmony track (§6) of the song, only exact runs are formed.
- Runs are maximal: extended in both directions while the rule holds. No time scaling, retrograde or inversion.
  **[v4-5c]** Only maximal runs go through §5 and §6; a sub-run of a maximal run is never filtered or counted on its
  own. The one exception is the period that stands in for a periodic run (§5).

## 5. Triviality filter (applied to each maximal run before thresholds)

The filter is evaluated on the song's events of the run (L = the run's length in events, s its first event).

**Tests.** A run counts only if all hold: at least 4 distinct pitch classes; at least 3 distinct values of top(i) -
top(i-1) for i > s inside the run **[v4-5a]**; not monotone stepwise (all |top(i) - top(i-1)| <= 2 with one sign, i > s);
not a single repeated pitch; pitch-class union not contained in one major or minor triad.

**Periodic runs.** A run is periodic if some p with **1 <= p <= L/2 [v4-2]** has event i equal to event i+p for every
i with both i and i+p in the run, comparing P for every such i and IOI_in for i > s only, and the span q(s+p) - q(s) <=
16 grid steps (one 4/4 bar). (p <= L/2 means the run holds its first p events at least twice over.) **[v4-1]** A
periodic run is not dropped. With p the smallest such value, it is replaced by its **period**, the events s..s+p-1;
the period is judged by the tests above (not by the periodic test again) and, if it passes them, enters §6 as a
filtered-in run of length p of the same kind (exact or near).

**[v4-3] Changed loops.** One changed pitch or onset inside a copied loop breaks the periodic test for every run that
contains it, so such a run is judged whole. This is intended: a loop copy with one changed event is a near copy of the
R material around it. When the loop's period is a filtered-in run of length >= 8, the loop copy fails 9c with or
without the change (by coverage unchanged, by a near run or coverage changed), so the change never alters the verdict.
When the period is shorter than 8 events or filtered out, the unchanged loop passes, and a change can make a long
near run count; that flip is stated as a known limit (§14), not hidden.

Filtered runs (and periods filtered out) are reported per arm and never fail.

## 6. 9c fail rule (per song track)

Order: quantise -> events -> maximal runs -> filter (periods replace periodic runs) -> thresholds. A track fails 9c iff
any of:

- a filtered-in exact run of length >= k_e = 16;
- a filtered-in near run of length >= k_n = 24;
- **coverage:** the union of the track's event indices that lie inside filtered-in runs (exact or near) of length >= 8
  covers >= 50% of the track's events **(exactly 50% fails) [v4-5d]**. Union means each event counts once however many
  runs contain it.

Short tracks: a track with fewer than 8 events cannot fail 9c (reported); a track with 8-15 events can fail only by
coverage. Drums: tracks of the drum role (channel 10 by the sealed role map, not by pitch range) are excluded from the
fail rule; exact drum overlap of 4 or more bars is reported. **[v4-4b] A harmony track is a non-drum song track in which
at least half of the events hold two or more distinct pitches** (counted on the song's events, not by role name).
Chord-symbol or root-progression equality never fails; a harmony track fails only through exact runs (equal pitch sets
and, from offset 1, equal IOIs). So a progression moved in parallel to another key with the same voicing shape never
fails. A copy split over two song tracks is judged per track; the split is reported. Any failing track fails 9c for the
song.

## 7. 9a: empty initial state

Unchanged from v3 §7.

## 8. 9b: no injected reference

Unchanged from v3 §8. (Test (iii), "a note list that would fail §6 against R_inj", now uses this file's §4-§6.)

## 9. 9d: arm-neutral tool screen and bounded domain

Unchanged from v3 §9 (domain table, pass Q9-2, R never changes after its hash, collisions resolved only by restricting
the tool before H2).

## 10. Calibration and threshold-move log

Unchanged from v3 §10. The cases file becomes `q9-cases-v3.md` plus `q9-cases-v4.md` with the v4 expected values of §16
below; the 12-event window, the length-8 coverage floor, the filter (as written here) and the harmony-track definition
are fixed; only k_e, k_n and the 50% share move, and only upward.

## 11. Census receipt check

Unchanged from v3 §11.

## 12. Automatic fallback

Unchanged from v3 §12.

## 13. Departures from b98 part 4 §1

Unchanged from v3 §13 items 1-6. Item 4 (C21) still holds: v4 drops no run that v3 counted (see §15, monotonicity).

## 14. Known limits (stated in every report)

Retrograde, inverted, augmented or diminished, retimed, fragmented or reordered material; material below the
thresholds; copies split over tracks with each part below threshold; drum patterns (reported only); harmony shared at
the level of chord symbols or roots; **[v4-4c] a chord progression moved to another key in parallel, and any chord copy
that is only near (harmony tracks form exact runs only); [v4-3] a copied loop whose period is shorter than 8 events or
filtered out passes, while the same loop with one changed event can fail through one long near run.**

## 15. Changes from v3 (one line of reason each)

| Id | Item | Change (smallest wording) | Reason |
|---|---|---|---|
| v4-1 | (1) repeat count, V01/V06 | §5: a periodic run is replaced by its period (smallest p), not dropped | v3 dropped the long loop runs but kept the two one-cell edge runs, so coverage fell as repeats rose (x2-x4 fail, x5+ pass); counting one period per diagonal makes every repeat count give the same verdict as one copied cell |
| v4-2 | (2) p = L-1 gap, V11 (and V07) | §5: "1 <= p <= L - 1" becomes "1 <= p <= L/2" | a run is only periodic if it holds a whole repeat of its period; v3 filtered an exact 16-event one-bar copy whose first and last events were equal from one comparison |
| v4-3 | (3) changed pickup, V04/V05 | §5 note plus §14 line | states the near-run outcome as intended; with v4-1 the unchanged loop (V01) also fails, so the change no longer moves the verdict, and the remaining flip (short-period loops) is named as a limit |
| v4-4 | (4) harmony track, V19 | §4 and §6 define it by content (at least half the events are chords) and form only exact runs on it; §14 line | the lead's v3 ruling (the §6 sentence wins) becomes text: a transposed parallel progression passes; exact chord copies (C30) still fail |
| v4-5 | (5) four shared readings | §3.5, §4 offset 0, §4 maximal runs, §6 "exactly 50% fails" | the four readings both readers took (R216, R218) become rule text; §3.5 also settles cases-v4 ambiguity 2 (the interval into s is not counted in §5) |

**Monotonicity (checked by reasoning, not by script).** Outside harmony tracks, every run that v3 filters in is
filtered in under v4: a run not periodic for some p <= L-1 is not periodic for p <= L/2, and v4-1 only adds periods
where v3 dropped runs. So every v3 fail outside harmony tracks still fails, and v4 can only add fails. I went through
the 52 v3 song cases by their construction: none changes (C02-C04, C08-C11, C47 periods are filtered out or shorter
than 8; C05, C06, C30 are harmony tracks with no near-run dependence, C30 fails by exact 24; C26 has no periodic run and
keeps 49%). This is a reasoning check only; Q9R must recompute the C rows under v4 before any use (open).

**New cost, stated plainly.** V15, a realistic chance overlap (a common melodic turn in the same rhythm), now fails at
exactly 50% coverage, where v3 filtered it as periodic at p = L-2. It now has the same verdict as its one-note variant
V16. If the calibration of §10 shows such false fails, the remedy is the upward move of the 50% share, not a filter
change.

## 16. The 20 v4 cases re-worked by hand under this rule

Conventions and R tracks as in `q9-cases-v4.md`. 9a = 9b = 1 in every case, so Q9 primary = 9c and Q9 fallback = 1.
Hand-worked, one reader, not rechecked (open until a second reader recomputes it).

| Case | v3 9c | v4 9c | Changed? Why (v4 working) |
|---|---|---|---|
| Q9-V01 LP16x5 | 1 (union 40%) | **0** | Yes (v4-1). Diagonals d = 8m: runs of length 40-8\|m\| >= 16 are periodic at p = 8 (no smaller p; span 16) and each becomes its period, one full cell (6 pitch classes, 5 distinct intervals for i > s: filtered in, length 8). Periods: m >= 0 -> 1-8; m = -1, -2, -3 -> 9-16, 17-24, 25-32; edge run m = -4 (L 8, p <= 4 impossible) -> 33-40. Union 40/40 |
| Q9-V02 LP17x5 | 0 (exact 40) | 0 | No. p = 8 span 17 > 16; no other p. Exact 40 |
| Q9-V03 LP16x5 +4 phase | 1 | **0** | Yes (v4-1), as V01 |
| Q9-V04 changed pickup pitch | 0 (near 25) | 0 | No change of verdict (v4-3 intended). Near 16-40 (L 25): P(16) = 71 occurs once, so no p; filtered in; near 25 >= 24. Also exact 1-15 (p = 8 > 15/2, not periodic, filtered in) and the periods of the other diagonals: union 40/40 |
| Q9-V05 changed pickup onset | 0 (near 25) | 0 | No change of verdict (v4-3). Near 16-40: p = 8 fails on IOI_in(17) = 1 against 2 (17 > s); P(17) = 60 pairs with another pitch for every other p <= 12. Filtered in, near 25 |
| Q9-V06 LP16x4 | 0 (union exactly 50%) | 0 | Verdict same, reason changed (v4-1): periods 1-8, 9-16, 17-24 and edge 25-32 give union 32/32, no longer a 50% boundary |
| Q9-V07 ARCH8 + 4 originals | 1 (filtered at p = 7) | **0** | Yes (v4-2). Run 1-8: p <= 4 compares 72 with 76, 79, 83, 81, so not periodic; filtered in (7 pitch classes, 5 distinct intervals for i > s). Union 8/12 = 67% |
| Q9-V08 ARCH8-B | 0 | 0 | No. Not periodic; union 8/12 |
| Q9-V09 CELL4x2 | 1 | 1 | No. Run 1-8 periodic at p = 4 (4 <= 8/2, span 8); period 1-4 has length 4 < 8, so it counts toward nothing; no other run reaches 8. Union 0/12 |
| Q9-V10 ARCH8-W | 0 | 0 | No. p <= 4: 72 does not recur; filtered in; union 8/12 |
| Q9-V11 SIX16 + 24 originals | 1 (filtered at p = 15) | **0** | Yes (v4-2). Run 1-16: for p <= 8, P(1) = 72 meets 74, 76, 79, 81, 79, 77, 76, 74, so not periodic; filtered in (7 pitch classes). Exact 16 >= k_e |
| Q9-V12 SIX16-B | 0 | 0 | No. Exact 16 |
| Q9-V13 bass in melody rhythm | 1 | 1 | No. No run longer than 3 |
| Q9-V14 repeated-note melody | 1 | 1 | No. No run reaches 8 |
| Q9-V15 stepwise turn | 1 (filtered at p = 6) | **0** | Yes (v4-2). d = -6 run 7-14, L 8, pitches 60 62 64 65 64 62 60 62: p <= 4 compares 60 with 62, 64, 65, 64, so not periodic; filtered in (4 pitch classes, intervals {+2,+1,-1,-2}). Union 8/16 = 50%, and exactly 50% fails. The new false fail of §15 |
| Q9-V16 V15 with e14 = 59 | 0 (50%) | 0 | No. Same run, not periodic; union 8/16 = 50% |
| Q9-V17 transposed cliché, 18 events | 0 (50%) | 0 | No. Run 1-9 (L 9): p <= 4 pairs 62 with 64, 66, 67, 66, so not periodic; filtered in; union 9/18 = 50% |
| Q9-V18 V17 + one event | 1 (47%) | 1 | No. Same single run; union 9/19 = 47% |
| Q9-V19 progression transposed -5 | ambiguous (lead ruling: 1) | 1 | Text now decides (v4-4). Every event is a 4-note chord, so it is a harmony track: only exact runs form, and P is equal only for song G = RCP G (length 1) |
| Q9-V20 progression voice-led in G | 1 | 1 | No. Harmony track; exact runs of length 1 only |

**v4 totals.** 9c = 1: V09, V13, V14, V18, V19, V20 (6). 9c = 0: V01-V08, V10-V12, V15-V17 (14). Changed from v3:
V01, V03, V07, V11, V15 (1 -> 0) and V19 (ambiguous -> 1, by text). Boundary pairs left: V11/V12 now agree (both fail),
V07/V08 agree, V01/V02 agree, V15/V16 agree; the remaining boundaries are the coverage share (V17 50% / V18 47%) and
the period length 8 (V09 passes, V01 fails).

## 17. Not done

No second reader has recomputed §16 or the C-row monotonicity check of §15 (both open). No fixture, oracle or screen
was run. The harmony-track definition by content (rather than by the sealed role map) is my choice: the role map has no
named harmony role I could cite, and content is deterministic; research may prefer the role map, which changes none of
V19/V20 or C05/C06/C30.

## Second reading (R220, 2026-12-24 21:15 EST) and research-lead ruling

A blind second reader worked V01-V20 from this draft alone: 20 of 20 agree with section 16. Of C01-C52, 12 were worked under
v4 and all keep their v3 values; 40 are not yet worked.

The claim in section 13 that v4 never removes a run v3 counted fails on harmony tracks. Counterexample: copy RC whole and change
one inner voice in chords 8, 16 and 24. Under v3 near runs cover 24 of 24 and the song fails; under this draft only exact runs
form on a harmony track, none reaches 8 events, and the song passes. A melody with a two-note chord at every second event behaves
the same way.

Ruling: this draft must not weaken detection of near copies of chord parts. The next draft keeps near runs on harmony tracks,
judged by chord pitch sets (for example, equal in all but one voice), and lets only transposed parallel progressions pass
(V19). Section 13 is narrowed to what is proven, section 14 names changed-chord near copies, and all of C01-C52 are worked
under the next draft before it replaces v3.
