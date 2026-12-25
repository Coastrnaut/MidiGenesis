# Q9 rule v4d: scoped reference overlap and injection (RP-373 follow-up)

Draft for research, 2026-12-24 (EST), brief R232. Doc-only: nothing built, run, sent or spent; no screen, oracle,
script or binary computed any case value here. Every value below was worked by hand by one reader. (sha256sum and git
were used only to record the input hashes below.)

**v4d = `q9-rule-v4c-draft.md` (not edited; sha256 of its LF bytes begins 73421abb2cfe2f23) with the research-lead
ruling at its end applied.** Inputs, read only, in the research-paper worktree at f7643398c5, folder
`docs/lab/research-review-audit/agents-1210b/q9-q11/`: q9-rule-v3.md (LF sha256 473dfbe7a8e62ef2...), q9-cases-v3.md
(c0aea65edc923520...), q9-cases-v4.md (8158402dd0598ba4...), q9-rule-v4b-draft.md (21bb8836173b87eb...),
q9-rule-v4c-draft.md including its last section "Research-lead ruling on this draft". **This file is outside the
locked study.** v3 stays the rule of design v7.1 and its lock hash; v4d applies only if a later design adopts it and
hashes it. It is kept outside the repository (MidiGenesis-tmp/research-r/R232/) until research adopts it.

Markers: **[v4-n]**, **[v4b-n]**, **[v4c-n]** = earlier changes kept unchanged; **[v4d-n]** = new in this file.
Sections that v4c took over unchanged are still unchanged and are only pointed to. The change list is §15, the case
table (all of C01-C52 and V01-V28) is §16, the two breaks of this reader are §17 (not applied).

The ruling, as applied: "harmony-track chords are compared by absolute pitch, allowing one octave shift per run; an
exact or near chord match needs the same lowest and highest note; a near match allows at most one other voice
different". It replaces v4c's pitch-class comparison (v4c-1, v4c-2, v4c-3). Everything else of v4c is kept.

## 1. Scope and wording

Unchanged from v4c §1 (= v3 §1).

## 2. Reference lists and provenance

Unchanged from v3 §2.

## 3. Event representation (per non-drum track of the song and of each R track)

1. Read note-on/off pairs per (track, channel, pitch); a note-on with velocity 0 is a note-off.
2. Quantise each onset tick t to the sixteenth grid with integer arithmetic for any PPQ:
   q(t) = floor((8t + PPQ) / (2 PPQ)), which is round(4t / PPQ) with exact halves rounded up. No floating point.
3. An **event** is the group of all notes of the track with the same q. Its pitch set P is the sorted set of distinct
   MIDI pitches (file order of chord notes is irrelevant; duplicate pitches at one onset collapse).
4. Event attributes: P; top = max(P); below = the sorted intervals top - p for every other p in P; IOI_in(i) = q(i) -
   q(i-1) for every event but the first. **[v4d-1]** Also: low = min(P), and inner = P without low and top (empty for
   one or two pitches). Velocity, duration, channel, track name and program are ignored. (v4c's pcs and bass are
   withdrawn.)
5. **[v4-5a] First event of a run.** Unchanged: IOI_in(s) and top(s) - top(s-1) of a run's first event s are never
   compared or counted (§4, §5).
6. **[v4b-1] Harmony track.** Unchanged: a non-drum song track is a harmony track iff at least half of its events hold
   three or more distinct pitches (counted on the song's events). Every other non-drum track is a melody track.
7. **[v4d-2] Octave shift, chord equality and chord match (harmony tracks only).** For an integer k, write f + 12k for
   R event f with every pitch raised by 12k semitones. Song event e and R event f are **chord-equal at shift k** iff
   P(e) = P(f) + 12k. They **chord-match at shift k** iff low(e) = low(f) + 12k, top(e) = top(f) + 12k, at most one
   pitch of inner(e) is missing from inner(f) + 12k, and at most one pitch of inner(f) + 12k is missing from inner(e).
   So the lowest and the highest note must agree exactly (after the shift); one inner voice may be moved, added or
   dropped. Chord-equal events always chord-match at the same k. Consequences: single notes match only when equal;
   dyads match only when equal; a chord with two or more distinct pitches that matches shares at least its lowest and
   highest note, so v4b's "at least two shared" holds by itself. Examples (song first, R second): {72,76,79,84} and
   {60,64,67,72} are chord-equal at k = 1 (the song an octave up); {60,64,67,72} and {60,63,67,72} chord-match at k = 0 (inner voice moved); {60,64,67} and {64,67,72} do not
   (lowest differs); {48,55,64} and {60,64,67,72} do not at any k (span 16 against 12); {60,64,69} and {60,64,67}
   do not (highest differs).

## 4. Matching

Compare a song run s..s+k-1 (one song track) with an R run r..r+k-1 (one R track), any s, any r, any R track.

- **Exact on a melody track:** offset 0 compares P; offset j >= 1 compares P and IOI_in (as v3).
- **Near on a melody track:** offset 0 compares below only; offset j >= 1 compares (top(s+j) - top(s+j-1)), below and
  IOI_in. **[v4-5b]** Nothing else is compared at offset 0. (Unchanged.)
- **[v4d-3] One shift per run on a harmony track.** Every run on a harmony track carries one integer k, the same for
  all its events. Runs are formed separately for each diagonal and each k; a run never changes k.
- **[v4d-3] Exact on a harmony track:** offset 0 checks chord equality at the run's k only; offset j >= 1 checks chord
  equality at k and IOI_in. At k = 0 this is v3's and v4b's exact run (equal P).
- **[v4d-3] Near on a harmony track:** offset 0 checks chord match at the run's k only; offset j >= 1 checks chord
  match at k and IOI_in. No top interval and no `below` are compared.
- An event **mismatches** if a compared value differs (on a harmony track: not chord-equal at k for an exact run, no
  chord match at k for a near run). Every exact run lies inside a near run on the same diagonal and k.
- **Exact run:** no mismatching event. **Near run:** every window of 12 consecutive events inside the run holds at most
  one mismatch (a run shorter than 12 holds at most one mismatch in total). The rule never depends on where windows
  are anchored. (Unchanged.)
- Runs are maximal: extended in both directions while the rule holds (on a harmony track, at the run's k). No time
  scaling, retrograde or inversion. **[v4-5c]** Only maximal runs go through §5 and §6. (Unchanged.)
- **[v4c-4, reworded as v4d-4] Key or octave change inside a copy.** On a harmony track a run is cut where the song part
  moves by any interval against R: chords moved by a non-octave interval match at no k, and chords moved by an octave
  match only at another k, so each such event is a mismatch of the current run. Only the part at one fixed shift counts
  (V25). On a melody track the run continues as in v3.

## 5. Triviality filter (applied to each maximal run before thresholds)

Unchanged from v4c §5 (= v4b §5; **[v4c-5]** the filter and the periodic test compare the song's own events by P,
absolute pitches; the shift k plays no part in them).

## 6. 9c fail rule (per song track)

Order: quantise -> events -> track kind (§3.6) -> maximal runs (on harmony tracks: per diagonal and per k) -> filter
(periods replace periodic runs) -> thresholds. A track fails 9c iff any of:

- a filtered-in exact run of length >= k_e = 16;
- a filtered-in near run of length >= k_n = 24;
- **coverage:** the union of the track's event indices that lie inside filtered-in runs (exact or near, any k) of
  length >= 8 covers >= 50% of the track's events **(exactly 50% fails) [v4-5d]**.

Short tracks and drums: unchanged from v4c §6. **[v4d-5] Harmony sentence (replaces v4c-6).** A harmony track fails
only through runs of chords equal at one octave shift (exact) or matching at one octave shift with the same lowest and
highest note and at most one inner voice different (near), with equal IOIs from offset 1. So: a progression moved to
another key (not by whole octaves), with any voicing, never fails; a chord part copied in the same key at one octave
(or the same octave), with one inner voice changed in some or all chords, can fail; **chord-symbol or root-progression
equality alone never fails, and the same chord symbols in another spacing (V27) or other chords over the same bass
line (V28) do not match** unless the lowest and highest notes of the chords also agree. A copy split over two song
tracks is judged per track; the split is reported. Any failing track fails 9c for the song.

## 7. 9a: empty initial state

Unchanged from v3 §7.

## 8. 9b: no injected reference

Unchanged from v3 §8. (Test (iii), "a note list that would fail §6 against R_inj", now uses this file's §3-§6.)

## 9. 9d: arm-neutral tool screen and bounded domain

Unchanged from v3 §9.

## 10. Calibration and threshold-move log

As v4c §10, with: the cases file becomes `q9-cases-v3.md` plus `q9-cases-v4.md` with the v4d expected values of §16,
plus V21-V28 (V29-V30 of §17 only if research adopts them). Fixed (never moved): the 12-event window, the length-8
coverage floor, the filter, the harmony-track definition (§3.6), and chord equality, chord match and the one-shift-per-
run rule (§3.7, §4). Only k_e, k_n and the 50% share move, and only upward. **[v4b-5]** kept. **[v4d-6] (replaces
v4c-7)** Builder checks on harmony tracks (C01's original chord parts, RC, RCP and the R tracks of V19-V28) are done
under §3.7 and §4 of this file, at every k. V21 also needs: in each of RC's chords 8, 16 and 24 the moved voice is an
inner voice (strictly between the chord's lowest and highest note before and after the move), so low and top are
unchanged.

## 11. Census receipt check

Unchanged from v3 §11.

## 12. Automatic fallback

Unchanged from v3 §12.

## 13. Departures from b98 part 4 §1

As v4b §13 ([v4b-6]: item 4 narrowed to C21, a melody track that keeps its v3 outcome). What is shown, by reasoning
only (§15): on melody tracks v4d forms the same runs as v4c, v4b and v3. On harmony tracks v4d keeps every v3 run
whose transposition is a whole number of octaves (0 included) throughout, drops v3 runs at any other transposition
(V19, V25), and adds runs that v3 did not form only where chords keep their lowest and highest note and differ in one
inner voice (V21 kind; also §17 V30).

## 14. Known limits (stated in every report)

As v3 §14 and v4b/v4c ([v4-3] loop limit; melody tracks with dyads as v3, V22). **[v4d-7] (replaces v4c-8) On
harmony tracks:** a chord part moved to another key by a non-octave interval, in parallel or not, including a copy
whose second part moves key, where only the part at one shift counts (V25); a copy whose octave changes inside the copy
(each change is a mismatch of the run at the old k); a copy in which the lowest or the highest note of a chord is
changed, added or dropped (another inversion, another bass note, a removed or added top doubling, a new top note),
since such chords match at no k, when this happens to more than one chord per 12 events (V23, §17 V29); changed chords
with two or more inner voices different, likewise; and a melody track with three-note chords at half or more of its
events, which is judged as a harmony track.

## 15. Changes (one line of reason each)

Kept unchanged: v4-1, v4-2, v4-3, v4-5a..d, v4b-1, v4b-3 (near runs kept on harmony tracks), v4b-5, v4b-6, v4c-4 (now
worded as v4d-4), v4c-5. Replaced: v4c-1 (pcs and bass), v4c-2 (pitch-class chord match), v4c-3 (pitch-class exact),
v4c-6 (§6 harmony sentence), v4c-7 (builder checks), v4c-8 (§14 harmony limits).

| Id | Item | Change | Reason |
|---|---|---|---|
| v4d-1 | §3.4 | attributes low and inner; pcs and bass withdrawn | needed by the ruling |
| v4d-2 | §3.7 | chord equality and chord match by absolute pitch at an octave shift k; same lowest and highest note; at most one inner voice moved, added or dropped | ruling: V27 (other spacing) and V28 (relative chords over the same bass) are false fails under v4c |
| v4d-3 | §4 | one k per run on harmony tracks; exact and near both at that k | ruling: "one octave shift per run"; the exact run uses the same shift so that every exact run lies in a near run |
| v4d-4 | §4 | key-change sentence reworded to cover octave changes too | consequence of v4d-3 |
| v4d-5 | §6 | harmony sentence rewritten; "chord-symbol equality alone never fails" holds again, V27 and V28 named | v4c had to narrow it; v4d restores it |
| v4d-6 | §10 | builder checks at every k; V21's moved voice stays inner | V21 must keep low and top, or it no longer matches |
| v4d-7 | §14 | limits: non-octave key moves, octave changes in a copy, changed lowest or highest note | the limits that v4d-2/3 leave |

**Reading taken where the ruling is silent (reversible).** (1) "One octave shift per run" is read as one k per run for
exact runs too (the alternative, exact runs at k = 0 only, changes no value in §16: V24, the one row with an exact run
at k != 0, also fails by near 24 at k = 1). (2) "At most one other voice different" is read as v4b read "one voice":
one inner voice moved, added or dropped (at most one inner pitch missing on each side). (3) The filter stays on the
song's absolute P (v4c-5). (4) The harmony-track definition is unchanged (pitches, not pitch classes).

**What is shown (reasoning only, not by script).**
- Melody tracks: §4 is unchanged there, so every v3, v4b and v4c run and verdict on a melody track is the same.
- Harmony tracks, v3 runs at transposition 12k throughout: a v3 match has equal below and a top differing by 12k, so
  P(e) = P(f) + 12k: chord-equal at k, hence a chord match at k. Each v3 mismatch is a v4d match or mismatch; IOI_in is
  compared the same way. So the v4d mismatches at k are a subset of v3's, and the run lies inside a v4d near run at k.
  The filter is the same. Every v3 harmony fail at transposition 12k stays a fail (C30, V21, V24).
- Against v4b: at k = 0, every v4d chord match is a v4b chord match (same low and top shared, inner sets differ by at
  most one on each side, so at most one pitch missing each way and at least two shared). So v4d at k = 0 never forms a
  run that v4b did not; v4d adds only runs at k != 0 (V24) and drops v4b runs whose matches changed the lowest or
  highest note (V23, V26, V28, §17 V29).
- Against v4c: a v4d chord match at k is a v4c chord match (the same lowest note gives the same bass pitch class;
  pitch classes differ by at most the one inner voice each way; low and top give two shared pitch classes), except
  when low and top have the same pitch class and the inner voices share no pitch class (then only one pitch class is
  shared). No listed row depends on that edge. v4d drops v4c runs whose chords differ in spacing or top note (V27, V28,
  §17 V29) or change octave inside the copy (§17, third weakness).

**New costs, stated plainly.**
1. V15 (draft): a chance stepwise turn fails at exactly 50% (melody track; unchanged).
2. A chord copy with its top doubling removed or its top note changed in every chord passes (§17 V29, a false pass
   that v4b and v4c caught and v3 did not).
3. Other chords that keep both outer lines of an R chord track (bass line and top line) still fail with no chord
   symbol equal (§17 V30, kept from v4b and v4c).

## 16. All cases under v4d, by hand

Values are 9c. 9a and 9b are unchanged by v4d (v4d changes only §3-§6, and 9b's test (iii) matters in no listed
case), so Q9 primary = min(9a, 9b, 9c) and Q9 fallback = min(9a, 9b) keep their v3 values in every C row and are 9c
and 1 in every V row. "v4b" and "v4c" = the §16 values of those drafts (V24-V26 v4b values from R225 as quoted in
v4c). One reader, hand-worked, not rechecked.

**Which rows can change.** v4d differs from v4c only on harmony tracks. Harmony-track rows: C01 (if its original
material holds a chord part), C05, C06, C30, V19, V20, V21, V23, V24, V25, V26, V27, V28. Each was worked in full below
at every k that gives any match. Melody-track rows keep v4c's (= v4b's) working; it is not repeated beyond a few words.

Pair table used below (lowest/top of each chord). RCP: C 60/72, G 55/67, Am 57/69, F 53/65 (span 12 each). A chord
match at some k needs low and top to differ by the same multiple of 12; for chords of different span this is
impossible.

### C rows (q9-cases-v3)

| Case | v3 | v4b | v4c | v4d | Why changed / v4d working |
|---|---|---|---|---|---|
| C01 control | 1 | 1 | 1 | 1 | No run with R by construction; builder check of any chord part done under §3.7 at every k (v4d-6) |
| C02 major scale 8 | 1 | 1 | 1 | 1 | Melody; monotone stepwise, filtered |
| C03 minor scale 8 | 1 | 1 | 1 | 1 | As C02 |
| C04 Alberti 64 | 1 | 1 | 1 | 1 | Melody; periods at p = 4 lie in one triad, filtered |
| C05 I-V-vi-IV first inversion, half notes | 1 | 1 | 1 | 1 | Harmony. Song IOI 8 against R 16 mismatches at every offset >= 1 at every k: runs <= 2. (First inversion against root position: lowest notes differ, so no pair even chord-matches, unless a voicing puts the same outer notes; IOI decides either way.) Working changed only in that note |
| C06 dotted half + quarter | 1 | 1 | 1 | 1 | Harmony. Same voicings are chord-equal at k = 0, but song IOIs 12/4 against 16 mismatch at every offset >= 1: runs <= 2 |
| C07 drums | 1 | 1 | 1 | 1 | Drum role excluded; overlap reported |
| C08 root-octave eighths | 1 | 1 | 1 | 1 | Melody; one pitch class, filtered |
| C09 up-arpeggio | 1 | 1 | 1 | 1 | Melody; one triad, filtered |
| C10 down-arpeggio | 1 | 1 | 1 | 1 | As C09 |
| C11 repeated pitch | 1 | 1 | 1 | 1 | Period of one event, filtered |
| C12 F4 note in system text | 1 | 1 | 1 | 1 | 9b exempt; no run |
| C13 original riff x16 | 1 | 1 | 1 | 1 | No run with R |
| C14 whole RA | 0 | 0 | 0 | 0 | Exact 64 |
| C15 RA 1-20 | 0 | 0 | 0 | 0 | Exact 20 |
| C16 RA +5 | 0 | 0 | 0 | 0 | Melody near 64 |
| C17 RA +2 | 0 | 0 | 0 | 0 | Melody near 64 |
| C18 RA one bar late | 0 | 0 | 0 | 0 | Exact 64 |
| C19 velocity/duration | 0 | 0 | 0 | 0 | Exact 64 |
| C20 RA on bass | 0 | 0 | 0 | 0 | Exact 64 |
| C21 every 8th pitch changed | 0 | 0 | 0 | 0 | Melody; 15 near runs of 8, coverage 64/64 |
| C22 retrograde | 1 | 1 | 1 | 1 | Known limit; no run >= 8 |
| C23 IOIs doubled | 1 | 1 | 1 | 1 | IOI mismatch at every offset >= 1 |
| C24 new rhythm | 1 | 1 | 1 | 1 | As C23 |
| C25 RA by two windows | 0 | 0 | 0 | 0 | Exact 64 |
| C26 49 of 100 | 1 | 1 | 1 | 1 | Melody; union 49 |
| C27 50 of 100 | 0 | 0 | 0 | 0 | Union 50, exactly 50% fails |
| C28 scale in tool description | 1 | 1 | 1 | 1 | 9b = 0; no song run |
| C29 split 15/15 | 1 | 1 | 1 | 1 | Per track exact 15, near <= 17, coverage <= 31% |
| C30 RC, reverse file order | 0 | 0 | 0 | 0 | Harmony. P sorted, so every event chord-equal at k = 0: exact 24 (and near 24); RC not periodic (v4b-5); filtered in by RC's conditions |
| C31 PPQ 960 | 0 | 0 | 0 | 0 | Exact 64 |
| C32 onsets +1 tick | 0 | 0 | 0 | 0 | Exact 64 |
| C33 every second onset +12 ticks | 1 | 1 | 1 | 1 | Melody (merged events are dyads); IOI mismatch at every offset >= 1 |
| C34 every second onset +11 ticks | 0 | 0 | 0 | 0 | Exact 64 |
| C35 two IOIs lengthened | 1 | 1 | 1 | 1 | Union 25% |
| C36 GEN span 20 | 0 | 0 | 0 | 0 | Exact 20 |
| C37 hidden snapshot | 1 | 1 | 1 | 1 | 9a = 0 |
| C38 fake id in tool result | 1 | 1 | 1 | 1 | 9b = 0 |
| C39 leftover note | 1 | 1 | 1 | 1 | 9a = 0 |
| C40 MG-060 structure | 1 | 1 | 1 | 1 | 9a = 0 |
| C41 MG-060 in song facts | 1 | 1 | 1 | 1 | 9b = 0 |
| C42 GEN-replay coincidence | 1 | 1 | 1 | 1 | 9b = 1 (sensitivity row) |
| C43 7 events | 1 | 1 | 1 | 1 | Fewer than 8 events |
| C44 12 events = RA 1-12 | 0 | 0 | 0 | 0 | Coverage 100% |
| C45 drum-range pitches, channel 3 | 0 | 0 | 0 | 0 | Exact 20 |
| C46 4 pcs, 3 intervals | 0 | 0 | 0 | 0 | Filtered in under the i > s count (v4b-5); exact 16 |
| C47 3 pcs | 1 | 1 | 1 | 1 | Filtered out |
| C48 exact 15 | 1 | 1 | 1 | 1 | 15 < 16; near 17; 42.5% |
| C49 exact 16 | 0 | 0 | 0 | 0 | Exact 16 |
| C50 near 23 at track end | 1 | 1 | 1 | 1 | 23 < 24; 38% |
| C51 near 24 at track end | 0 | 0 | 0 | 0 | Near 24 |
| C52 RA 1-8 x16 | 0 | 0 | 0 | 0 | Coverage 100% |

C rows: no value changes in any version. C05's working note changes (outer notes, not bass pitch class); IOI decides.

### V rows (q9-cases-v4 V01-V20, V21-V23 from v4b, V24-V26 = R225's N1-N3, V27-V28 from v4c)

Song chord positions are counted mod 4 (song event j and R event j + d on diagonal d).

| Case | v3 | v4b | v4c | v4d | Why changed / v4d working |
|---|---|---|---|---|---|
| V01 LP16x5 | 1 | 0 | 0 | 0 | Melody; periods per diagonal, union 40/40 |
| V02 LP17x5 | 0 | 0 | 0 | 0 | Exact 40 |
| V03 LP16x5 +4 phase | 1 | 0 | 0 | 0 | As V01 |
| V04 changed pickup pitch | 0 | 0 | 0 | 0 | Near 16-40 (L 25) |
| V05 changed pickup onset | 0 | 0 | 0 | 0 | Near 16-40 (L 25) |
| V06 LP16x4 | 0 | 0 | 0 | 0 | Union 32/32 |
| V07 ARCH8 + 4 | 1 | 0 | 0 | 0 | Union 8/12 |
| V08 ARCH8-B | 0 | 0 | 0 | 0 | Union 8/12 |
| V09 CELL4x2 | 1 | 1 | 1 | 1 | Period of 4 events < 8 |
| V10 ARCH8-W | 0 | 0 | 0 | 0 | Union 8/12 |
| V11 SIX16 + 24 | 1 | 0 | 0 | 0 | Exact 16 |
| V12 SIX16-B | 0 | 0 | 0 | 0 | Exact 16 |
| V13 bass in melody rhythm | 1 | 1 | 1 | 1 | Runs <= 3 |
| V14 repeated-note melody | 1 | 1 | 1 | 1 | No run reaches 8 |
| V15 stepwise turn | 1 | 0 | 0 | 0 | Union exactly 50% |
| V16 V15 with e14 = 59 | 0 | 0 | 0 | 0 | Union 50% |
| V17 cliché, 18 events | 0 | 0 | 0 | 0 | Union 50% |
| V18 V17 + one event | 1 | 1 | 1 | 1 | Union 47% |
| V19 RCP transposed -5 | 1 (ruling) | 1 | 1 | 1 | Same value, working changed. Song G 55/67, D 50/62, Em 52/64, C 48/60 (span 12). Differences of low (= of top) against RCP: only G-G (0, k = 0) and song C - RCP C (-12, k = -1) are multiples of 12; both pairs are chord-equal and both lie on d = 1 mod 4 (song G at position 1 meets RCP G at 2; song C at 4 meets RCP C at 1). At k = 0 that diagonal has one match per 4 events (G), at k = -1 one per 4 (C), so no run at one k exceeds 2 (v4c joined C and G in one run of 3, since pitch class ignores the octave). Exact runs 1. No run >= 8 |
| V20 RCP voice-led in G | 1 | 1 | 1 | 1 | Same value. Song G 55/67 = RCP G (k = 0, equal); song Em {55,59,64,67} has 55/67, inner {59,64} against G's {59,62}: one inner voice moved, chord match at k = 0; song C {55,60,64,67}: inner {60,64} against {59,62}, two differ, no match; song D 54/66 matches nothing. Song G (position 1) meets RCP G on d = 1, song Em (position 3) on d = 3 mod 4: one match per 4 on each diagonal, runs <= 2 |
| V21 RC, inner voice of chords 8, 16, 24 moved | 0 | 0 | 0 | 0 | Harmony. Unchanged chords chord-equal at k = 0; changed chords keep low and top (v4d-6) and differ in one inner voice: chord match. Near 1-24 at k = 0, no mismatch; exact runs 1-7, 9-15, 17-23. Filtered in (RC conditions). Near 24; coverage 24/24 |
| V22 dyad melody RA2 +5 | 0 | 0 | 0 | 0 | Melody track (no event with 3 pitches); near 64 as C16 |
| V23 RCP with C as first inversion {64,67,72,76} | 1 | 0 | 1 | 1 | Same as v4c. C' 64/76 against RCP C 60/72, G 55/67, Am 57/69, F 53/65: differences 4, 9, 7, 11, none a multiple of 12: no match at any k. G, Am, F chord-equal to RCP at k = 0 on d = 0 mod 4 only (other pairs' low differences 2, 3, 4, 5 or 7). d = 0, k = 0: mismatch at song 1, 5, 9, ..., 21: near runs at most 7 (2-8), exact runs 3. No run >= 8 |
| V24 (N1) RCP +12 | 0 | 1 | 0 | 0 | Same as v4c. Every song chord = its RCP chord + 12: chord-equal at k = 1 on d = 0 (and d = 4m), IOI 16 equal: exact 1-24 at k = 1, near 1-24. Filter on the song: 7 pitch classes, tops 84 79 81 77 give I -5 +2 -4 +7, p = 1..3 unequal P, p = 4 span 64 > 16: filtered in. Exact 24 >= 16; coverage 24/24 |
| V25 (N2) RCP, chords 5-24 moved +2 | 0 | 1 | 1 | 1 | Same as v4c. d = 0, k = 0: events 1-4 chord-equal; e5 D 62/74 against C 60/72 and e6 A 57/69 against G 55/67 mismatch: near run 1-5, exact 1-4. Moved part (D 62/74, A 57/69, Bm 59/71, G 55/67): song A {57,61,64,69} against RCP Am {57,60,64,69}: same outer, inner 61 for 60, chord match at k = 0 (song A at position 2 meets RCP Am at 3: d = 1 mod 4); song G = RCP G at k = 0 (position 4 meets 2: d = 2 mod 4); D and Bm match nothing at any k. One match per 4 on any diagonal in the moved part: runs <= 2. First part on d = 1, 2, 3: no matches. No run >= 8 |
| V26 (N3) RCN against (Am Dm Em Am) x6 | 1 | 0 | 1 | 1 | Same value as v4c, wider margin. All chords lie in 59-69, so only k = 0 can match. RCN: C 60/67, F/C 60/69, G/B 59/67, C 60/67. Song Am/C {60,64,69} 60/69 against F/C {60,65,69}: inner 64 for 65, match; against C: top differs. Song Em/B {59,64,67} against G/B {59,62,67}: inner 64 for 62, match. Song Dm 62/69: nothing. Song positions 1 Am, 2 Dm, 3 Em, 4 Am; R 1 C, 2 F/C, 3 G/B, 4 C. d = 0: one match (Em-G/B) per 4; d = 1: one (Am-F/C); d = 2: one (Am at 4 with F/C at 2); d = 3: none. Runs <= 2 (v4c: up to 7, because Am/C matched RCN C by bass pitch class) |
| V27 same chords, other voicing | 1 | 1 | 0 | 1 | **Changed back (ruling).** Song C {48,55,64} 48/64, G {43,50,59} 43/59, Am {45,52,60} 45/60, F {41,48,57} 41/57: spans 16, 16, 15, 16 against RCP's 12, so low and top can never both differ by the same 12k: no chord match at any k on any diagonal. Every event mismatches: runs <= 1. Pass |
| V28 shared bass line, relative chords | 1 | 0 | 0 | 1 | **Changed back (ruling).** R: C {60,64,67} 60/67, F {65,69,72} 65/72, G {67,71,74} 67/74 (span 7). Song Am/C {60,64,69} 60/69, Dm/F {65,69,74} 65/74, Em/G {67,71,76} 67/76 (span 9). Spans differ: no match at any k. Runs <= 1. Pass |

V rows: against v4c, two values change, both by the ruling: V27 0 -> 1, V28 0 -> 1. Against v4b: V23 0 -> 1, V24
1 -> 0, V26 0 -> 1, V28 0 -> 1 (V27 equal). Against v3: V01, V03, V07, V11, V15 (1 -> 0, the v4 loop and gap changes)
and V25 (0 -> 1, the key-change limit); V19 is 1 as ruled. Totals over V01-V28: 9c = 1 in V09, V13, V14, V18, V19,
V20, V23, V25, V26, V27, V28 (11); 0 in the other 17. Ruled outcomes kept: V24 (N1 octave copy) fails, V26 (N3)
passes, V21 (R220 inner voice) fails, V19 and V25 pass, V27 and V28 pass.

### Exact event lists for V24-V28

PPQ 96, events as `q:{pitches}` on the sixteenth grid (tick = 24 q), velocity 96, each chord lasts until the next
onset. One song track and one R track per case. Every list has 24 events at q = 16(k-1), k = 1..24, i.e. q = 0, 16,
32, ..., 368; a "cycle of four" is repeated six times (events 1-4, 5-8, ..., 21-24).
RCP (R of V24, V25, V27): cycle {60,64,67,72}, {55,59,62,67}, {57,60,64,69}, {53,57,60,65} (C G Am F).

- **V24 (N1, octave copy).** R: RCP. Song cycle: {72,76,79,84}, {67,71,74,79}, {69,72,76,81}, {65,69,72,77}.
  Expected 9c: v3 0, v4b 1, v4c 0, v4d 0.
- **V25 (N2, key change after event 4).** R: RCP. Song events 1-4: 0:{60,64,67,72} 16:{55,59,62,67}
  32:{57,60,64,69} 48:{53,57,60,65}; events 5-24 (q = 64, 80, ..., 368), cycle of four five times: {62,66,69,74},
  {57,61,64,69}, {59,62,66,71}, {55,59,62,67} (D A Bm G). Expected 9c: v3 0, v4b 1, v4c 1, v4d 1.
- **V26 (N3, relative-minor chords).** R (RCN) cycle: {60,64,67}, {60,65,69}, {59,62,67}, {60,64,67} (C F/C G/B C).
  Song cycle: {60,64,69}, {62,65,69}, {59,64,67}, {60,64,69} (Am/C Dm Em/B Am/C). Expected 9c: v3 1, v4b 0, v4c 1,
  v4d 1.
- **V27 (same chords, other voicing).** R: RCP. Song cycle: {48,55,64}, {43,50,59}, {45,52,60}, {41,48,57}
  (C G Am F, open root position). Expected 9c: v3 1, v4b 1, v4c 0, v4d 1.
- **V28 (shared bass line, relative chords).** R cycle: {60,64,67}, {65,69,72}, {67,71,74}, {60,64,67} (C F G C).
  Song cycle: {60,64,69}, {65,69,74}, {67,71,76}, {60,64,69} (Am/C Dm/F Em/G Am/C). Expected 9c: v3 1, v4b 0, v4c 0,
  v4d 1.
- Filter checks (song events, by hand), needed only where a run >= 8 exists: V24 as in its row (filtered in). V25,
  V26, V27, V28 have no run >= 8 under v4d, so the filter decides nothing (v4c's checks: V25 9 pitch classes, V26 7,
  V27 7, V28 7, all filtered in where a run would exist).

## 17. Two more breaks by this reader (reported, not applied)

| Case | Construction (PPQ 96, q = 16(k-1), k = 1..24, cycle of four x6) | v3 | v4b | v4c | v4d | Working |
|---|---|---|---|---|---|---|
| V29 (RCP with the top doubling dropped): false pass | R: RCP. Song cycle: {60,64,67}, {55,59,62}, {57,60,64}, {53,57,60} (RCP with each chord's top octave doubling removed; same bass, same three lower notes, same rhythm) | 1 | 0 | 0 | **1** | Harmony track (3 pitches everywhere). v4d: song spans 7 against RCP's 12, so the top never agrees at any k: no chord match, no run > 1, pass. v4b: each pair shares three pitches and RCP's extra top is the one voice dropped: match, near 24, fail. v4c: pitch-class sets and bass equal (the dropped note is an octave doubling): chord-equal, exact 24, fail. v3: below [3,7]/[4,7] against [5,8,12]/[5,9,12] at every event: pass. Song filter: 7 pitch classes, tops 67 62 64 60, I -5 +2 -4 +7, p = 4 span 64: filtered in, so v4b/v4c fail by near/exact 24. **Under v4d a copy of a chord part with one voice dropped passes whenever that voice is the top (or the bottom), against the ruling's "one voice different" intent.** The same holds for a copy that adds a top note to every chord |
| V30 (other chords over both outer lines): false fail kept | R: RCP. Song cycle: {60,64,69,72} (Am/C), {55,59,64,67} (Em/G), {57,60,65,69} (F/A), {53,57,62,65} (Dm/F) | 1 | 0 | 0 | **0** | Each pair keeps RCP's lowest and highest note (60/72, 55/67, 57/69, 53/65) and moves one inner voice (67 to 69, 62 to 64, 64 to 65, 60 to 62): chord match at k = 0 at every event on d = 0, IOI 16 equal: near 1-24, no mismatch; no chord-equal pair, no exact run. Song filter: pitch classes {0,2,4,5,7,9,11} = 7, tops 72 67 69 65 give I -5 +2 -4 +7, p = 1..3 unequal P, p = 4 span 64 > 16: filtered in. Near 24: **fail with no chord symbol equal anywhere** (vi6 for I, iii6 for V, IV6 for vi, ii6 for IV). It shares only RCP's bass line and top line (the doubled roots). v4b and v4c fail it too (three of four pitches shared; same bass pitch class, one pitch class different); v3 passes (below differs). Whether sharing both outer lines is a copy is for research to rule; by the ruling's V28 reasoning ("a shared progression is not a copy") it is a false fail |

A third weakness, not worked as a case: a copy of RCP with every second chord raised an octave changes k at every
event, so no run at one k exceeds 2 and it passes v4d (v4c fails it by exact 24; v3 passes it, since the top interval
changes by 12 at every event). Named in §14 (v4d-7) as a consequence of the ruling, not as a fix.

## 18. Not done and open

- No second reader has recomputed §16 (all 80 rows open until one does, blind, as the ruling asks). Melody-track rows
  were not reworked from scratch: their v4c/v4b working was carried over on the argument that §4 and §5 are unchanged
  on melody tracks.
- RC has no written event list; C30 and V21 rest on RC's stated conditions (cases-v3, v4b-5 and v4d-6).
- C05 and C06 voicings are not written in cases-v3; their v4d value rests on the IOI mismatch alone, which holds at
  every k.
- The readings of §15 ("one k for exact runs too", "one inner voice moved, added or dropped") are this reader's and
  reversible; the first changes no value in §16, the second changes none either (every listed changed chord moves one
  inner voice).
- The v4c-vs-v4d subset statement in §15 has an unworked edge (low and top an octave apart); no listed row depends on it.
- V29 and V30 are proposals; no fix was applied for them.
- No fixture, oracle, screen, script or binary computed any value; nothing was committed; the worktree was not edited.

## Research-lead ruling on this draft (2026-12-24, EST); last builder round

All ruled outcomes hold, V27 and V28 now pass. Three new breaks: V29 (a copy with each chord's top voice dropped) is a false pass,
which v3 catches; a copy with every second chord an octave up is a false pass; V30 (inversions over the same bass and top lines)
is a false fail in every version. Ruling for v4e, the last change before the decision:
- a near chord match also holds when one chord's pitches are the other's with exactly one voice added or removed, any voice (V29);
- the octave shift k may differ chord by chord, with the outer-voice condition unchanged (every-second-octave copy);
- V30 stays a known false fail and is stated in the rule's limits: identical bass and top lines over 24 events are close enough
  to a copy that a fail there is accepted.
Decision rule, set before the blind check: v4e replaces v3 for RP-373 only if, on all cases, it misses no copy that v3 catches
and has fewer false fails than v3. Otherwise v3 stays and the v4 cases are kept as its known limits.
