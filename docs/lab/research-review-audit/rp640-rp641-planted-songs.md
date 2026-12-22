# Planted songs: transition devices, groove measures (RP-640) and song structure (RP-641)

Group R6, 2026-12-22, times in EST. Exploratory: no registered entry, and no song is called better than another. Nothing was
listened to. All songs were written by hand for these checks; no music was copied.

**Program.** Drop `build-proto-49b6103a98` (a build that has not passed a gate), copied to
`C:/GIT/MidiGenesis-tmp/research-r/runs-6/bin/`. Each program used is compared with the drop's SHA256SUMS before a batch.
`midigenesis.exe` 691a9f0c..., `midigenesis_ws.exe` 1a3d326e... Scripts, songs and outputs stay in that work folder.

## Part A: the four planted cases of the MG-3373b ruling

**Question.** Do the devices and `longform.transition_smoothness` behave as the ruling in `rp-loop-handoff.md` says?

**A fact found before the run: no command reports the devices.** At 49b6103a98 and at `origin/main` the functions
`transitions`, `transitionsWith` and `albumTransitions` are called only by two test files under `tests/album/checks/`. There
is no command and no MCP tool. So the four cases cannot be run fully through the product. Changes made for that:

1. Smoothness comes from the product: `midigenesis.exe analyze a/CASE.mid --all` (it reports 153 metrics).
2. The devices come from `devices.py`, a copy of the three rules of `src/analysis/transition_detectors.cpp` in Python. It
   must first give the right answer on 12 fixtures taken from `tests/album/checks/transition_detectors_check.cpp`.
3. The compiled rules run once in the drop's own test program: `mg_core_tests.exe transition_detectors_check` and
   `mg1549_transition_window_check`. That tests the compiled code on its own fixtures, not on the songs below.

**Songs.** Three sections of 8 bars in 4/4 at 110 bpm, set by MIDI markers: lead (eighths), bass (quarters) and kit. All
velocities are 80. Section A has fewer hi-hats, so the base is not perfectly even. Usage = boundaries
with a device over all boundaries.

| File | Change against its base | Stated: smoothness | Stated: devices |
|---|---|---|---|
| case1 | the same file again | same | same |
| case2 | section B: every second onset of each lane removed | changes | same |
| case3 | last bar of A: velocities 80, 88, 96, 104 by beat, all tracks | same | ramp appears at bar 9 |
| case4 | one lead note in bar 12 moved by a sixteenth | same | same |
| fail4 | planted failure: that note deleted. The check must say NOT AS STATED | same | same |

**Limits, expected from reading the code.** The ruling's wording should fail in these seven cases, each with its own base.

| File | Change against its base | Expected: smoothness | Expected: devices |
|---|---|---|---|
| lim2s | B thinned evenly, but the notes that stay form a rising line | changes | a sweep appears |
| lim2o | B thinned evenly, 7 lead notes in a bar, so 4 and 3 stay in turn | changes | thinning appears |
| lim2m | B lies between A and C in density (4, 8, 12 a bar) and is thinned to 6 | **same** | same |
| lim3a | only the lead rises; the kit keeps an accent on beat 1 | same | **same, no ramp** |
| lim3d | as case3, but the last bar already has a density ramp | same | the kind changes, usage does not |
| lim3b | as case3, but the last bar has notes on beats 1 and 3 only | same | **same, no ramp** |
| lim4b | sections of 4 bars; one note moved from bar 6 to bar 7, count kept | same | thinning appears at bar 9 |

**Count.** 20 songs, one command each, plus two test programs; all of it twice. **Pass rule.** The ruling holds if case1 to
case4 are as stated. fail4 must be reported as not as stated, otherwise the check is void. A limit that behaves as expected
means that the ruling needs that condition in its text. "Same" is exact equality of the printed value.

**sha256 (first 16 digits), scripts:** common.py e7e97292f5a5162a, devices.py f23a825bdfad27ad, a_songs.py 2c80a9b5a1a7211b,
a_run.py 7a4e5be0df650b83.
**Songs:** base acf97cdc5ed231e8, case1 acf97cdc5ed231e8, case2 7455754394edc582, case3 c8113e0e0a0dc283, case4
97509fe007514ff3, fail4 6c0ac81800358491, lim2m-base 9a1a00b66a3c03e1, lim2m 6217bfc88b70b5ce, lim2o-base 8d99f4ec418cbbed,
lim2o bf198b0a955b0369, lim2s-base df3a001441591060, lim2s fb8e9f819a077566, lim3a-base afd8d60d3452c98e, lim3a
b40e77c9a55ec7ca, lim3b-base 726462912f48a9af, lim3b 25f5d20d3892b392, lim3d-base c71f71ca4ab5b9bf, lim3d 44afa00e0b8b89ef,
lim4b-base bfb509989482bd1c, lim4b fa48a158f3e2d1ea.

**First run, 14:27: void.** The planted failure fail4 did not trip the check, so by the pass rule the first run counts for
nothing. The program was not at fault; the planted song was. Section B (24 notes a bar) lies between A (20) and C (24), and
there smoothness does not see a small loss. This is the limit of lim2m again. The other 11 lines were as stated, twice.

**Change before the second run.** Two new planted failures: fail5 deletes a lead note in bar 4 (section A); smoothness must
change, but is entered as "same". fail6 deletes a lead note in bar 8, the last bar of A; thinning must appear, but no device
is entered. Both must be reported as NOT AS STATED. fail4 stays in the table as an observation. Everything else is
unchanged. The songs' sha256 values stay, with fail5 ab83d0bfa00bc346 and fail6 bee173621bcea69e; a_songs.py is now
a610e5814f1a3063 and a_run.py 0934c3a9cd17d18d. The whole part is run again, twice.

### Results of part A (second run, 14:28, 22 songs, two equal passes)

**The four cases behave as the ruling says (4 of 4), but the wording of cases 2, 3 and 4 is true only under conditions.**
Both new planted failures were reported as not as stated, so the check counts.

| Case | Smoothness | Usage | Device that changed | As stated |
|---|---|---|---|---|
| case1 | 0.916667, same | 0/2, 0/2 | none; all 153 metrics equal | yes |
| case2 | 0.916667 to 0.583333 | 0/2, 0/2 | none | yes |
| case3 | 0.916667, same | 0/2 to 1/2 | velocity ramp at bar 9 | yes |
| case4 | 0.916667, same | 0/2, 0/2 | none (40 other metric records changed) | yes |
| fail5, fail6 | 0.916667 to 0.914062 | 0/2 to 0/2 and 1/2 | fail6: thinning at bar 9 | no, as planned |

All seven limits behaved as expected. A device appeared in lim2s (sweep of 4 notes, bar 17), lim2o (thinning, bar 17) and
lim4b (thinning, bar 9). In lim3d only the ramp kind changed, density to velocity, usage 1/2 both times. lim2m kept 0.666667
exactly. lim3a and lim3b showed no ramp although the velocities rise.
Smoothness was measured by the program. The device columns come from the Python copy; the compiled detectors passed their
own two test programs (exit 0, twice), but were never run on these songs.

**Conditions to add to the ruling before engineering builds from it**

1. *Case 2:* remove the same positions from every bar, so that no rising or falling line and no uneven bar is left. A middle
   section must end up sparser than both neighbours, or start denser than both. If its density stays between them,
   smoothness does not change at all, even when a quarter of the notes go (lim2m, and fail4 with one note).
2. *Case 3:* the beat averages over **all** tracks must rise, over at least three beats with notes. One rising part under an
   accented drum part gives no ramp. If a density ramp was there already, only the kind changes; compare the kind too.
3. *Case 4:* the note must stay out of the last two bars before a boundary. In sections of 4 bars, bar 3 is one of them.
4. *"Where a device could be evaluated" does almost nothing* (code reading only). `evaluated` is false only for thinning,
   when the window starts at bar 1. Sweep and ramp always say evaluated, also in a silent bar, in a song with drums only,
   and in a bar of two beats, where a ramp is impossible. So the divisor is always the number of boundaries, and the result
   is undefined only without a boundary. If "could not happen" must differ from "did not happen", the detectors need that
   first.
5. *Engineering must add a caller:* no command or MCP tool reports the devices today.

## Part B: groove measures (RP-640, Protocol 2 of `rp-loop-g.md`)

**Question.** Do the two pairing measures rank planted kick and bass songs as their names say? **Command,** one per song:
`midigenesis_ws.exe studio analyze --all --json --input b/SONG.mid --seed 1`. The chance figure is the report's own: 200
shuffled pairings. The kick plays sixteenths 0, 4, 6 and 12 in all 8 bars; the bass has 4 notes a bar.

| Song | Bass | Expected alignment | Expected coverage | sha256 |
|---|---|---|---|---|
| 1 interlock | 2, 8, 10, 14 | 0 | 0.3333 | ce2ca30caae300e7 |
| 2 unison | with the kick | 1 | 0 | afcbdf5bc083e0a9 |
| 3 shifted | the kick rhythm an eighth later | 0.25 | 0.25 | 82b9846300e00833 |
| 4 late60 | with the kick, 60 ticks late | 1 | 0.3333 | 2e3e8c17ca670675 |
| 5 other song | bass of another hand-written song | 0.125 | 0.2917 | 355206943c2c01e4 |
| 6 drums only | none | unknown | unknown | aee1f42861a1fb03 |
| 7 late59 (added) | with the kick, 59 ticks late | 1 | 0 | fd6150eb4ad6e41a |

The expected values come from our own arithmetic on the notes (`b_songs.py`), not from the product. **Pass rule, songs 1 to
6.** Alignment: unison is highest (a tie counts) and above its chance mean. Coverage: interlock alone is highest. Drums
only: both unknown. **We expect the coverage rule to fail:** 60 ticks is half a sixteenth, the grid rounds it up, and song 4
then ties with the interlock song. Song 7 shows the other side of that edge and is outside the rule. **Planted failure.**
The rule applied with songs 1 and 2 swapped must fail. Changes from the older protocol: song 7, and the kick is uneven,
because an even kick shifted by an eighth is the same song as the interlock. Scripts: b_songs.py bb9126e1367df25c, b_run.py
639411174d1aac7c. Two passes.

### Results of part B (14:32, 7 songs, two equal passes)

Measured and expected values are equal for all 12 known values. Chance mean, and 95% of the 200 draws in brackets:
songs 1 and 3 about 0.25 for both measures (alignment 0.063 to 0.406, coverage 0.198 to 0.313); songs 2 and 7 alignment 0.258
(0.063 to 0.469), coverage 0.248 (0.167 to 0.313); song 4 alignment 0.493 (0.375 to 0.656), coverage 0.242 (0.156 to 0.302);
song 5 alignment 0.253 (0.125 to 0.406), coverage 0.249 (0.188 to 0.292).

- **Alignment passes.** Unison is highest, tied with the late unison, and far above chance. The interlock song gives 0,
  below its chance mean: alignment measures playing together, not a good fit. Print that beside the measure.
- **Coverage fails, as expected.** A bass that plays every note with the kick but 60 ticks late (75 ms at 100 bpm) scores
  the same as a true interlock. One tick less gives 0. In the same report the alignment says that all notes coincide, so the
  two measures contradict each other. The cause is the rounding of onsets to the sixteenth grid
  (`src/analysis/metric_rhythm.cpp:73`). The alignment counts up to and including 60 ticks (`metric_groove.cpp:82, 93`), so
  at 60 ticks its chance mean doubles too (0.49 against 0.26). Suggested: say so in the measure's text; change no value.
- **Drums only passes:** both are unknown.
- The swapped songs failed the alignment rule. The coverage rule had already failed, so the swap says nothing about it. Not
  planned: without song 4 coverage ranks interlock highest (0.3333, 0.2917, 0.25, 0) and the swap fails.

## Part C: song structure (RP-641, P-641 of `rp-loop-f.md`)

**Question.** Do the structure reports say what the notes say about returns, a loop, a decoy and density at bar 9? Plans,
table and the 16 commands are as in P-641. Middle sections are typed BRIDGE and outer ones VERSE (CHORUS in song 4). Only
LEAD places are read, because the bass repeats in every song. Themes (eight half notes): M `E5 G5 C6 A5 B5 D5 E5 C5`, N `C6
G5 F5 A5 G5 B5 C6 E6`, P `G5 E5 F5 C5 D5 G5 E5 G5`; a script checks that they share no three-interval pattern.

**Pass rule.** `melody recurrence` must place theme M at the right bars with the right shift; `lab detect` must find all 8
notes at the same bars and shift. Shorter fragments are counted but not judged. Songs 6 and 7: `density_step_signed` at bar
9 above 0 and below 0 at all three seeds. Song 5: the places must be 1, 5 and 9, and `melody recurrence` misses if it gives
the loop `return_match` 1.0, the value of a true return. `lab detect` only lists places, so it cannot fail there; that is a
limit of the check. **Expected misses:** `lab detect` on song 3, `melody recurrence` on song 5. **Planted failure.** The
reports of song 1 judged against song 4's expectation must both be a miss. Two passes. Plans: 1 f81efc3d693e4dd2, 2
63d75da16e350539, 3 32ad564531a8effe, 4 2a9a02d94b8a3ab2, 5 174b75d9a130862b, 6 eb6f10ea8aa585f8, 7 13eb18cc9f63f54d.
Scripts: c_plans.py 3d495e85b4056cb0, c_run.py b013f0879572b100.

### Results of part C (14:32, 7 plans, 16 commands, two equal passes)

| Song | `melody recurrence`: bars of M, shift, `return_match` | `lab detect`: bars of all 8 notes, shift | Verdict |
|---|---|---|---|
| 1 literal | 1, 9, same, 1.0 | 1, 9, same | both agree |
| 2 shifted | 1, 9, +5, 1.0 | 1, 9, +5 | both agree |
| 3 scale step | 1, 9, moved in scale, **0.571** | **1 only**, 3 fragments | detect misses |
| 4 decoy | 1, 0.143 | 1, 2 fragments | both agree |
| 5 loop | 1, 5, 9, same, **1.0** | 1, 5, 9, same | recurrence misses |
| 6 rising | 1, 9, same, 1.0; density +1.0 at 3 of 3 seeds | 1, 9, same | all agree |
| 7 withheld | 1, 0.0; density -0.5 at 3 of 3 seeds | 1 | all agree |

`melody recurrence` agrees on 6 of 7 songs, `lab detect` on 6 of 7, the seam table on 2 of 2. The planted failure was a miss
for both. No interval is given: planted songs are not a sample. The two misses are the expected ones:

- **Song 3.** `lab detect` cannot see a theme moved along the scale; it reports three short fragments (ENG-1 stands).
- **Song 5.** A loop gets the same `return_match`, 1.0, as a return after contrast (ENG-2 stands). On main the report also
  has a `returns` list (MG-3323, not in this drop). By code reading (`src/analysis/hook_recurrence.cpp:517-526` on main) it
  would call the loop "found in bars 5-12".

**New, not in P-641.** In song 3 `melody recurrence` contradicts itself: the places say that the theme returns in bar 9,
moved in the scale, but `return_match` is 0.571 (4 of 7 intervals), because `bestMatch` compares semitones only
(`hook_recurrence.cpp:251`; the same line on main). `TRANSFORM DIATONIC` writes such returns itself. Add this to ENG-1.
Test: a `DIATONIC 2` return has a match of 1.0 in scale steps.

## Sentences in the papers

No sentence about groove measures, transition devices or returns against loops is contradicted; the papers do not discuss
them. One statement needs a build named: here `longform.theme_recurrence` is known for a song made from a plan (0.667,
"theme M present in 2 of 3 sections"; song 1, run twice, not planned). The pinned build was not run, so its value is not
checked.

- `manuscript.md:396-397`, old: "theme recurrence is unknown (not measured) for MGL songs, because their themes are not
  tagged as motifs". Proposed: "on the pinned build, theme recurrence is unknown (not measured) for MGL songs, because their
  themes are not tagged as motifs; later builds tag them and measure it".
- `technical-report.md:515-516` and `:1851`, old: "theme recurrence [metric] is unknown (not measured) for MGL songs".
  Proposed: the same words with "on the pinned build," in front.

## Not checked

- Real songs: how often a device is present at a boundary by chance, so whether usage says anything, is open.
- Only 4/4, one tempo and one hand-written song per case. Other metres, swing, three or more parts and the MCP tools were
  not tried.
- The drop is not main. The transition, groove and motif detector files are identical on `origin/main`;
  `hook_recurrence.cpp` is not.
