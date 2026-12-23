# Does the MGChart paper describe the program as it is?

RP-735, group R57. Plan written 2026-12-23 shortly before 02:00 EST, before the results. By reading only: no program was run and nothing was built.

## Short result

**56 statements checked, besides the two planted ones: 37 right, 2 right then (no longer on main), 8 wrong, 9 unclear.**

- **Wrong, against the program of the same evening:** the placement options (line 145), one lane per pattern (144), the "stricter checker" of
  CHART 3 (147), "rest-only patterns" (174) and "a trace for chart edits only" (181).
- **Wrong because time has passed:** MG-3620, MG-3682 and MG-3652 are finished (state pass in main's ledger), but the paper calls them in progress or
  allocated, and the abstract gives "17 of the 50" without its date.
- **The design rule "takes effect or is reported"** is stated as a design, not a guarantee, and that is fair. The program still has at least
  nine cases in which it says nothing. The paper names none of them (list below).

## Method (fixed before the results)

The method is that of `paper-code-statements.md`. `docs/lab/paper/mgchart-manuscript.md` names no source files, so its statements about the
program are listed by reading: abstract, Sections 1, 2, 3.2 to 3.5, 4.3, 4.4, 5, 7 and 9. Reader, checker, export and reports are read first.

- **Build.** The build that the text or its HTML comment names. If none is named, this is said, and the statement is checked at main 86b04d6225
  (the main of the paper's last change, 2026-12-23) and, for the reader, checker and export, at the two prototypes the paper names:
  997b3248ff (Section 3.2) and d94d66ce68 (Section 2.2).
- **Verdicts.** *Right*, *wrong*, *unclear*, as there. *Right then* means: right at the build it was written about, no longer right on main.
- **Planted check.** One true and one false made-up statement go through the same reading:
  P1 "the funk dialect has a lane TALK"; P2 "the reader refuses a chart whose metre changes from section to section".
  Result: P1 right (`src/mgl/chart_reader.cpp:74`); P2 wrong, a section takes `metre=` and METRE lines (`chart_reader.cpp:1284, 1291, 1310-1313`). Both as planted.
- The paper is not edited here. Proposals only. File lines are at main 86b04d6225 unless a build is given.

## Wrong, with a proposed text

| No. | Line | The paper says | The code shows | Proposed text |
|---|---|---|---|---|
| W1 | 144 | A pattern holds the notes of one lane | A KIT pattern writes to all drum lanes; ANVIL writes to METAL and IMPACT (`chart_reader.cpp:168-171`; `chart_expand.cpp:368-381`) | "A pattern holds the notes of one lane, or of the whole drum kit, for a span of bars" |
| W2 | 144-145 | Patterns are placed with options such as skip, late entry or swing, inside nested repeats | A placement takes up, vel, fade, from and skip, and the words over, loop and once (`chart_reader.cpp:1366-1370`). `swing=` and `late=` belong to the PAT line (`:975-981`); late is a small timing push, not a late entry. Nested repeats stand inside note rows (`chart_text.cpp:393`; used at `chart_reader.cpp:264, 1082, 1152`) | "it can be copied (`PAT b = a`), given its own swing or a small timing push, and placed with options such as skip, transpose or fade; note rows can hold nested repeats" |
| W3 | 147 | CHART 3 has a stricter checker | CHART 3 reads more, not less: leading +, funk letters in both dialects, bar:step (`chart_reader.cpp:432-443, 559-560, 1052`). It adds warnings for lines without effect (`:812, 1071`) and for an open CLEAR, but drops others (`chart_diagnose.cpp:162`). No version test that was read refuses a line that CHART 1 accepts | "explicit bar:step control addresses, with warnings for lines that have no effect (CHART 3)" |
| W4 | 173-174 | Diagnostics cover rest-only patterns; MG-3620 is in progress | The remark is about a loudness mark `@` on a melody line that has only rests, not about patterns (`chart_diagnose.cpp:293-300` at d94d66ce68). MG-3620 is pass, and `midi-export` prints these warnings at d94d66ce68 (`src/cli/main.cpp:2072-2076`) and on main | "The program warns about control lines outside their pattern or bar, loudness values that are not carried or stand on a line of rests, ramps past the end and ignored short marks (MG-3620)" |
| W5 | 180-181 | A trace from directive to notes when a chart is rendered does not exist; there is one for chart edits only | `midi-export --occurrences` (MG-3677) writes, for each exported note, the placement or TAKE line it came from (`src/mgl/occurrences.cpp:103-122, 164-190`). It is there at d94d66ce68 too (`main.cpp:2096-2121`). It does not cover bends, swells, mutes, or lines that produced nothing | "One is a trace for every directive. Today the program can write, for each exported note, the line that placed it (MG-3677), but nothing for control lines or for lines that produced no note" |
| W6 | 44-45 | The format documents do not define 17 of the 50 directive ids | True of 2026-12-17 and dated in 5.5, 5.6 and 7, but not here. `docs/mgl/chart.md` now has an entry for each of the 50, checked by the test `core.chart_reference` (`tests/core/test_chart_reference.cpp:334-342`) | "showed that, as of 2026-12-17, the format documents did not define 17 of the 50 directive ids" |
| W7 | 965, 989-992, 1062-1063 | The format reference is allocated and starts after the factory chain; the oracle waits for it | The reference is written: `docs/mgl/chart.md` (188cb65dcb, 2026-12-17 23:54); MG-3682 is pass | "A normative format reference now exists (`docs/mgl/chart.md`, MG-3682). The oracle has not yet been derived again from it" (the second sentence is research's to confirm) |
| W8 | 1092-1093 | A binding record is allocated (MG-3652) | `accept.py` writes the record `mg.binding/1` (`scripts/experiments/review/accept.py:1347-1361`); MG-3652 is pass | "A binding record now exists (MG-3652); the runs reported here were made without it" (the second half needs a look at the runs) |

## Unclear

| No. | Line | The paper says | Why it is unclear |
|---|---|---|---|
| U1 | 31, 84, 118, 179, 864, 1000 | The layer is designed to take effect or report | Fair as a design. As a description it is contradicted by the silent cases below. Proposal: after line 180 add "Known cases without a report include notes moved out of the MIDI range, two hits on one pitch at the same moment, and controls in pattern bars that are never placed" |
| U2 | 32 | "the legacy dialect it replaces" | A chart without a CHART line is still read as CHART 1 (`chart_reader.cpp:732`). Proposal: "its first dialect version, CHART 1" |
| U3 | 163-164 | The checker `mgchart-check` reports located diagnostics | That is the name of the rule set (`chart_check.h:22`); the command is `studio chart check`. Remarks about the whole song carry no line |
| U4 | 181-182 | The oracle does not exist yet | Section 5.4 (line 964) says it is built but not frozen. One of the two needs changing; the oracle is not in the product's source |
| U5 | 189-196, 378-382 | Parity figures, the refusal of 067, the eight held songs | Need a run. The paper marks them as pending |
| U6 | 212-213 | The registration script stepreg applies the guards | The script is not in the repository's `scripts/`; the program only names it as an import source (`src/workspace/title_memory.cpp:764`) |
| U7 | 228 | Other terms include motif and scale terms | The motif term appears to be the "recurrence" already listed under line; the other known terms are scale alignment and chromaticism |
| U8 | 633 | A record with mixed or unlisted hashes is reported as "unknown version" | No such text in `src` or `scripts` for acceptance records; it may be a rule for people |
| U9 | 979-982 | 17 undefined, 16 of them nowhere | Not counted again. The TAKE unit is partly given in `docs/cli/README.md:82, 103` at d94d66ce68 (section-local ticks at 480 per quarter, in the steps for `chart-write`) |

## Known cases in which the program says nothing (main 86b04d6225)

Found by reading `chart_expand.cpp`, `chart_smf.cpp`, `chart_reader.cpp` and `chart_diagnose.cpp`; none was shown by a run here. They all touch U1. S1 and S2 are
also results 3 and 2 of `song-faults-all.md`. In `false-success.md` the case that touches "reads back" (line 29) is `chart-import`,
which can say that nothing was lost although a track is missing (`chart_import.cpp:77`).

| No. | What happens without a remark | Where |
|---|---|---|
| S1 | Two hits on one pitch at almost the same tick: one is left out, and it can be the louder one | `chart_smf.cpp:91-93` |
| S2 | `mute KIT` also silences percussion lanes that the kit name covers | `chart_expand.cpp:461-481` |
| S3 | A note or a derived note moved outside 0..127 is left out | `chart_expand.cpp:353, 447` |
| S4 | SOUND lines write nothing unless `--sound-programs` is given; the warning exists in CHART 3 only | `chart_reader.cpp:812`; `src/cli/main.cpp:2795-2796` |
| S5 | A control line in a pattern bar that no placement plays | `chart_expand.cpp:342, 391`; the check looks at the pattern only |
| S6 | A bend of more than two half steps is cut to two | `chart_expand.cpp:194` |
| S7 | A LAYER is left out in a section where its lane already plays | `chart_expand.cpp:426, 430` |
| S8 | Text after END OF SONG is ignored | `chart_reader.cpp:515-518` |
| S9 | CHART 3 cuts a ramp at the end of its pattern | `chart_expand.cpp:395`; `chart_diagnose.cpp:162` |

`docs/mgl/chart.md` describes S3, S4 and S9 (lines 461, 430 and 725), so these are written down, but the person who sends the chart gets no message.

## All statements

| Line | Statement (short) | Build named | Verdict | Where |
|---|---|---|---|---|
| 28-29 | Checks, expands, exports MIDI, reads the result back | none | right | `main.cpp:2770-2935`; `src/orchestration/song_tools.cpp:711-735` (the readback for a model comes from the song in the workspace, not from the MIDI file) |
| 31 | Designed to report what it cannot play (six places) | none | unclear | U1 |
| 32 | The legacy dialect it replaces | none | unclear | U2 |
| 45 | 17 of the 50 ids undefined | none | wrong | W6 |
| 86, 883, 907 | Nothing reported the lines outside scope | 997b3248ff | right then | No such remark at 997b3248ff; since MG-3620 `chart.control.outside` warns (`chart_diagnose.cpp:145-156` at d94d66ce68). Proposal: add "today's checker warns about them" |
| 87 | No claim of no silent loss for the current dialect | none | right | Needed: W5 and the silent cases |
| 141 | Header, patterns, sections, control lines | none | right | `chart_reader.cpp:557-640` |
| 142 | TEMPO, METRE, KEY, SWING, SOUND; PART in industrial | none | right | `chart_reader.cpp:557-571`; SWING in industrial needs CHART 3 |
| 143 | 27 lanes in funk | none | right | `chart_reader.cpp:66-75` |
| 144 | A pattern holds one lane | none | wrong | W1 |
| 144 | Copy with `PAT b = a` | none | right | `chart_reader.cpp:946-965` |
| 144-145 | Placement options and nested repeats | none | wrong | W2 |
| 145-146 | Swells, bends, dips and controller changes | none | right | `chart_expand.cpp:390-397` |
| 146-147 | CHORDS in CHART 2, bar:step in CHART 3 | none | right | `chart_reader.cpp:630, 1052-1057` |
| 147 | A stricter checker in CHART 3 | none | wrong | W3 |
| 147-148 | TAKE overrides a lane in a section | none | right | `chart_expand.cpp:495-527` |
| 163 | Statements with line and byte spans | none | right | `include/midigenesis/mgl/chart.h`, type Span |
| 164 | The checker `mgchart-check` gives located diagnostics | none | unclear | U3 |
| 164-165 | First rule set mgchart-check/1 | 997b3248ff (in 3.2) | right then | `chart_check.h:19` there; main uses /3, /4 and /6 (`:22-25`) |
| 166 | The expander is a port of the harness builder | none | right | `chart_expand.cpp:1-4` |
| 167 | `midi-export` writes MIDI files | none | right | `main.cpp:2770-2935`; at 997b3248ff it took no chart yet |
| 168 | The decoder shares no code with the writer; canonical hash | none | right | `src/midi/smf_canon.cpp:1, 175` |
| 170 | `chart-extract` and `chart-write` | none | right | `chart_writer.h`; `chart_writer.cpp:1206, 1242` |
| 170-172 | Writer from note records; exact event delta | none | right | `chart_writer.cpp`; `edit_trace.cpp` |
| 173-174 | Rest-only patterns; in progress | none | wrong | W4 |
| 180-181 | Trace for edits only | none ("today") | wrong | W5 |
| 181-182 | The oracle does not exist | none | unclear | U4 |
| 189-196, 378-382 | Parity results | d94d66ce68 | unclear | U5 |
| 208 | Edits, export and `suggest` | none | right | `src/cli/suggest.cpp:516`; `main.cpp:138-147` at d94d66ce68 |
| 212 | stepreg applies the guards | none | unclear | U6 |
| 213 | accept.py gives the strict verdict, with receipts | none | right | `accept.py`, header text and `:817-829` |
| 226-228 | Weighted sum; four families | none | right | `src/analysis/analysis.cpp:710-754` |
| 228 | Motif and scale as other terms | none | unclear | U7 |
| 229, 572 | 13 units, nine known terms, five unknown | none | right | `analysis.cpp:338, 513, 532, 742, 754`; `chart_analysis.cpp:112` |
| 230 | Strict pass: above 90 and every guard | none | right | `accept.py:107` |
| 232-234 | v2 definition, hash 8b625170, never above O on two terms | none | right | `chart_analysis.cpp:270-376`; the hash was computed again from the text there |
| 318 | mgchart-check/1 through `check-corpus` | 997b3248ff | right | `src/cli/studio/studio_chart.cpp:201-225` there |
| 381 | A rule set judge-400 exists | none | right | `src/orchestration/factory_post.cpp:474-475` |
| 573-575 | Metre and syncopation at most 1.8; others at most 9.8; 1.9 needed | none | right | `analysis.cpp:409-422`; arithmetic |
| 577 | Other known terms than O is inconclusive | none | right | `accept.py`, header text |
| 602 | Newly silent notes block (decision 140) | none | right | `accept.py`, header text: refused or pending, never a pass |
| 603 | RG7: 7 semitones, median 7 | none | right | `accept.py:56-58` |
| 604 | HD1 blocks | none | right | `accept.py`, header text |
| 605 | E1: 0.2 against O; eight exempt | none | right | `accept.py:66-72, 109-113` |
| 631 | The rules are hashed | none | right | `accept.py:1382-1385` |
| 633 | "unknown version" | none | unclear | U8 |
| 873-875 | A control outside the emitted bars makes no event | none | right | `chart_expand.cpp:390-397` |
| 948-949 | Generator without a model; manifest without expected effects | none | right | `include/midigenesis/mgl/nollm.h`, forbidden keys |
| 950 | No shared code with reader or expander | none | right | The generator writes the text itself; only the runner in the same file calls the reader (`src/mgl/nollm.cpp:484`). The oracle's side was not read |
| 953-956 | Outcome hash before the export; 29 charts for take bounds | none | right | `src/mgl/nollm.cpp` and `nollm.h` |
| 960-961 | "no product report" | none | right | `nollm.h` |
| 965, 989, 1062 | The format reference is still to come | none (today) | wrong | W7 |
| 979 | 50 distinct ids | none | right | `src/mgl/nollm.cpp`, catalogue; also at d94d66ce68 |
| 979-982, 1002, 1101 | 17 undefined; the TAKE unit undefined | documents of 2026-12-17 | unclear | U9 |
| 1091 | Hashes left out module constants in older drops | none ("older drops") | right | Main now hashes them (`accept.py:1317, 1385`) |
| 1092 | Binding record allocated | none (today) | wrong | W8 |

## Statements that name no build

Section 2.1 whole; 2.2 except the parity paragraph; 2.3; 2.4; 4.3; the guards in 4.4; the roles in 5.4; and what the abstract and Section 1 say about the
layer. Builds are named in 2.2 (d94d66ce68) and 3.2 (997b3248ff); 5.5, 5.6 and 7 date the documents. One sentence at the start of
Section 2 would settle this: "Unless a build is named, this section describes main at COMMIT (DATE)."

## Not read or not checked

- Nothing was run, so the parity figures, the 067 refusal and all counts from data stay open.
- The silent cases were found by reading the source; none was confirmed with a chart.
- `stepreg`, the oracle and the harness builder are not in the product's source. `accept.py` was read only in its header text and at the lines cited.
- Not read in full: `chart_writer.cpp`, `chart_text.cpp`, `chart_parity.cpp`, `factory_judge.cpp`, the MCP chart tools and most tests.
- Not checked: whether two harmony checks disagree (line 1102), and who made V2 and from which tree (3.3, 3.5; not program statements).
- Sections 4.1, 4.2, 4.5 to 4.8, 6 and 8 were outside this group.

## Second reading and corrections (research lead, 2026-12-23, 02:05 EST)

I read the code for W1 to W8 and for S1, S3 and S5 to S8 again at main 86b04d6225. The eight statements are wrong as stated and were corrected in the paper without adding or
removing a line. Two proposals were changed:

- W7: the oracle **has** been derived again from the reference (its note of 2026-12-18, step 5b). It is not frozen. The paper now says both.
- W4: ramps past the end give a warning in CHART 1 and 2 only.

Of the unclear ones, U1 to U4 were made precise; the paper now names five silent cases where it states the design rule. U5 waits for the gated run. U6 to U9 stay open.
Batch Q (2545c2dbc6) does not change the four chart files, so the silent cases are there too. S1 is MG-4221 and S2 is MG-4222; S3, S5, S6, S7 and S8 went to
engineering as a new finding.
