# RP-321: the product's music-theory checks and how each one is validated

Read on 2026-12-22 (EST): product code and tests at origin/main `e6a6f24ae1`, research records at `f4af0d9c9f`.
Everything about product behaviour here is **from reading, not run**. No product binary, build or test was run.
The cases are in `rp321-theory-cases.tsv` (74 cases).

## 1. Answer

- The product has 36 theory checks in the scope below. Ten have an independent reference with recorded error counts:
  the eight version 1 voice-leading rules, the cadence type and the key estimate.
- On constructed passages the product made 0 errors on the nine rules in the registered run E51 (240 positives for each
  voice rule, 480 for cadences). **That run measured missed findings only.** It records 0 hard negatives, and its
  control that flags everything also scored 0 false positives, so it held no material that could show a false alarm.
  Its outcome is `not_estimable`.
- One more check, diminished to perfect fifth, has two fixtures. The other 25 have no independent reference for their
  musical claim.
- "Independent" here means other code written from the same definitions text. It shows that the text was implemented
  as written. It does not show that the text is right, or that the rules hold on real songs.
- RP-321 cannot be marked validated yet. The error counts for the hand cases are open until engineering runs section 7.

Record conflict: the ledger has RP-321 as `pending`. `pending-triage.tsv:111` calls it closed by decision, because the
owner ended experiments on 2026-12-12. This file starts no experiment; the lead decides which status holds.

## 2. The checks

Origin of the expected values in the tests:

- **I**: independent reference or labels fixed by how the passage was built.
- **H**: worked out by hand by the project, usually without a cited source.
- **O**: the product's own earlier output, or the product's checker applied to the product's generator.

### 2.1 Definitions reading (`src/theory/checkers_voice.cpp`)

Tests: `core.r6_theory_voice_checkers` (I, H), `core.r6_theory_v2_checkers` (I),
`core.r6_theory_voice_consistency` (O: a stored baseline of the voice metrics).

| # | Check | Line | What it claims | Origin |
|---|---|---|---|---|
| 1 | `vl.parallel_fifths` | 206 | Two voices move the same way from a fifth to a fifth. A shift of both by octaves is excused; a rest breaks the pair | I, H |
| 2 | `vl.parallel_octaves_unisons` | 206 | The same for octaves and unisons | I, H |
| 3 | `vl.hidden_outer` | 237 | Outer voices move the same way into a fifth or octave and neither voice steps | I, H |
| 4 | `vl.voice_crossing` | 934 (v1), 296 (v2) | A lower voice sounds above its upper neighbour for two onsets (v1), or also for one beat (v2) | I, H |
| 5 | `vl.spacing_upper` | 938 (v1), 879 (v2) | Neighbouring upper voices are more than an octave apart; the pair with the bass is exempt | I, H |
| 6 | `vl.range` | 323 | A note is outside the voice's declared range | I, H |
| 7 | `vl.unresolved_leading_tone` | 486 | When a dominant chord ends, the leading tone does not rise a semitone; an inner voice may fall to degree 5 over I | I, H |
| 8 | `vl.unresolved_seventh` | 529 | When the chord changes, the seventh does not fall by step; the rising seventh in V4/3 to I6 is excused | I, H |
| 9 | `vl.dim_to_perfect_fifth` (v2 only) | 225 | Any two voices move the same way from a diminished to a perfect fifth | I, two fixtures |

### 2.2 Harmony and key

| # | Check | Where | What it claims | Tests and origin |
|---|---|---|---|---|
| 10 | `cad.type` | `src/theory/checkers_harmony.cpp:199` | PAC, IAC, DC, PC, HC or none at a phrase end | cadence checks in `tests/r6/theory/cadence/`: I on 31 dev passages; H for the table of extra rows |
| 11 | Chord labeller | `src/theory/checkers_harmony.cpp:603` | Names the chord of a span from its notes | `chord_labeller_check.cpp`: requires 62 of 62 planted spans, plus planted ambiguous spans (H). No reference program |
| 12 | `key.estimate` | `src/analysis/key_estimate.cpp:83` | Best key by profile correlation | `core.r6_key_modes` (I, H); `core.r6_key_shipped_equivalence` and `core.key_all_modes` (O) |
| 13 | Section cadence | `src/analysis/section_cadence.cpp:75` | A second cadence classifier, for section ends | `album.cadence_across_key_change` (H: PAC, HC, PC). No planted IAC or DC seen in the part read |
| 14 | `classifyCadence` | `src/theory/harmony.cpp:99` | Cadence family from two Roman numerals | `tests/unit/test_theory.cpp:153`: six cases (H, no source) |
| 15 | `functionOf` | `src/theory/harmony.cpp:123` | Tonic, predominant or dominant function | No direct test found |

### 2.3 Metric reading (`src/analysis/metric_voice_findings.cpp`)

The product calls these measurements, not verdicts. They still carry theory names, and
`src/workspace/merge_conflicts.cpp:271` uses them.

| # | Check | Line | What it claims |
|---|---|---|---|
| 16, 17 | `metric.voice.parallel_fifths`, `.parallel_octaves_unisons` | 70 | Notes sorted by pitch move in parallel perfect intervals |
| 18 | `metric.voice.crossing` | 104 | A part with a lower median sounds above one with a higher median |
| 19 | `metric.voice.spacing_wide` | 150 | A chord has a gap over an octave above its lowest note |
| 20, 21 | `metric.voice.unresolved_leading_tone`, `.unresolved_seventh` | 179 | The next note of the line does not resolve the tendency tone |

Tests: `tests/unit/test_metric_voice.cpp` (H), `tests/oracles/metric_family/` (I for the formula only: it computes the
same formula, so it cannot show that the formula is wrong), `core.r6_theory_voice_consistency` (O).

### 2.4 First species counterpoint (`src/theory/voice_counterpoint_instruments.cpp`)

| # | Check | Line |
|---|---|---|
| 22 to 29 | Hard rules `length`, `voice-crossing`, `dissonance`, `range`, `leap`, `parallel-perfect`, `perfect-start`, `perfect-end` | 102 |
| 30 | Hard rule `out-of-scale` | 233 |
| 31 to 33 | Soft rules `big-leap`, `repeated-note`, `parallel-imperfect-run` | 239 |

Tests: `test_theory.cpp:299` has a few hand cases for `parallel-perfect` and `dissonance` (H). Its 20 generated lines are
judged by the same checker (O). `control_response_check.cpp:156` has one planted `big-leap` (H). `test_mcp_melody.cpp`
checks generated lines with the product's own count (O). Check 1 calls this routine for its parallel test, so
`parallel-perfect` is covered indirectly.

### 2.5 Instruments (`src/theory/voice_counterpoint_instruments.cpp:354`)

| # | Check | What it claims |
|---|---|---|
| 34 | `range` | The note is outside the instrument table (lines 276 to 295 and 306 to 318) |
| 35 | `articulation` | The articulation is not listed for the instrument (a project choice, not theory) |
| 36 | `polyphony` | More notes sound together than the instrument can play |

Tests: `test_theory.cpp:324` (H). `catalogue_ranges_check.cpp:92` restates the table's own values (O). For the added
guitar and bass programs the code points to cited sources in spec 3712, which were not opened here.

### 2.6 Outside the count

Scale and chord spelling, chord tension, low tunings, register windows, MGL lint rules and the search that generates
counterpoint. The voice metrics that give a rate without a located finding are also outside, including
`voice.parallel_perfect_rate_v2`.

## 3. Independent references that exist

1. **Python reference**, `scripts/experiments/theory_reference/theory_reference.py`. It covers checks 1 to 10 and 12.
2. **Native oracle**, `tests/oracles/theory/`, a port of the Python reference (3,438 runs byte-identical). It adds no
   second opinion. Its 33 hand rows are 7 key, 6 voice-leading, 6 spacing and 14 cadence. None covers range, leading
   tone, seventh or diminished to perfect fifth.
3. **Labels by construction**, `tests/r6/theory/fixtures/` and `fixtures-v2/`.
4. **Third-party key profiles.** `g21d-key-profile.md` compares one profile with two outside implementations.

Sources behind the definitions: Huron 2001, Open Music Theory v1 and Hutchinson. The cited definitions record them; they
were not read again here.

## 4. Error counts on record

Reference against the construction labels, development set (`theory-reference-protocol.md`):

| Check | Passages | Mismatches |
|---|---:|---:|
| Parallel fifths | 219 | 0 |
| Parallel octaves and unisons | 218 | 0 |
| Hidden outer | 217 | 0 |
| Voice crossing | 217 | 0 |
| Spacing | 169 | 0 |
| Range | 217 | 0 |
| Leading tone | 170 | 0 |
| Seventh | 169 | 0 |
| Cadence type | 31 | 0 |
| Key, Krumhansl-Kessler profile | 168 | 3 |
| Key, Temperley profile | 168 | 2 |

Version 2: 158 passages with 0 reference mismatches after two corrections of the labels or the reference. Diminished to
perfect fifth has 2 passages there. The product differs from the reference on the leading-tone rule in 2 of the 158, and the
test lists both as accepted (`tests/r6/theory/v2/v2_checkers_check.cpp:85`).

Product, registered run E51 (version 1):

| Check | Found | Missed | False alarms | Hard negatives |
|---|---:|---:|---:|---:|
| Each of the eight voice rules | 240 | 0 | 0, not tested | 0 |
| Cadence type | 480 | 0 | 0, not tested | 0 |

- Source of the table: `per-rule.json` in the E51 run folder of the private results repository (sha256 `167d384a1b2b...`).
- The lower 95% bound for recall is 0.984 for a voice rule and 0.992 for cadences.
- The false-alarm evidence for the product is the development set in the CTest checks. It does contain near misses, but
  this review saw the test code, not a run log.
- On 57 of the song runs (19 of 24 songs, three seeds each) the voice checker refused the song, because its tracks are
  polyphonic. So there is almost no evidence on whole songs.
- E52, the accuracy of the key estimate, was not run: it had 10 clusters and needed 12. The product has no registered
  key error rate.

## 5. The hand cases

Each row gives the input, the expected answer, a second answer where sources disagree, the source, the reasoning, and
what the code does as read. The last column is empty for engineering.

| Area | Cases | Code as read differs from the expected answer |
|---|---:|---:|
| First species and consonance | 25 | 7 |
| Diminished to perfect fifth | 5 | 1 |
| Leading tone, amendment A2 | 2 | 1 |
| Metric reading | 14 | 8 |
| Cadence labels (three classifiers) | 10 | 2 |
| Harmonic function | 5 | 2 |
| Chord labeller | 5 | 1 |
| Instruments | 8 | 1 |
| **Total** | **74** | **23** |

- "Differs" is about the check the row names. Extra soft remarks in the code column do not count.
- The code column for the counterpoint, fifths and tendency rows comes from a small scratch script that repeats the
  arithmetic. The rest was traced by hand.
- No case for `articulation`: it is a project choice, so there is nothing to derive.
- Sources marked "locator open" are general textbook conventions. A reader must add the page before the paper cites them.

Where sources disagree (27 rows give both answers), the main ones are:

| Question | Answer A | Answer B |
|---|---|---|
| Consecutive fifths in contrary motion | Allowed (project, D4) | Forbidden (Huron's strict reading, Open Music Theory) |
| Direct fifth or octave | Excused if either voice steps (Huron; project, D2) | Never excused, or only if the upper voice steps |
| Diminished to perfect fifth without the bass | A fault (project, V11) | Allowed |
| Phrase ending on V7 | Half cadence (`classifyCadence`) | None (`cad.type`, which wants a triad) |
| Leading-tone chord to I | Imperfect authentic cadence | No cadence |
| Six-four chord on the fifth degree before V | I in second inversion (labeller) | An ornament of V |
| Function of iii and bVII | Tonic; predominant (code) | Dominant or none; dominant substitute |

## 6. Places where the code looks wrong (from reading, not run)

Likely errors:

1. **`src/theory/voice_counterpoint_instruments.cpp:291`**: the trumpet's lowest note is 54, its written pitch. The
   table is documented as sounding range, and this trumpet sounds two semitones lower, at 52. The clarinet on line 290
   does use the sounding pitch. Notes 52 and 53 would be reported out of range. Case IN01.
2. **`src/analysis/metric_voice_findings.cpp:76-82`** (same formula in `metric_voice.cpp`): voices are paired by pitch
   order, so two parts that cross in contrary motion are reported as parallel fifths. An existing test already records
   this for the rate (`tests/analysis/research_metrics_check.cpp:349`). Case MV02.
3. **`src/analysis/metric_voice_findings.cpp:191-193` and `:203`**: a repeated leading tone or seventh counts as
   unresolved, the leading tone is judged over any chord, and key changes are ignored. Cases MV09, MV10, MV11, MV13.
4. **`src/theory/checkers_harmony.cpp:207`**: a half-diminished leading-tone chord to I gives no cadence.
   `section_cadence.cpp:82` calls the same music IAC, and `harmony.cpp:104` calls it authentic. The frozen table leaves
   the chord out, so this is a gap in the definitions, not a coding slip. Cases CA01, CA07, CA08.
5. **`src/theory/voice_counterpoint_instruments.cpp:233`**: in a key given as `minor`, the raised leading tone at the
   close is a hard error (`out-of-scale`). The standard minor-key close needs it. Case CP15.
6. **`src/theory/harmony.cpp:104`**: minor v to i counts as authentic, although `cad.type` says none. Case CA02.
7. **`src/theory/checkers_voice.cpp:500`**: version 2 does not follow amendment A2. This is the known pair of accepted
   mismatches in section 4. Case LT01.

Gaps or choices that should be stated to users:

8. First species has no rule for direct fifths and octaves, reports melodic sevenths and tritones only as soft remarks,
   and accepts a fifth at the end or below the cantus at the start. Cases CP05, CP07, CP08, CP11, CP12.
9. An octave shift of both voices is excused by `vl.parallel_fifths` but not by `parallel-perfect` or the metric reading.
   The metric reading also ignores rests. Cases CP06, MV03, MV04.
10. `metric.voice.spacing_wide` reports only the first wide gap of a chord. Case MV08.
11. `functionOf` returns tonic for text that is not a Roman numeral (`harmony.cpp:125`). Case FN05.
12. The chord labeller has no vi7, so a diatonic seventh chord on degree 6 is `unknown`. Case CL05.

## 7. What engineering would run

Use the usual developer-environment and token wrappers from the runbook.

**Existing tests**, to get a dated log for sections 2 and 4:

```
ctest --preset agent-ninja-release -R "^(core\.(r6_theory_|r6_key_|key_|mg_3712_)|oracle\.theory_|album\.cadence_across|analysis\.voice_pairs)" --timeout 900
```

This pattern was built from the test names and not tried. Also run the Qt tests in `tests/unit/test_theory.cpp`,
`test_metric_voice.cpp` and `test_mcp_melody.cpp`.

**Hand cases.** No existing program reads the TSV. It needs one new small check in `mg_core_tests` (for example
`core.theory_hand_cases`; engineering decides the name and whether it needs an MG id) that builds each input and calls:

| Rows | Function |
|---|---|
| CP | `theory::counterpointRules` (default options; CP12 with `above = 0`) |
| IC | `theory::isConsonant` |
| DP, LT | `theory::checkVoiceLeading` with `definitionsVersion = 2`; LT02 also with 1 |
| MV | `theory::checkVoiceLeadingMetric` |
| CA01 to CA06 | `theory::classifyCadence` |
| CA07 | `theory::checkCadences`, both modes |
| CA08 to CA10 | `analysis::sectionCadences` |
| FN | `theory::functionOf` |
| CL | `theory::labelSpan` |
| IN | `theory::checkInstrument` with `findInstrument(name)` |

The DP, LT and CA07 rows can also go through the reference:
`python -I scripts/experiments/theory_reference/theory_reference.py check NOTES.json --definitions 2`.
`studio theory check` uses version 1, so it cannot show the DP rows; `--details` uses version 2.

**How to count.** For each check, report cases run, false alarms, misses, and rows that match only the second answer.
Keep that last group apart; it is not an error. The code column is a prediction, not an expected value: if the run
differs from it, this reading was wrong.

**To close the false-alarm gap for checks 1 to 10**: score the product on passages that contain near misses, and require
the control that flags everything to fail. That is a new run and needs the lead's decision.

## 8. Not checked

- No run log was read for the CTest results, so "the test requires" does not mean "the test passed".
- The provenance of the planted ambiguous spans, and all of the MGL lint rules.
- The textbooks and papers themselves, and the instrument ranges against a published table.
- The remaining instrument rows (for example french horn, choir and strings) for the written or sounding pitch question.
