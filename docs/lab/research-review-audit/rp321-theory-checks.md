# RP-321: are the music-theory checks right on hand-made cases?

Protocol written on 2026-12-22 at 18:57 EST, before any hand case was run (commit `06a26f97cc`). Results: sections 7 to 11.
Everything here is exploratory. No registered entry, no claim about any song, and nothing was listened to.
The older page (reading only, with the full check list, the references and the recorded error counts) is this file at
commit `f4a853ac6f`. Its section numbers are used below as "old section N".

## 1. Question

The product has 36 theory checks (old section 2). Ten have an independent reference. 74 hand cases were written on
2026-12-22 and not run. Does each check give the right answer on a planted pass and on a planted fail?

## 2. Inputs

| Input | sha256 (first 16) |
|---|---|
| Old cases, `rp321-theory-cases.tsv`, 74 rows | 1b7e47c19630a00d |
| `midigenesis_ws.exe`, copy of build `37b6567bed` | 84758f11feda6888 |
| `midigenesis_mcp.exe`, same build | 2b6d972496f8f89f |
| Held source: Herremans and Sorensen 2013, text of the PDF | 2d93a152e17a776b |
| Held source: Temperley 2011, text of the PDF | 6bd018b0d1b3a548 |
| Case data, `cases.py` | 39f207a2e26f8327 |
| Expected answers, `expect.py` | ad27b25c9a6041c9 |
| Runner, `run.py` with `mcp.py` | 2e7318271ea2f461, 17028fabefa0447e |
| Scorer, `score.py`; run comparison, `compare.py` | fbf93d89f985486a, 2b7c0f5491922ca2 |
| Arithmetic of the cases, `verify.py`; table writer, `mktsv.py` | 221248811ea61271, 8c8c7efd148d6a13 |

The scripts and outputs are in `C:/GIT/MidiGenesis-tmp/research-r/runs-25/`. The new table is
`rp321-theory-cases-run.tsv`: 92 scored rows from 87 case ids, plus 12 cases that no command reaches.
Huron 2001, Open Music Theory v1 and Hutchinson were read only through the project's own notes in
`theory-definitions.md`. Those three texts are not held, so a fault in the notes would not show here.

## 3. Cases checked before the run

`verify.py` works out intervals and motion from the notes with its own code. No case had an arithmetic fault. Four cases had an expected answer that no source supports. They were changed before the first run:

| Case | Change | Why |
|---|---|---|
| CP06 | "No fault" became "fault"; "no fault" is now the second answer | Fifths with an octave shift of both voices. Only a project rule excuses them |
| MV03 | The same | The same |
| MV04 | Not scored | Fifths across a rest. Only a project rule decides this |
| DP02 | Not scored | Diminished to perfect fifth between upper voices. No held source allows or forbids it by name |

Changes of route or wording, not of the expected answer:

- CP03 became two cases, because the search stops at the first fault. CP09 became CP09b, inside the search range.
- CP08 also holds a direct octave at the last step; only the melodic tritone is scored. CP07 and CP11 lost their second answer: the held 2013 paper decides both. FN04 gained a source (Temperley 2011).
- CA09 and CA10 also go through `cad.type` as CA09x and CA10x, because no command calls the section cadence.
- For the chord labeller, four bars of C major come first, so that the program finds the key.

Still without a held source: CP16 to CP18, FN01 to FN03 and all instrument ranges (IN01 to IN06). They are run and
counted apart. FN01 and FN02 are not blind: a trial of the tool on 22 December showed ii as predominant and iii as tonic.

**New cases.** Exactly ten checks had no case, so all ten got two (N01 to N20). The key estimate got a third (N15b).

## 4. How each check is reached

| Cases | Command |
|---|---|
| N01 to N14 | `midigenesis_ws studio theory check --notes FILE --json` |
| MV, DP, LT, CA07, CA09x, CA10x, CL, IN, N17, N18 | `midigenesis_ws studio theory check --input FILE --details --json` |
| N15, N15b, N16 | `midigenesis_ws studio theory key --input FILE --mode notes_only --profile kk` (and `temperley`) `--bass-weight 1 --json` |
| CP, IC | MCP `melody.counterpoint` with `show_rejects`: was this step refused, and by which rule? Seeds 1 to 80 until the step is visited |
| CP16 to CP18 | The same tool, seeds 1 to 60: its count of soft remarks against an own count, line by line |
| CA01 to CA06 | MCP `mgl.validate` with each of the four cadence goals; the accepted goal is the product's name |
| FN | MCP `harmony.progression`, six styles, three scales, 18 calls per style (the protocol said 36 by mistake); the function it prints |

No command reaches CP12, CP13, CP19, CP20, CA08 to CA10, FN05, IN07, IN08 and the two articulation cases (N19, N20).

## 5. Pass rule

- A fault case is right when the named check reports exactly the expected place. A clean case is right when it is silent.
  A label case is right when the name matches.
- "Second answer" is counted apart. It is not an error and not a pass.
- A check is "right on both" only if it has at least one right fault case, one right clean case, and no wrong case.
- With one or two cases for each check no error rate can be estimated. The answer can only be "right on these cases",
  "wrong on this case" or "not reached".

**Controls.** (a) The scorer on made-up answers: a check that is always silent and a check that always reports must both
fail. Done before this page: silent gives 30 missed and 5 second answers of 35; always reporting gives 27 false alarms
of 27. (b) Two planted cases with a wrong expected answer (PL1, PL2) must come out as "missed" and "false alarm".
(c) Everything runs twice in new folders; any difference in any byte voids the result until explained. (d) A third run
moves every note, key and chord up three semitones. The verdicts must stay the same. Instrument ranges are left out of it.

## 6. Funk

Five figures are run and described, not scored: a dominant-seventh vamp (FK1), sliding ninth chords (FK2), a bass and
guitar riff in octaves (FK3), sliding power chords (FK4) and a two-chord dorian vamp (FK5). Common-practice rules forbid
most of what is in them. A mark there is not a fault of the music. No held source describes funk part-writing, so the
statement that these figures are ordinary funk practice is general knowledge, not a cited fact.

## 7. Results, run on 2026-12-22, 18:58 to 19:05 EST

**Answer: 14 of the 36 checks are right on both a planted fail and a planted pass. Eight give at least one wrong answer.**
Four naming checks have no fault shown. Four are tested on one side only or only by counting. Six have no command.

The two runs gave 72 identical files each. The run three semitones up gave the same verdict on every scored row it held.
Both planted wrong answers were caught. Every observed value is in `rp321-theory-cases-run.tsv`.

| Kind of row | n | Right | Second answer | Wrong | Not reached | Share right, exact 95% interval |
|---|---:|---:|---:|---:|---:|---|
| Planted fail | 37 | 30 | 2 | 4 | 1 | 0.81 [0.65, 0.92] |
| Planted pass | 28 | 19 | 1 | 7 | 1 | 0.68 [0.48, 0.84] |
| Name | 25 | 17 | 4 | 3 | 1 | 0.68 [0.46, 0.85] |

These are the counts of the frozen score. Two more rows (DP02, MV04) are not scored, because no source decides them. The cases were chosen, not drawn at random, and some use one input twice. So
the intervals say how small the set is, not how often the product errs on songs.

**Three "wrong" rows are faults of my cases, not of the product:**

- N11: I wrote the two places as ticks 480 and 960. With half notes they are 960 and 1920, which is what the product
  gave. With that corrected, planted fails are 31 of 37, 0.84 [0.68, 0.94].
- CA09x and CA10x, notes only: two chords alone (G, C) also fit G major, and the product read them so. With six bars in
  C major first, it gives PAC and IAC, as expected (section 9).

### Each check

"Right" means right on the cases run. Numbers are those of the old section 2.

| Check | Planted fail | Planted pass | Note |
|---|---|---|---|
| 1 to 4, 8 `vl.parallel_fifths`, `.parallel_octaves_unisons`, `.hidden_outer`, `.voice_crossing`, `.unresolved_seventh` | right, each | right, each | |
| 5 `vl.spacing_upper` | right | right | Gap of exactly 12 passes |
| 6 `vl.range` | right | right | After the correction of N11 |
| 7 `vl.unresolved_leading_tone` | right | **version 2 wrong**, version 1 right | LT01 |
| 9 `vl.dim_to_perfect_fifth` | right | right, 3 of 3 | Also reports DP02, which no source decides |
| 10 `cad.type` | - | - | Names: PAC and IAC right with the chord map. vii half-diminished to I is "none" (second answer) |
| 11 Chord labeller | - | - | Names: 4 of 5. **vi7 is "unknown"** |
| 12 `key.estimate` | - | - | Names: 3 of 3, both profiles. Equal notes give "undefined" |
| 13, 35, 36 Section cadence, `articulation`, `polyphony` | no command | no command | |
| 14 `classifyCadence` | - | - | Names: 6 of 7. Minor v to i is "authentic" (second answer) |
| 15 `functionOf` | - | - | Names: ii and iii right; bVII is "predominant" (second answer); bII and bad text: no command |
| 16 `metric.voice.parallel_fifths` | right, 2 of 2 | **wrong** | MV02. Also reports fifths across a rest (MV04, undecided) |
| 17 `metric.voice.parallel_octaves_unisons` | right | right | |
| 18 `metric.voice.crossing` | right | no case | |
| 19 `metric.voice.spacing_wide` | right | right | Two gaps in one chord give one report (second answer) |
| 20 `metric.voice.unresolved_leading_tone` | right | **wrong, 3 of 3** | MV09, MV10, MV11 |
| 21 `metric.voice.unresolved_seventh` | right | **wrong** | MV13 |
| 22, 23, 25 `length`, `voice-crossing`, `range` | no command | no command | The generator never makes such a line |
| 24 `dissonance` | right, 3 of 3 | right, 2 of 2 | |
| 26 `leap` | right over an octave; **sevenths and tritones accepted** | right | CP07, CP08. A soft `big-leap` remark only |
| 27 `parallel-perfect` | right, 4 of 4 | right | Direct octaves have no rule (CP05, second answer) |
| 28 `perfect-start` | right | right | |
| 29 `perfect-end` | **wrong** | right | CP11: a fifth at the end is accepted |
| 30 `out-of-scale` | right | right | Refuses the raised leading tone in `minor` (CP15, second answer) |
| 32 `repeated-note` | right | no case | Same count as my own code on 180 lines |
| 31 `big-leap` | no case | no case | The same |
| 33 `parallel-imperfect-run` | not reached | not reached | The same, but none of the 180 lines had such a run; see section 9 |
| 34 `range` of `checkInstrument` | right, 3 of 3 | **2 of 3** | Trumpet, IN01. Table reached through `vl.range`, not through `checkInstrument` itself |

The planted pass for rules 24, 26 and 28 to 30 includes the clean line CP01.

## 8. Faults seen in the runs

Lines are at `37b6567bed`. Each was seen in both runs and, except the trumpet, also three semitones up.

1. `src/analysis/metric_voice_findings.cpp:81-86`: two parts that cross in contrary motion are called parallel fifths (MV02).
2. `metric_voice_findings.cpp:191-193` and `:203`: a repeated tendency tone counts as unresolved; the leading tone is
   judged over any chord; key changes are ignored (MV09, MV10, MV11, MV13).
3. `src/theory/checkers_voice.cpp:494-512`: version 2 reports an inner leading tone that falls to degree 5 before the
   chord changes (LT01). The product's tests already list this as an accepted difference from amendment A2.
4. `src/theory/voice_counterpoint_instruments.cpp:291`: the trumpet starts at 54, so 52 and 53 are out of range. The table says
   "sounding", and 54 is the written low note. We hold no published range table, so the musical half of this is open.
5. `src/theory/checkers_harmony.cpp:55-64`: no name for vi7 (CL05), nor for i7, I7 and IV7 (section 9).
6. `voice_counterpoint_instruments.cpp:110` and `:122`: melodic sevenths and tritones and a closing fifth are accepted. The held
   2013 paper forbids all three in strict style. This may be a choice; the tool should then say so.

Command for 1 to 5: `midigenesis_ws studio theory check --input a1/in/MV02.mgproj --details --json` (or MV09, LT01, IN01,
CL05) in the work folder. For 6: MCP `melody.counterpoint` with cantus [60, 59, 60], C major, low 48, high 84, seed 2.
All predictions of the old section 6 that could be run came true. Items 13, 35 and 36 still rest on reading.

## 9. Not planned: looks added after the first results

Two runs, identical. (a) The two closes with six bars in C major first: PAC and IAC, right. (b) i7 in A minor, and I7 and IV7 in C
major, each after four bars that set the key: all three "unknown". (c) Trumpet 53 is reported and 54 is not. (d) 240 more counterpoint
lines: all soft counts equal my own, and 7 lines had a `parallel-imperfect-run`. So check 33 counts as written, on 7 lines.

## 10. Funk: where a mark is not a fault

| Figure | What the product marks |
|---|---|
| FK1 Dominant-seventh vamp | `metric.voice.unresolved_seventh`, 2 times. The `vl` rule is silent, because the chord never changes |
| FK2 Sliding ninth chords | `vl` and `metric` parallel fifths, 2 each, and one unresolved leading tone. `--style power_chords` does not excuse them |
| FK3 Bass and guitar riff in octaves | `vl` and `metric` parallel octaves, 3 each: every move of the riff |
| FK4 Sliding power chords | `vl` and `metric` parallel fifths and octaves, 3 each. `--style power_chords` clears the `vl` marks, not the `metric` ones |
| FK5 Two-chord dorian vamp, Em7 to A7 | One unresolved seventh. Both chords are "unknown". The key is E minor or D major, by profile |

So the parallel, seventh, leading-tone, cadence and chord-name checks should not count against funk, nor against any style
built on vamps, riffs and seventh chords. Temperley 2011 reports bVII to I as common in rock, where the product calls bVII
predominant. We hold no source on funk itself, so for funk this is a reasoned warning, not a measured one.

## 11. Papers, and what was not checked

- **No sentence in `manuscript.md` or `technical-report.md` is contradicted.** Searched for theory check, voice leading, cadence,
  counterpoint, key estimate and trumpet. Line 1353 of the manuscript corrects my older page: E51 did hold passages built
  to catch false alarms, but the analysis counted none of them. "It held no such material" was wrong.
- Not checked: 12 cases without a command; whole songs, so there is no error rate; the three textbooks themselves; a
  published range table; any other build. DP02 and MV04 need a decision, not a run.
- RP-321 is answered for the cases a command can reach. It stays open for the six checks without one.

## 12. Second build, 24 December 2026, about 17:56 to 18:05 EST

All the cases a command reaches were run again, unchanged, on the drop `build-proto-c3c9a59fe9` (`midigenesis_ws.exe`
3fd507cacc8e0568, `midigenesis_mcp.exe` 1896a94e4ee3e413), twice, in new folders: the two runs gave 72 identical files.
Against the 22 December run every verdict is the same. Only one output changed in its bytes: the cadence messages of
`mgl.validate` now name the goal as written (`(CADENCE HALF)`). The not-planned cases of section 9 gave files identical to
the second extra run of 22 December. The 240 extra counterpoint lines again give soft counts equal to my own,
7 of them with a `parallel-imperfect-run`. The 12 cases without a command still have none: the `studio` help names no
section cadence, articulation or polyphony check, and bII never appears in 288 `harmony.cadence` and 192
`harmony.modulation` calls (both print a function), so FN03 stays unreached. Error counts per check, planted cases only:
31 true alarms, 3 misses (leap: CP07, CP08; perfect-end: CP11) and 7 false alarms (LT01 version 2, MV02, MV09 to MV11, MV13,
IN01). Names: 4 wrong, the vi7 label and the two notes-only closes, which are faults of my cases. Per check:
`C:/GIT/MidiGenesis-tmp/research-r/R183/counts.tsv` (sha256 first 16: c3680b0b21b45175). Not planned, not scored: the new
command `studio theory harmony-notes` names the CL05 chord Am7, so a second labeller in the product already knows the chord
that the theory check calls "unknown". The six faults of section 8 stand on this build. RP-321 stays open for the six checks
without a command; no error rate for songs follows from these cases.
