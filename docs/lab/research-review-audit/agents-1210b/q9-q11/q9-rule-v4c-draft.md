# Q9 rule v4c: scoped reference overlap and injection (RP-373 follow-up)

Draft for research, 2026-12-24 (EST), brief R229. Doc-only: nothing built, run, sent or spent; no screen, oracle,
script or binary computed any value here. Every value below was worked by hand by one reader.

**v4c = `q9-rule-v4b-draft.md` (not edited; sha256 of its LF bytes begins 21bb8836173b87eb) with the research-lead
ruling at its end applied.** Inputs, read only, in the research-paper worktree at 4e270cb3d2, folder
`docs/lab/research-review-audit/agents-1210b/q9-q11/`: q9-rule-v3.md (LF sha256 473dfbe7a8e62ef2...),
q9-cases-v3.md (c0aea65edc923520...), q9-cases-v4.md (8158402dd0598ba4...), q9-rule-v4b-draft.md including its last
section "Second reading (R225) and research-lead ruling"; and `MidiGenesis-tmp/research-r/R225/summary.md`
(985bafe16fc7206e...) and `recheck.tsv` (0110ed276f081e61..., rows N1-N3). **This file is outside the locked study.**
v3 stays the rule of design v7.1 and its lock hash; v4c applies only if a later design adopts it and hashes it.

Markers: **[v4-n]**, **[v4b-n]** = earlier changes kept unchanged; **[v4c-n]** = new in this file. Sections that v4b
took over from v3 unchanged are still unchanged and are only pointed to. The change list is §15, the case table (all
of C01-C52 and V01-V26, plus two proposed cases V27-V28 from this reader's own break) is §16.

The ruling, as applied: "chords are compared by pitch class (octave-equivalent); a near chord match needs the same bass
pitch class and at most one other voice different". Everything else of v4b is kept.

## 1. Scope and wording

Unchanged from v4b §1 (= v3 §1).

## 2. Reference lists and provenance

Unchanged from v3 §2.

## 3. Event representation (per non-drum track of the song and of each R track)

1. Read note-on/off pairs per (track, channel, pitch); a note-on with velocity 0 is a note-off.
2. Quantise each onset tick t to the sixteenth grid with integer arithmetic for any PPQ:
   q(t) = floor((8t + PPQ) / (2 PPQ)), which is round(4t / PPQ) with exact halves rounded up. No floating point.
3. An **event** is the group of all notes of the track with the same q. Its pitch set P is the sorted set of distinct
   MIDI pitches (file order of chord notes is irrelevant; duplicate pitches at one onset collapse).
4. Event attributes: P; top = max(P); below = the sorted intervals top - p for every other p in P; IOI_in(i) = q(i) -
   q(i-1) for every event but the first. **[v4c-1]** Also: pcs = the set of pitch classes p mod 12 for p in P (octave
   doublings collapse), and bass = min(P) mod 12. Velocity, duration, channel, track name and program are ignored.
5. **[v4-5a] First event of a run.** For a run whose first event is s, IOI_in(s) and top(s) - top(s-1) depend on an
   event outside the run. They are never compared or counted anywhere in this rule: not at offset 0 (§4), not in the
   interval count or the periodic test (§5).
6. **[v4b-1] Harmony track.** A non-drum song track is a harmony track iff at least half of its events hold **three or
   more** distinct pitches (counted on the song's events, not by role name; pitches, not pitch classes). Every other
   non-drum track is a melody track.
7. **[v4c-2] Chord equality and chord match (harmony tracks only).** Two events e (song) and f (R) are **chord-equal**
   iff bass(e) = bass(f) and pcs(e) = pcs(f). They **chord-match** iff bass(e) = bass(f), at most one pitch class of
   pcs(e) is missing from pcs(f), at most one pitch class of pcs(f) is missing from pcs(e), and they share at least two
   pitch classes. So the same chord in any register, octave or spacing over the same bass pitch class is chord-equal;
   one upper voice moved, added or dropped (by pitch class) still chord-matches; a different bass pitch class never
   matches. Examples: {60,64,67,72} and {72,76,79,84} are chord-equal (octave copy); {60,64,67,72} and {48,55,64} are
   chord-equal (C over C, open voicing); {60,64,67} and {60,64,69} chord-match (C and Am over C); {60,64,67} and
   {64,67,72} do not (first inversion: bass E against C); {60,64,67,72} and {55,59,62,67} do not.

## 4. Matching

Compare a song run s..s+k-1 (one song track) with an R run r..r+k-1 (one R track), any s, any r, any R track.

- **Exact on a melody track:** offset 0 compares P; offset j >= 1 compares P and IOI_in (as v3).
- **[v4c-3] Exact on a harmony track:** offset 0 checks chord equality (§3.7) only; offset j >= 1 checks chord equality
  and IOI_in. (v4b compared P.)
- **Near on a melody track:** offset 0 compares below only; offset j >= 1 compares (top(s+j) - top(s+j-1)), below and
  IOI_in. **[v4-5b]** Nothing else is compared at offset 0: no top interval and no IOI_in.
- **[v4b-3, v4c-2] Near on a harmony track:** offset 0 checks chord match (§3.7) only; offset j >= 1 checks chord match
  and IOI_in. No top interval and no `below` are compared.
- An event **mismatches** if a compared value differs (or, on a harmony track, the events are not chord-equal for an
  exact run, or do not chord-match for a near run). Chord-equal events always chord-match, so every exact run lies
  inside a near run on the same diagonal.
- **Exact run:** no mismatching event. **Near run:** every window of 12 consecutive events inside the run holds at most
  one mismatch (a run shorter than 12 holds at most one mismatch in total). The rule never depends on where windows
  are anchored.
- Runs are maximal: extended in both directions while the rule holds. No time scaling, retrograde or inversion.
  **[v4-5c]** Only maximal runs go through §5 and §6; a sub-run of a maximal run is never filtered or counted on its
  own. The one exception is the period that stands in for a periodic run (§5).
- **[v4c-4] Key change inside a copy (closes the v4b open item, case V25).** On a harmony track a run is cut where the
  song part moves to another key: chords moved by a non-octave interval no longer chord-match, so only the same-key
  part (and any octave-moved part) counts. On a melody track the run continues as in v3.

## 5. Triviality filter (applied to each maximal run before thresholds)

Unchanged from v4b §5 (tests on the song's events with the interval into s not counted [v4-5a]; periodic runs with
1 <= p <= L/2 [v4-2] replaced by their period [v4-1]; changed-loop note [v4-3]). **[v4c-5]** The filter and the periodic
test still compare the song's own events by P (absolute pitches), as in v4b: they judge the song material, not the
pairing with R, so octave equivalence does not enter them.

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
fail rule; exact drum overlap of 4 or more bars is reported. **[v4c-6] Harmony sentence (replaces v4b-4).** A harmony
track fails only through runs of chord-equal events (exact) or of chord-matching events (near), with equal IOIs from
offset 1. So a progression moved to another key (not by octaves), with any voicing, never fails; a progression in a
different inversion (another bass pitch class) at any event does not match there; a chord part copied in the same key
at any octave, or with one upper voice changed in some or all chords, can fail. **Chord-symbol equality alone (other
inversions, or another rhythm) never fails. The same chords in the same inversions and the same rhythm do match,
whatever their voicing or octave: under this rule they are the same pitch-class chords (V27, a new cost, §15).** A copy
split over two song tracks is judged per track; the split is reported. Any failing track fails 9c for the song.

## 7. 9a: empty initial state

Unchanged from v3 §7.

## 8. 9b: no injected reference

Unchanged from v3 §8. (Test (iii), "a note list that would fail §6 against R_inj", now uses this file's §3-§6.)

## 9. 9d: arm-neutral tool screen and bounded domain

Unchanged from v3 §9.

## 10. Calibration and threshold-move log

As v4b §10, with: the cases file becomes `q9-cases-v3.md` plus `q9-cases-v4.md` with the v4c expected values of §16,
plus V21-V26 (and V27-V28 if research adopts them). Fixed (never moved): the 12-event window, the length-8 coverage
floor, the filter, the harmony-track definition (§3.6) and chord equality and chord match (§3.7). Only k_e, k_n and the
50% share move, and only upward. **[v4b-5]** Builder checks are done under §5 with the interval into a run's first
event not counted; RC has no periodic run of length >= 16. **[v4c-7]** Builder checks on harmony tracks (C01's
original chord parts, RC, RCP and the R tracks of V24-V28) are done under §3.7 (pitch class and bass), not by absolute
pitch. V21 also needs: each of RC's chords 8, 16 and 24 holds at least three distinct pitch classes, and the moved voice
is neither the lowest note nor an octave move.

## 11. Census receipt check

Unchanged from v3 §11.

## 12. Automatic fallback

Unchanged from v3 §12.

## 13. Departures from b98 part 4 §1

As v4b §13 ([v4b-6]: item 4 narrowed to C21, which is a melody track and keeps its v3 outcome). What is shown, by
reasoning only (§15): on melody tracks v4c forms the same runs as v4b and v3. On harmony tracks v4c keeps every v3 run
at transposition 0 or a whole number of octaves, drops runs at any other transposition (V19, V25), drops near pairs with
another bass pitch class (V23, V26), and adds runs that v3 did not form: same-key chords with one upper voice changed
(V21 kind) and same pitch-class chords in another voicing (V27, V28).

## 14. Known limits (stated in every report)

Retrograde, inverted, augmented or diminished, retimed, fragmented or reordered material; material below the
thresholds; copies split over tracks with each part below threshold; drum patterns (reported only); harmony shared at
the level of chord symbols or roots. **[v4c-8] On harmony tracks:** a chord part moved to another key (a non-octave
interval), in parallel or not, including a copy whose second part moves key, where only the same-key part counts (V25);
a copy in which a chord's bass is changed (another inversion or bass note), since such chords never match (V23); changed
chords in which more than one chord per 12 events differs from R in two or more pitch classes or in its bass; and a
melody track with three-note chords at half or more of its events, which is judged as a harmony track. On melody tracks
with dyads, transposed and near copies are detected as in v3 (V22). **[v4-3]** A copied loop whose period is shorter
than 8 events or filtered out passes, while the same loop with one changed event can fail through one long near run.

## 15. Changes (one line of reason each)

v4 and v4b changes kept unchanged: v4-1, v4-2, v4-3, v4-5a..d, v4b-1, v4b-3 (near runs kept on harmony tracks),
v4b-5, v4b-6. Replaced: v4b-2 (chord match), v4b-4 (§6 harmony sentence), v4b-7 (§14 harmony limits).

| Id | Item | Change | Reason |
|---|---|---|---|
| v4c-1 | §3.4 | event attributes pcs and bass | needed by the ruling |
| v4c-2 | §3.7, §4 | chord match by pitch class: same bass pitch class, at most one other pitch class different, at least two shared (replaces v4b-2) | ruling: N1 (octave copy) fails as in v3; N3 (C/F/G against Am/Dm/Em) passes |
| v4c-3 | §4 exact on harmony tracks | chord equality (same bass pitch class, same pitch-class set) instead of equal P | "chords are compared by pitch class" applied to exact runs too, so that every chord-equal pair also chord-matches and an octave copy is exact as well as near. Alternative reading (exact keeps equal P): changes no value in §16 (every row where it could matter, V24 and V27, also fails by near 24) |
| v4c-4 | §4 | key change cuts a harmony run | closes v4b's open item with R225's reading (N2 = V25) |
| v4c-5 | §5 | filter still on absolute P | the filter judges the song's own events; the ruling concerns the pairing |
| v4c-6 | §6 | harmony sentence rewritten | v4b's "transposed progressions never fail" now excludes octaves; the old "chord-symbol equality never fails" is false under pitch-class comparison when inversions and rhythm are equal (V27), so it is narrowed |
| v4c-7 | §10 | builder checks on harmony tracks under §3.7; V21 conditions | a 3-note RC chord with a doubled pitch class could otherwise lose the second shared pitch class when its inner voice moves |
| v4c-8 | §14 | limits: non-octave key moves, changed bass, two-voice changes | the limits that v4c-2/3 leave |

**What is shown (reasoning only, not by script).**
- Melody tracks: §4 is unchanged there, so every v3 and v4b run and verdict on a melody track is the same under v4c.
- Harmony tracks, transposition 12k (k any integer, including 0): let a v3 near run pair song events with R events
  whose tops differ by 12k at every event v3 counts as a match. A v3 match has equal below and top differing by 12k, so
  P differs by 12k at every pitch: chord-equal. Each v3 mismatch is a v4c match or mismatch; IOI_in is compared the same
  way. So v4c's mismatches are a subset of v3's, and the run is inside a v4c near run. The filter is the same (§5 judges
  the song). So every v3 harmony fail at transposition 12k stays a fail (C30, V21, V24).
- Not monotone in the other direction: v4c adds runs v3 never formed (V21 changed inner voice; V27 same chords in
  another voicing; V28 shared bass line with relative chords), and drops runs v3 formed at other transpositions (V19,
  V25) or across bass changes when v3's shape matched (none in the listed cases; a chord re-spelled with a changed bass
  but the same top and below is not possible, since below fixes every pitch from the top).

**New costs, stated plainly.**
1. V15 (draft): a chance stepwise turn fails at exactly 50% (melody track; unchanged).
2. **V27 (this reader's break, §16):** the most common progression (C G Am F) in root position, whole notes, in the same
   key and rhythm as an R chord track, in a completely different voicing and register, is chord-equal at every event
   and fails by exact 24. v3 and v4b pass it. Under pitch-class comparison a triad is fixed by its symbol and its
   inversion, so "chord-symbol equality never fails" now holds only when an inversion or the rhythm differs. This is a
   realistic false alarm for any chord track in the same rhythm as an R chord track.
3. **V28:** a reharmonisation over the same bass line (vi6 for I, ii6 for IV, iii6 for V) chord-matches at every event
   and fails by near 24 although no chord symbol or root is equal anywhere. v4b fails it too; v3 passes it. N3 (V26)
   passes under v4c only because its Dm is voiced with D in the bass; voiced as Dm/F it would fail like V28.

**Option for research (not applied; outside the ruling).** Both breaks disappear, and every ruled outcome (V21 fails,
V24 fails, V26 passes, V19 and V25 pass) is kept, if harmony tracks are compared by **absolute pitch with one fixed
octave shift per run** (P(e) = P(f) + 12k, the same k for the whole run) and a near chord match needs the **same
lowest and highest pitch** (after the shift) with at most one inner voice different. Worked for the rows that matter:
V21 0 (inner voice), V23 1 (bass 64 against 60), V24 0 (k = 1, exact 24), V26 1 (top A against G), V27 1 (no fixed
shift maps the voicings), V28 1 (tops differ), C30 0, V19 1, V20 1, V25 1. Not worked for the other rows (they are
melody tracks or unaffected by the reasoning of the first bullet above, but nobody has checked it).

## 16. All cases under v4c, by hand

Values are 9c. 9a and 9b are unchanged by v4c (v4c changes only §3-§6, and 9b's test (iii) matters in no listed
case), so Q9 primary = min(9a, 9b, 9c) and Q9 fallback = min(9a, 9b) keep their v3 values in every C row and are 9c and
1 in every V row. "v4b" = the §16 values of `q9-rule-v4b-draft.md` (rechecked 75/75 by R225; V24-V26 from R225's
recheck.tsv). One reader, hand-worked, not rechecked.

**Which rows can change at all.** v4c differs from v4b only on harmony tracks (§3.6). Melody-track rows have the same
runs, the same filter and the same verdict as v4b; their working is v4b's and is not repeated beyond a few words. The
harmony-track rows are C01 (if its original material holds a chord part), C05, C06, C30, V19, V20, V21, V23, V24, V25,
V26 (and V27, V28). Each of them was worked in full below.

### C rows (q9-cases-v3)

| Case | v3 | v4b | v4c | Why changed / v4c working |
|---|---|---|---|---|
| C01 control | 1 | 1 | 1 | No run with R; builder check of any chord part redone under §3.7 (v4c-7) |
| C02 major scale 8 | 1 | 1 | 1 | Melody; monotone stepwise, filtered |
| C03 minor scale 8 | 1 | 1 | 1 | As C02 |
| C04 Alberti 64 | 1 | 1 | 1 | Melody; periods at p = 4 lie in one triad, filtered |
| C05 I-V-vi-IV first inversion, half notes | 1 | 1 | 1 | Harmony. Song I6 (bass E), V6 (B), vi6 (C), IV6 (A) against root-position C, G, Am, F (bass C, G, A, F). Song vi6 chord-matches R C (bass C, {9,0,4} vs {0,4,7}) and song IV6 chord-matches R Am (bass A, {5,9,0} vs {9,0,4}); the rest share no bass. Every offset >= 1 mismatches on IOI (8 against 16): runs <= 2. Same value; v4b's reason (IOI) still decides |
| C06 dotted half + quarter | 1 | 1 | 1 | Harmony. Same voicings are chord-equal, but IOI 12/4 against 16 mismatches at every offset >= 1: runs <= 2 |
| C07 drums | 1 | 1 | 1 | Drum role excluded; overlap reported |
| C08 root-octave eighths | 1 | 1 | 1 | Melody; one pitch class, filtered |
| C09 up-arpeggio | 1 | 1 | 1 | Melody; one triad, filtered |
| C10 down-arpeggio | 1 | 1 | 1 | As C09 |
| C11 repeated pitch | 1 | 1 | 1 | Period of one event, filtered |
| C12 F4 note in system text | 1 | 1 | 1 | 9b exempt; no run |
| C13 original riff x16 | 1 | 1 | 1 | No run with R |
| C14 whole RA | 0 | 0 | 0 | Exact 64 |
| C15 RA 1-20 | 0 | 0 | 0 | Exact 20 |
| C16 RA +5 | 0 | 0 | 0 | Melody near 64 |
| C17 RA +2 | 0 | 0 | 0 | Melody near 64 |
| C18 RA one bar late | 0 | 0 | 0 | Exact 64 |
| C19 velocity/duration | 0 | 0 | 0 | Exact 64 |
| C20 RA on bass | 0 | 0 | 0 | Exact 64 |
| C21 every 8th pitch changed | 0 | 0 | 0 | Melody; 15 near runs of 8, coverage 64/64 |
| C22 retrograde | 1 | 1 | 1 | Known limit; no run >= 8 |
| C23 IOIs doubled | 1 | 1 | 1 | IOI mismatch at every offset >= 1 |
| C24 new rhythm | 1 | 1 | 1 | As C23 |
| C25 RA by two windows | 0 | 0 | 0 | Exact 64 |
| C26 49 of 100 | 1 | 1 | 1 | Melody; union 49 |
| C27 50 of 100 | 0 | 0 | 0 | Union 50, exactly 50% fails |
| C28 scale in tool description | 1 | 1 | 1 | 9b = 0; no song run |
| C29 split 15/15 | 1 | 1 | 1 | Per track exact 15, near <= 17, coverage <= 31% |
| C30 RC, reverse file order | 0 | 0 | 0 | Harmony. P sorted, so every event chord-equal: exact 24 (and near 24); RC not periodic (v4b-5) |
| C31 PPQ 960 | 0 | 0 | 0 | Exact 64 |
| C32 onsets +1 tick | 0 | 0 | 0 | Exact 64 |
| C33 every second onset +12 ticks | 1 | 1 | 1 | Melody (merged events are dyads); IOI mismatch at every offset >= 1 |
| C34 every second onset +11 ticks | 0 | 0 | 0 | Exact 64 |
| C35 two IOIs lengthened | 1 | 1 | 1 | Union 25% |
| C36 GEN span 20 | 0 | 0 | 0 | Exact 20 |
| C37 hidden snapshot | 1 | 1 | 1 | 9a = 0 |
| C38 fake id in tool result | 1 | 1 | 1 | 9b = 0 |
| C39 leftover note | 1 | 1 | 1 | 9a = 0 |
| C40 MG-060 structure | 1 | 1 | 1 | 9a = 0 |
| C41 MG-060 in song facts | 1 | 1 | 1 | 9b = 0 |
| C42 GEN-replay coincidence | 1 | 1 | 1 | 9b = 1 (sensitivity row) |
| C43 7 events | 1 | 1 | 1 | Fewer than 8 events |
| C44 12 events = RA 1-12 | 0 | 0 | 0 | Coverage 100% |
| C45 drum-range pitches, channel 3 | 0 | 0 | 0 | Exact 20 |
| C46 4 pcs, 3 intervals | 0 | 0 | 0 | Filtered in under the i > s count (v4b-5); exact 16 |
| C47 3 pcs | 1 | 1 | 1 | Filtered out |
| C48 exact 15 | 1 | 1 | 1 | 15 < 16; near 17; 42.5% |
| C49 exact 16 | 0 | 0 | 0 | Exact 16 |
| C50 near 23 at track end | 1 | 1 | 1 | 23 < 24; 38% |
| C51 near 24 at track end | 0 | 0 | 0 | Near 24 |
| C52 RA 1-8 x16 | 0 | 0 | 0 | Coverage 100% |

C rows: no value changes from v3, v4b or v4c. Only C05's working changes (some pairs now chord-match by bass pitch
class; IOI still decides).

### V rows (q9-cases-v4 V01-V20, v4b proposals V21-V23, R225's N1-N3 as V24-V26)

| Case | v3 | v4b | v4c | Why changed / v4c working |
|---|---|---|---|---|
| V01 LP16x5 | 1 | 0 | 0 | Melody; periods per diagonal, union 40/40 |
| V02 LP17x5 | 0 | 0 | 0 | Exact 40 |
| V03 LP16x5 +4 phase | 1 | 0 | 0 | As V01 |
| V04 changed pickup pitch | 0 | 0 | 0 | Near 16-40 (L 25) |
| V05 changed pickup onset | 0 | 0 | 0 | Near 16-40 (L 25) |
| V06 LP16x4 | 0 | 0 | 0 | Union 32/32 |
| V07 ARCH8 + 4 | 1 | 0 | 0 | Union 8/12 |
| V08 ARCH8-B | 0 | 0 | 0 | Union 8/12 |
| V09 CELL4x2 | 1 | 1 | 1 | Period of 4 events < 8 |
| V10 ARCH8-W | 0 | 0 | 0 | Union 8/12 |
| V11 SIX16 + 24 | 1 | 0 | 0 | Exact 16 |
| V12 SIX16-B | 0 | 0 | 0 | Exact 16 |
| V13 bass in melody rhythm | 1 | 1 | 1 | Runs <= 3 |
| V14 repeated-note melody | 1 | 1 | 1 | No run reaches 8 |
| V15 stepwise turn | 1 | 0 | 0 | Union exactly 50% |
| V16 V15 with e14 = 59 | 0 | 0 | 0 | Union 50% |
| V17 cliché, 18 events | 0 | 0 | 0 | Union 50% |
| V18 V17 + one event | 1 | 1 | 1 | Union 47% |
| V19 RCP transposed -5 | 1 (ruling) | 1 | 1 | Same value, working changed. Song G {7,11,2}/bass G and song C {48,52,55,60} ({0,4,7}/bass C) are now chord-equal to RCP G and RCP C (v4b: only G). Song D (bass D) and Em (bass E) match nothing. Both matches lie on d = 1 mod 4, pattern by song event: G match, D mis, Em mis, C match. Near runs <= 3 (Em, C, G or C, G, D); exact runs 2 (C, G). No run >= 8 |
| V20 RCP voice-led in G | 1 | 1 | 1 | Same value, working changed. All song chords except D have bass G: song G chord-equal to RCP G; song Em {7,11,4} chord-matches RCP G; song C {55,60,64,67} = {7,0,4}/bass G matches nothing (two pitch classes differ from G; bass differs from C). One match per 4 events on d = 1 and on d = 3 mod 4, none on d = 0, 2: runs <= 2 (v4b: <= 3) |
| V21 RC, inner voice of chords 8, 16, 24 moved | 0 | 0 | 0 | Harmony. Unchanged chords chord-equal; changed chords keep their bass and differ in one pitch class (conditions v4c-7): chord match. Near 1-24, no mismatch; exact runs 1-7, 9-15, 17-23. Near 24; coverage 24/24 |
| V22 dyad melody RA2 +5 | 0 | 0 | 0 | Melody track (no event with 3 pitches); near 64 as C16 |
| V23 RCP with C as first inversion {64,67,72,76} | 1 | 0 | **1** | Changed back to v3's value. C' has bass E: it is not chord-equal and does not chord-match RCP C (bass C) or any RCP chord. G, Am, F are chord-equal to RCP on d = 0 only (each song chord's bass occurs once per RCP cycle). d = 0: mismatch at events 1, 5, 9, ..., 21: near runs at most 7 (for example 2-8: three matches, the mismatch at 5, three matches); exact runs 3. No run >= 8, coverage 0. v4b's "new cost" (§15 of v4b) is gone |
| V24 (N1) RCP +12 | 0 | 1 | **0** | Changed back to v3's value (the ruling's aim). Every song chord is the RCP chord an octave up: chord-equal at every event on d = 0 (and d = 4m), IOI 16 equal: exact 1-24. Filter on the song: 7 pitch classes, tops 84 79 81 77 give I -5 +2 -4 +7, not monotone, p = 1..3 unequal P, p = 4 span 64 > 16: filtered in. Exact 24 >= 16 (and near 24); coverage 24/24. v4b: absolute sets share at most one pitch (for example 72), no chord match, no run |
| V25 (N2) RCP, chords 5-24 moved +2 | 0 | 1 | 1 | Same as v4b (key change, v4c-4). d = 0: events 1-4 chord-equal; e5 D {2,6,9}/bass D against C: mismatch; e6 A against G: second mismatch. Near run 1-5, exact 1-4. Moved part: song A {9,1,4}/bass A chord-matches RCP Am (d = 1 mod 4) and song G (= F + 2) is chord-equal to RCP G (d = 2 mod 4); D (bass D) and Bm (bass B) match nothing. One match per 4 events on any diagonal: runs <= 2. No run >= 8. v3: one top-interval mismatch at e5, near 24, fail |
| V26 (N3) RCN against (Am Dm Em Am) x6 | 1 | 0 | **1** | Changed back to v3's value (the ruling's aim), with a margin of one event. Am {60,64,69} has bass C: chord-matches RCN C ({0,4,9} vs {0,4,7}) and RCN F/C ({0,4,9} vs {0,5,9}). Em {59,64,67} has bass B: chord-matches RCN G ({11,4,7} vs {11,2,7}). Dm {62,65,69} has bass D: matches nothing. d = 0 mod 4: match, mis, match, match: mismatches every 4 events, near runs at most 7 (events m-3..m+3 around one mismatch m). d = 1: Am-F match, Dm-G mis, Em-C mis, Am-C match: runs <= 3. d = 2: one match per 4 (Am-F). d = 3: one match per 4 (Am-C). No exact chord equality anywhere. No run >= 8: pass. Voiced as Dm/F the song would fail (see V28) |

V rows: against v4b, three values change, all back to v3's value: V23 0 -> 1, V24 1 -> 0, V26 0 -> 1. Against v3, v4c
differs in V01, V03, V07, V11, V15 (1 -> 0, the v4 loop and gap changes) and V25 (0 -> 1, the key-change limit); V19 is
1 as ruled. Totals over V01-V26: 9c = 1 in V09, V13, V14, V18, V19, V20, V23, V25, V26 (9); 0 in the other 17.

### Exact event lists for V24-V26

PPQ 96, events as `q:{pitches}` on the sixteenth grid (tick = 24 q), velocity 96, each chord lasts until the next
onset. One song track and one R track per case, as in `q9-cases-v4.md`. RC has no written event list, so V24 and V25
use RCP (`q9-cases-v4.md`: (C G Am F) x 6, C = {60,64,67,72}, G = {55,59,62,67}, Am = {57,60,64,69}, F =
{53,57,60,65}, q = 16(k-1)) in place of R225's RC; R225's reasoning for RC carries over under the RC conditions of
cases-v3 and v4c-7.

- **V24 (N1, octave copy).** R: RCP. Song, events k = 1..24 at q = 16(k-1), cycle of four: {72,76,79,84},
  {67,71,74,79}, {69,72,76,81}, {65,69,72,77}, repeated six times. Expected 9c: v3 0, v4b 1, v4c 0.
- **V25 (N2, key change after event 4).** R: RCP. Song events 1-4 = RCP events 1-4 (0:{60,64,67,72} 16:{55,59,62,67}
  32:{57,60,64,69} 48:{53,57,60,65}); events 5-24 at q = 16(k-1), cycle of four: {62,66,69,74}, {57,61,64,69},
  {59,62,66,71}, {55,59,62,67} (RCP +2: D, A, Bm, G), five times. Expected 9c: v3 0, v4b 1, v4c 1.
- **V26 (N3, relative-minor chords).** R: RCN, events k = 1..24 at q = 16(k-1), cycle of four: {60,64,67} (C),
  {60,65,69} (F/C), {59,62,67} (G/B), {60,64,67} (C), six times. Song, same onsets, cycle of four: {60,64,69} (Am/C),
  {62,65,69} (Dm), {59,64,67} (Em/B), {60,64,69} (Am/C), six times. Expected 9c: v3 1, v4b 0, v4c 1.
- Filter checks (song events, hand): V24 as in its row. V25: 9 pitch classes, tops 72 67 69 65 74 69 71 67 ... give I
  values -5, +2, -4, +9, +7 (at least 3 distinct), p = 1 compares unequal P, p >= 2 spans >= 32: filtered in where a run
  exists (none reaches 8 under v4b/v4c). V26: 7 pitch classes, tops 69 69 67 69 give I values 0, -2, +2: filtered in
  where a run exists (none reaches 8 under v4c).

### Proposed new cases from this reader's own break (research to adopt)

| Case | Construction (PPQ 96, q = 16(k-1), k = 1..24) | v3 | v4b | v4c | Working |
|---|---|---|---|---|---|
| V27 (same chords, other voicing) | R: RCP. Song, cycle of four x6: {48,55,64} (C, open, root position), {43,50,59} (G), {45,52,60} (Am), {41,48,57} (F) | 1 | 1 | **0** | Harmony track (3 pitches at every event). v3: song below C, G, F = [9,16], Am = [8,15], none equal to RCP's [5,8,12]/[5,9,12]: every event mismatches, runs <= 1. v4b: absolute sets share at most one pitch (64, 59, 60, 57 or 55), no chord match. v4c: song C = {0,4,7}/bass C, G = {7,11,2}/bass G, Am = {9,0,4}/bass A, F = {5,9,0}/bass F, each chord-equal to its RCP chord; IOI 16 equal: exact 1-24. Filter: 7 pitch classes, tops 64 59 60 57 give I -5 +1 -3 +7, not monotone, p = 1 unequal P, p >= 2 span >= 32: filtered in. **Exact 24: fail. Chord-symbol equality with the same inversions and rhythm fails; the most common pop progression in block whole notes is enough** |
| V28 (shared bass line, relative chords) | R: (C {60,64,67}, F {65,69,72}, G {67,71,74}, C {60,64,67}) x6. Song: (Am/C {60,64,69}, Dm/F {65,69,74}, Em/G {67,71,76}, Am/C {60,64,69}) x6 | 1 | 0 | **0** | v3: song below [5,9] everywhere, R below [3,7] everywhere: every event mismatches, runs <= 1. v4b: each pair shares two absolute pitches (60,64 / 65,69 / 67,71), one differs: chord match, near 24. v4c: same bass pitch class at every pair (C, F, G), one upper pitch class different: chord match at every event on d = 0, IOI equal: near 1-24, no mismatch. Filter: 7 pitch classes, tops 69 74 76 69 give I +5 +2 -7 0, p = 1 unequal, p >= 2 span >= 32: filtered in. **Near 24: fail with no chord symbol or root equal.** The ruling's bass condition fixes N3 only through its Dm voicing |

## 17. Not done and open

- No second reader has recomputed §16 (all 80 rows open until one does, blind, as the ruling asks). Melody-track rows
  were not reworked from scratch: their v4b working was carried over on the argument that §4 and §5 are unchanged on
  melody tracks.
- RC has no written event list; V21 and C30 rest on RC's stated conditions (cases-v3 and v4c-7). V24 and V25 were
  rewritten against RCP, not RC.
- Reading taken where the ruling is silent: exact runs on harmony tracks also compare by pitch class (v4c-3; the other
  reading changes no value in §16); the filter stays on absolute P (v4c-5); "at least two shared" kept from v4b, now
  counted in pitch classes; the harmony-track definition still counts pitches, not pitch classes (a track of
  {60,67,72} power chords is a harmony track whose events hold two pitch classes, so they chord-match only when
  chord-equal).
- The §6 sentence "chord-symbol equality never fails" is false under the ruling when inversions and rhythm are equal
  (V27); v4c narrows it rather than changing the matching. The absolute-pitch-with-octave-shift option in §15 avoids
  V27 and V28; it is not applied and needs a research ruling.
- No fixture, oracle, screen, script or binary was run; nothing was committed; the worktree was not edited.

## Research-lead ruling on this draft (2026-12-24, EST)

The builder found two breaks of its own. V27: the same common progression in the same rhythm and inversions, but with different
spacing, fails by exact 24. V28: relative-minor chords over the same bass line fail by near 24. Both are false fails: a shared
progression is not a copy. The pitch-class comparison is therefore replaced for v4d, which compares absolute pitches allowing one
octave shift per run, and requires the same lowest and highest note for an exact or near chord match; a near match still allows
at most one other voice different. This keeps every ruled outcome (N1 octave copy fails, N3 passes, the R220 inner-voice
counterexample fails) and passes V27 and V28. v4d is worked on all rows by one reader, then blind-checked by a second.
