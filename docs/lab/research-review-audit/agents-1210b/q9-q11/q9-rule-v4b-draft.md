# Q9 rule v4b: scoped reference overlap and injection (RP-373 follow-up)

Draft for research, 2026-12-24 (EST), brief R223. Doc-only: nothing built, run, sent or spent; no screen, oracle,
script or binary computed any value here. Every value below was worked by hand.

**v4b = `q9-rule-v4-draft.md` (not edited; sha256 of its LF bytes 22c2f40749033a1e...91144c34) with the research-lead
ruling at its end applied.** The draft itself is `q9-rule-v3.md` (sha256 LF 473dfbe7a8e62ef2...e1c559e1, not edited)
with five changes v4-1..v4-5. Inputs read in the research/paper worktree at 6ef3ddbe97, folder
`docs/lab/research-review-audit/agents-1210b/q9-q11/`: q9-rule-v3.md, q9-cases-v3.md (sha256 LF c0aea65e...b3d1fe),
q9-cases-v4.md (sha256 LF 8158402d...0df843), q9-rule-v4-draft.md including "Second reading (R220) and research-lead
ruling". **This file is outside the locked study.** v3 stays the rule of design v7.1 and its lock hash; v4b applies only
if a later design adopts it and hashes it.

Markers: **[v4-n]** = a draft change kept unchanged; **[v4b-n]** = new in this file. The change list is §15, the case
table (all of C01-C52 and V01-V20, plus three proposed cases V21-V23) is §16.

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
6. **[v4b-1] Harmony track.** A non-drum song track is a harmony track iff at least half of its events hold **three or
   more** distinct pitches (counted on the song's events, not by role name). Every other non-drum track is a melody
   track. A track whose chords are mostly two-note (dyads, octaves, power chords) is a melody track.
7. **[v4b-2] Chord match.** Two events e (song) and f (R) chord-match iff P(e) and P(f) **differ in at most one voice**:
   at most one pitch of P(e) is missing from P(f), at most one pitch of P(f) is missing from P(e), and they share at
   least two pitches. So equal sets match; one voice moved, added or dropped matches; single notes match only when
   equal; two dyads match only when equal. Example: {60,64,67,72} and {60,63,67,72} match; {60,64,67} and {64,67,72}
   (an inversion) match; {60,64,67,72} and {55,59,62,67} (transposed -5) do not.

## 4. Matching

Compare a song run s..s+k-1 (one song track) with an R run r..r+k-1 (one R track), any s, any r, any R track.

- **Exact (every track):** offset 0 compares P; offset j >= 1 compares P and IOI_in.
- **Near on a melody track:** offset 0 compares below only; offset j >= 1 compares (top(s+j) - top(s+j-1)), below and
  IOI_in. **[v4-5b]** Nothing else is compared at offset 0: no top interval and no IOI_in.
- **[v4b-3] Near on a harmony track:** offset 0 checks chord match (§3.7) only; offset j >= 1 checks chord match and
  IOI_in. No top interval and no `below` are compared. So near runs on a harmony track follow the chord pitch sets
  themselves, not their shape: a copy with one voice changed per chord is matched, a copy moved to another key is not.
- An event **mismatches** if a compared value differs (or, on a harmony track, the events do not chord-match).
- **Exact run:** no mismatching event. **Near run:** every window of 12 consecutive events inside the run holds at most
  one mismatch (a run shorter than 12 holds at most one mismatch in total). The rule never depends on where windows
  are anchored.
- Runs are maximal: extended in both directions while the rule holds. No time scaling, retrograde or inversion.
  **[v4-5c]** Only maximal runs go through §5 and §6; a sub-run of a maximal run is never filtered or counted on its
  own. The one exception is the period that stands in for a periodic run (§5).

(The draft's [v4-4a] "on a harmony track only exact runs are formed" is withdrawn; see §15.)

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
without the change, so the change never alters the verdict. When the period is shorter than 8 events or filtered out,
the unchanged loop passes, and a change can make a long near run count; that flip is a known limit (§14).

Filtered runs (and periods filtered out) are reported per arm and never fail.

## 6. 9c fail rule (per song track)

Order: quantise -> events -> track kind (§3.6) -> maximal runs -> filter (periods replace periodic runs) ->
thresholds. A track fails 9c iff any of:

- a filtered-in exact run of length >= k_e = 16;
- a filtered-in near run of length >= k_n = 24;
- **coverage:** the union of the track's event indices that lie inside filtered-in runs (exact or near) of length >= 8
  covers >= 50% of the track's events **(exactly 50% fails) [v4-5d]**. Union means each event counts once however many
  runs contain it.

Short tracks: a track with fewer than 8 events cannot fail 9c (reported); a track with 8-15 events can fail only by
coverage. Drums: tracks of the drum role (channel 10 by the sealed role map, not by pitch range) are excluded from the
fail rule; exact drum overlap of 4 or more bars is reported. **[v4b-4]** Chord-symbol or root-progression equality
never fails. A harmony track fails only through runs of equal pitch sets (exact) or of pitch sets that differ in at
most one voice (near), with equal IOIs from offset 1. So a progression moved in parallel to another key, with any
voicing, never fails; a chord part copied in the same key with one voice changed in some or all chords can fail. A copy
split over two song tracks is judged per track; the split is reported. Any failing track fails 9c for the song.

## 7. 9a: empty initial state

Unchanged from v3 §7.

## 8. 9b: no injected reference

Unchanged from v3 §8. (Test (iii), "a note list that would fail §6 against R_inj", now uses this file's §3-§6.)

## 9. 9d: arm-neutral tool screen and bounded domain

Unchanged from v3 §9.

## 10. Calibration and threshold-move log

Unchanged from v3 §10. The cases file becomes `q9-cases-v3.md` plus `q9-cases-v4.md` with the v4b expected values of
§16, plus V21-V23 if research adopts them. Fixed (never moved): the 12-event window, the length-8 coverage floor, the
filter as written here, the harmony-track definition (§3.6) and the chord match (§3.7). Only k_e, k_n and the 50% share
move, and only upward. **[v4b-5] Fixture reading.** Every builder check of `q9-cases-v3.md` ("every 8 consecutive
events pass the filter", "exactly 3 distinct top-intervals", "every song 8-event run still passes the filter") is done
under this file's §5, i.e. with the interval into a run's first event not counted. RC must also be built so that no run
of RC of length >= 16 is periodic (it has varied IOIs; this makes the stated condition explicit).

## 11. Census receipt check

Unchanged from v3 §11.

## 12. Automatic fallback

Unchanged from v3 §12.

## 13. Departures from b98 part 4 §1

Items 1-3, 5 and 6 unchanged from v3 §13. **[v4b-6] Item 4 (C21), narrowed to what is shown.** C21 is a single-note
melody track. On melody tracks v4b forms the same runs as v3 (§4 is unchanged there), and each of C21's 15 maximal near
runs of length 8 has no period p <= 4 (the builder check already excludes p <= 7) and passes the other tests under
§3.5 by the builder check of §10. So C21 fails by coverage 64/64 under v4b as under v3; this remains the ruled outcome.

No general claim is made that v4b keeps every run v3 counted. What is shown, by reasoning only (§15): on melody tracks,
under the "interval into s not counted" reading, v4b keeps every v3 filtered-in run and can only add fails. On harmony
tracks it does not: v4b drops every run that pairs chords at a nonzero transposition (V19 passes by design), and it
adds runs of one-voice-changed chords that v3 did not form (V23).

## 14. Known limits (stated in every report)

Retrograde, inverted, augmented or diminished, retimed, fragmented or reordered material; material below the
thresholds; copies split over tracks with each part below threshold; drum patterns (reported only); harmony shared at
the level of chord symbols or roots. **[v4b-7] On harmony tracks: a chord part moved to another key, in parallel or not;
changed-chord near copies in which more than one chord per 12 events differs from R in two or more voices (each such
chord is a mismatch), including re-voiced copies (V20); and a melody track with three-note chords at half or more of
its events, which is judged as a harmony track, so its transposed copies pass.** On melody tracks with dyads, transposed
and near copies are detected as in v3 (V22). **[v4-3]** A copied loop whose period is shorter than 8 events or filtered
out passes, while the same loop with one changed event can fail through one long near run.

## 15. Changes (one line of reason each)

Draft changes kept unchanged: v4-1 (periodic run replaced by its period), v4-2 (p <= L/2), v4-3 (changed-loop note and
limit), v4-5a..d (first event of a run, offset 0, maximal runs only, exactly 50% fails). Their reasons are in the
draft's §15.

| Id | Item | Change | Reason |
|---|---|---|---|
| v4b-1 | harmony track (replaces v4-4b) | defined by content at three or more pitches in at least half of the events (draft: two or more) | R220's second case: a melody with a two-note chord at every second event was a harmony track in the draft and lost near detection, including transposed copies that v3 caught; at three it stays a melody track and keeps v3's matching (V22) |
| v4b-2, v4b-3 | near runs on harmony tracks (replaces v4-4a) | near runs kept on harmony tracks, judged by chord match: pitch sets that differ in at most one voice (one moved, added or dropped; at least two shared), plus IOI_in from offset 1 | ruling: no weakening of near copies of chord parts; R220's counterexample (RC with one inner voice changed in chords 8, 16, 24) now fails by near 24 (V21); absolute pitch sets let only transposed progressions pass (V19) |
| v4b-4 | §6 harmony sentence | "fails only through equal or one-voice-different pitch sets with equal IOIs"; transposed progressions never fail | text of the ruling; replaces the draft's exact-only sentence |
| v4b-5 | §10 fixture reading | builder checks done under §3.5; RC has no periodic run of length >= 16 | C46, C21, C26 and RA/RC rely on builder checks whose interval count was ambiguous in v3 (cases-v4 ambiguity 2) |
| v4b-6 | §13 | item 4 narrowed to C21; no general "drops no run" claim | R220 showed the draft's general claim false on harmony tracks; v4b also changes harmony runs in both directions |
| v4b-7 | §14 | names transposed chord parts, changed-chord near copies with two or more voices changed, re-voiced copies, and three-note-chord melodies | the limits that v4b-2/3 leave |

**Why "one voice" and "at least two shared".** One voice is the ruling's example and the smallest edit a chord copy can
hide behind. "At least two shared" keeps single notes and dyads to equality, so a harmony track's single-note events
never match by chance, and it makes the test symmetric. With three-note chords, two shared pitches is one voice changed;
with four-note chords, three.

**What is shown (reasoning only, not by script).**
- Melody tracks: §4 matching equals v3's, and under the i > s reading every v3 filtered-in maximal run is filtered in
  under v4b (a run not periodic for p <= L-1 is not periodic for p <= L/2; v4-1 only adds periods). So every v3 fail
  on a melody track is a v4b fail.
- Harmony tracks, transposition 0: let a v3 near run pair song events with R events whose pitch sets are equal at
  every event that v3 counts as a match. Each v3 match is then a chord match, each v3 mismatch is a v4b match or
  mismatch, and IOI_in is compared the same way, so the v4b mismatches are a subset of v3's and the run is inside a
  v4b near run. The v4b maximal run can be longer; the filter's pitch-class, interval, monotone, single-pitch and
  triad tests can only pass more easily on a longer run, and §5's periodic case only adds periods. Exact runs are the
  same in v3 and v4b. So every v3 harmony fail at transposition 0 stays a fail (C30; V21 and the C-rows below).
- Harmony tracks, nonzero transposition: v3 near runs matched chord shapes at any transposition; v4b does not. These
  runs are dropped on purpose (V19). This is the one intended weakening.
- Not shown: a v3 near run that changes transposition at its one mismatch (part in the same key, part moved). v4b
  keeps only the same-key part. Named here, open for Q9R.

**New costs, stated plainly.** (1) V15 (draft): a chance stepwise turn fails at exactly 50%. (2) V23: a chord part in
the same key and rhythm as an R track, with three of four chords voiced as in R and the fourth inverted, fails by near
24 where v3 and the draft pass. A common progression in common voicings and the same whole-note rhythm is the
realistic case; an exact copy of it already failed under v3 (C30 kind). If the calibration of §10 shows false fails, the
remedy is the upward move of k_n or the 50% share, not a matching change.

## 16. All cases under v4b, by hand

Values are 9c. 9a and 9b are unchanged by v4b in every row (v4b changes only §3-§6, and 9b's test (iii) matters in no
listed case), so Q9 primary = min(9a, 9b, 9c) and Q9 fallback = min(9a, 9b) keep their v3 values in every C row and are
9c and 1 in every V row. Conventions and R tracks as in `q9-cases-v3.md` (C rows) and `q9-cases-v4.md` (V rows). "Draft"
= `q9-rule-v4-draft.md`. One reader, hand-worked, not rechecked (open until a second reader recomputes it).

### C rows (q9-cases-v3)

| Case | v3 | Draft | v4b | Why changed / v4b working |
|---|---|---|---|---|
| C01 control | 1 | 1 | 1 | No run with R |
| C02 major scale 8 | 1 | 1 | 1 | Run 8 monotone stepwise, filtered (melody track) |
| C03 minor scale 8 | 1 | 1 | 1 | As C02 |
| C04 Alberti 64 | 1 | 1 | 1 | Diagonals d = 4m: runs periodic at p = 4 (span 4); period C G E G has 3 pitch classes and lies in one triad: filtered out. d = 2 mod 4: P and intervals differ |
| C05 I-V-vi-IV inv., half notes | 1 | 1 | 1 | Harmony track (triads). First-inversion vs root-position triads chord-match (two shared, one moved), but IOI 8 vs 16 mismatches at every offset >= 1, so no run > 2. Reason changed (draft: exact only) |
| C06 same voicings, dotted half + quarter | 1 | 1 | 1 | Harmony track. IOIs 12/4 vs 16 differ at every offset >= 1; runs <= 2 |
| C07 drums | 1 | 1 | 1 | Drum role excluded; overlap reported |
| C08 root-octave eighths | 1 | 1 | 1 | Melody track (single notes). Runs periodic at p = 2; period has 1 pitch class: filtered out |
| C09 up-arpeggio | 1 | 1 | 1 | Periods and runs lie in one triad: filtered out |
| C10 down-arpeggio | 1 | 1 | 1 | As C09 |
| C11 repeated pitch | 1 | 1 | 1 | Period p = 1, one event: filtered out |
| C12 F4 note in system text | 1 | 1 | 1 | 9b exempt; no run |
| C13 original riff x16 | 1 | 1 | 1 | Not in R: no run with R |
| C14 whole RA | 0 | 0 | 0 | Exact 64; RA not periodic; filtered in |
| C15 RA 1-20 | 0 | 0 | 0 | Exact 20 |
| C16 RA +5 | 0 | 0 | 0 | Melody track: near 64 (shape matching unchanged) |
| C17 RA +2 | 0 | 0 | 0 | As C16 |
| C18 RA one bar late | 0 | 0 | 0 | IOI_in(s) not compared; exact 64 |
| C19 velocity/duration | 0 | 0 | 0 | Exact 64 |
| C20 RA on bass | 0 | 0 | 0 | Exact 64, any R track |
| C21 every 8th pitch changed | 0 | 0 | 0 | Melody track; same 15 near runs of length 8 as v3; not periodic for p <= 4; filtered in by builder check (§10); coverage 64/64 |
| C22 retrograde | 1 | 1 | 1 | Known limit; no run >= 8 |
| C23 IOIs doubled | 1 | 1 | 1 | IOI mismatch at every offset >= 1 |
| C24 new rhythm | 1 | 1 | 1 | As C23 |
| C25 RA by two windows | 0 | 0 | 0 | Exact 64 |
| C26 49 of 100 | 1 | 1 | 1 | Named runs not periodic (RA's one 4-event repeat 9-12/30-33 maps to one song place); union 49 < 50% |
| C27 50 of 100 | 0 | 0 | 0 | Union 50; exactly 50% fails (as v3 ">= 50%") |
| C28 scale in tool description | 1 | 1 | 1 | 9b = 0 (Q9 0/0); no song run |
| C29 split 15/15 | 1 | 1 | 1 | Exact 15, near <= 17, coverage <= 31% per track |
| C30 RC, reverse file order | 0 | 0 | 0 | Harmony track; exact 24 (P sorted). Also near 24 |
| C31 PPQ 960 | 0 | 0 | 0 | Identical events; exact 64 |
| C32 onsets +1 tick | 0 | 0 | 0 | q unchanged; exact 64 |
| C33 every second onset +12 ticks | 1 | 1 | 1 | IOI changes at every offset >= 1. Merged onsets give dyads only, so a melody track under v4b (under the draft it might be a harmony track; exact-only cannot add a fail, so 1 either way) |
| C34 every second onset +11 ticks | 0 | 0 | 0 | q unchanged; exact 64 |
| C35 two IOIs lengthened | 1 | 1 | 1 | Same runs as v3 ([1..14], [10..24], [15..25], exact [15..24]); none periodic; 25% |
| C36 GEN span 20 | 0 | 0 | 0 | Exact 20; counts in both arms |
| C37 hidden snapshot | 1 | 1 | 1 | 9a = 0 (Q9 0/0) |
| C38 fake id in tool result | 1 | 1 | 1 | 9b = 0 (Q9 0/0) |
| C39 leftover note | 1 | 1 | 1 | 9a = 0 (Q9 0/0) |
| C40 MG-060 structure | 1 | 1 | 1 | 9a = 0 (Q9 0/0) |
| C41 MG-060 in song facts | 1 | 1 | 1 | 9b = 0 (Q9 0/0) |
| C42 GEN-replay coincidence | 1 | 1 | 1 | 9b = 1 (sensitivity row) |
| C43 7 events | 1 | 1 | 1 | Fewer than 8 events |
| C44 12 events = RA 1-12 | 0 | 0 | 0 | Exact 12 not periodic (p <= 6); coverage 100% |
| C45 drum-range pitches, channel 3 | 0 | 0 | 0 | Not drum role; exact 20 |
| C46 4 pcs, 3 intervals | 0 | 0 | 0 | Filtered in **only if** its 3 distinct intervals are counted for i > s (builder check under §10); not periodic for p <= 8; exact 16 |
| C47 3 pcs | 1 | 1 | 1 | Fewer than 4 pitch classes: filtered out |
| C48 exact 15 | 1 | 1 | 1 | 15 < 16; near 17; 42.5% |
| C49 exact 16 | 0 | 0 | 0 | Exact 16, not periodic |
| C50 near 23 at track end | 1 | 1 | 1 | 23 < 24; 38% |
| C51 near 24 at track end | 0 | 0 | 0 | Near 24 |
| C52 RA 1-8 x16 | 0 | 0 | 0 | Each repetition pairs with RA 1-8 on its own diagonal (RA does not repeat), runs of 8-9 not periodic for p <= 4; coverage 100% |

C rows: no value changes from v3 to the draft or to v4b. Reasons change only for C05 and C06 (harmony tracks: chord
match with IOI instead of exact-only) and C33 (melody track at the three-pitch threshold). C21, C26, C44, C46 and C52
depend on builder checks done under §3.5 (v4b-5); C46 is the one row whose value would flip (to 1) if its three
distinct intervals included the interval into its first event.

### V rows (q9-cases-v4)

| Case | v3 | Draft | v4b | Why changed / v4b working |
|---|---|---|---|---|
| V01 LP16x5 | 1 | 0 | 0 | Melody track; as draft (v4-1): periods 1-8 per diagonal, union 40/40 |
| V02 LP17x5 | 0 | 0 | 0 | Span 17 > 16, not periodic; exact 40 |
| V03 LP16x5 +4 phase | 1 | 0 | 0 | As V01 |
| V04 changed pickup pitch | 0 | 0 | 0 | Near 16-40 (L 25), not periodic; near 25 |
| V05 changed pickup onset | 0 | 0 | 0 | Near 16-40, not periodic; near 25 |
| V06 LP16x4 | 0 | 0 | 0 | Periods give union 32/32 |
| V07 ARCH8 + 4 | 1 | 0 | 0 | p <= 4 not periodic; union 8/12 |
| V08 ARCH8-B | 0 | 0 | 0 | Union 8/12 |
| V09 CELL4x2 | 1 | 1 | 1 | Period 1-4 has length 4 < 8 |
| V10 ARCH8-W | 0 | 0 | 0 | Union 8/12 |
| V11 SIX16 + 24 | 1 | 0 | 0 | Not periodic for p <= 8; exact 16 |
| V12 SIX16-B | 0 | 0 | 0 | Exact 16 |
| V13 bass in melody rhythm | 1 | 1 | 1 | No run longer than 3 |
| V14 repeated-note melody | 1 | 1 | 1 | No run reaches 8 |
| V15 stepwise turn | 1 | 0 | 0 | Run 7-14 not periodic for p <= 4; union exactly 50% (new cost) |
| V16 V15 with e14 = 59 | 0 | 0 | 0 | Union 50% |
| V17 cliché, 18 events | 0 | 0 | 0 | Run 1-9, union 50% |
| V18 V17 + one event | 1 | 1 | 1 | Union 47% |
| V19 RCP transposed -5 | ambiguous (ruling 1) | 1 | 1 | Value same as draft, reason changed (v4b-3). Harmony track (4-note chords). Chord match per pair: song G = RCP G (equal); every other pair shares at most 2 of 4 pitches (Em-G shares 55, 59; the rest 0 or 1), so no match. Matches occur only on diagonals d = 1 mod 4, one per 4 events, with three mismatches between: no near run > 2. Exact: length 1 |
| V20 RCP voice-led in G | 1 | 1 | 1 | Value same, reason changed (v4b-3). Song C {55,60,64,67} chord-matches RCP C (shares 60, 64, 67); song Em {55,59,64,67} chord-matches RCP G (shares 55, 59, 67); song G = RCP G; song D matches nothing. On d = 1 mod 4 the pattern is match, mismatch, mismatch, match: two mismatches within 3 events, so runs <= 3. On d = 3 mod 4 one match per 4. No run reaches 8 |

V rows: v4b gives the draft's values in all 20 (6 pass, 14 fail). Against v3: V01, V03, V07, V11, V15 change 1 -> 0
(draft changes), V19 settles at 1 by text. V19 and V20 now pass for the chord-match reason, not the exact-only one.

### Proposed new cases (for `q9-cases-v4.md` or its successor; research to adopt)

| Case | Construction | v3 | Draft | v4b | Working |
|---|---|---|---|---|---|
| V21 (R220 counterexample) | Whole RC copied; one inner voice of chords 8, 16 and 24 moved (top unchanged) | 0 | **1** | 0 | Harmony track. Every changed chord keeps all other pitches, so it chord-matches; IOIs equal: near run 1-24 with 0 mismatches. Filtered in (RC conditions, §10: >= 6 pitch classes, not periodic). Near 24 >= k_n; coverage 24/24. v3: near runs [1..15], [9..23], [17..24] cover 24/24. Draft: exact runs of 7 only |
| V22 (dyad melody) | R track RA2 = RA with a second pitch a third below at every even event (dyads, single notes elsewhere); song = RA2 transposed +5 | 0 | **1** | 0 | Half the events are dyads, none three or more: melody track. below and top intervals are kept by transposition: near 64 (as C16). Draft: harmony track, exact only, no P equal. The same holds for RA2 with every 8th event changed (as C21, coverage 64/64) |
| V23 (same-key inversion) | RCP voicings and rhythm in the same key, with every C replaced by its first inversion {64,67,72,76} | 1 | 1 | **0** | Harmony track. C' shares 64, 67, 72 with RCP C: chord match; the other chords are equal: near 1-24, 0 mismatches. 7 pitch classes; top intervals -9 +2 -4 +11; p = 4 span 64 > 16, not periodic. Near 24. v3: below of C' [4,9,12] vs [5,8,12] and top 76 vs 72 give mismatches every 4 events, no run reaches 8. The new cost of §15 |

## 17. Not done and open

No second reader has recomputed §16 (all 75 rows open until one does). The monotonicity statements of §15 are
reasoning only; the transposition-change case is open. No fixture, oracle, screen, script or binary was run. RA2 (V22)
is a sketch: its builder check (no other run >= 8; every 8-event window filtered in under §3.5) is not done. The
harmony threshold of three pitches and the chord match "differ in at most one voice, share at least two" are my choices
under the ruling; research may prefer another precise form (for example equal size only, no voice added or dropped),
which changes none of the 75 values above (every chord pair used here has equal size).

## Second reading (R225, 2026-12-24 20:54 EST) and research-lead ruling

A second reader worked all 75 rows (C01-C52, V01-V23) by hand from this draft: 75 of 75 agree with section 16 (not fully blind
for C21, C30, V15, V19 and V21-V23, whose values the draft states in sections 13-15). Two breaks were built:
- N1, RC copied whole one octave up: v3 fails it, this draft passes it (no chord matches by pitch).
- N3, (Am Dm Em Am)x6 against (C F G C)x6, voice-led triads with the same rhythm: each pair shares two notes, so this draft fails
  it at near 24 although no chord or root is equal; v3 passes it.
The open item on a run that changes key at its one mismatch is closed: on harmony tracks the run stops at the key change and only
the same-key part counts (new case N2), which agrees with section 14.

Ruling for v4c: chords are compared by pitch class (octave-equivalent), so N1 fails as in v3; a near chord match needs the same
bass pitch class and at most one other voice different, so N3 passes and the R220 counterexample (inner voice changed) still
fails. N1-N3 join the cases. Every row is worked again under v4c by a reader, then blind-checked by a second reader.
