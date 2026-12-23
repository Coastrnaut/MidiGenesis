# Failures and "cause not known": is it the program, the music, or our check?

2026-12-23 (EST), group R72. Exploratory, made after the results were known. No registered outcome, p value or paper text is
changed here. No provider, build or product program is used.

## 1. Method, fixed before the causes were looked for

**What is collected.** Every printed result in the three papers that is a failure, a missed criterion, a surprise, "not
known", "not estimable" or an outlier.

**Where the cause is sought.** Only in the folder of that run which the paper names, in the code at the recorded build
(3190b5597), and in the frozen entry text. A cause is one of four:

| Cause | Rule |
|---|---|
| program | the product does something that its own text or rule says it should not do |
| music | the songs or plans have the property, and the check reads it rightly |
| our check | the check, test set, script or rule would give this result for a right program too |
| open | the record does not settle it |

A result can have more than one cause; then each part is counted.

**How sure.** *Settled*: a script counts every case from the record and the count agrees with the printed one. *Read*: the code
explains it, and no case speaks against it, but not every case could be counted. *Open*: neither.

**Two planted statements** test the rule on E65, before anything else about E65 is concluded.

| Planted statement | Truth | Must come out as |
|---|---|---|
| "In E65 the 87 cells that pass lie in exactly five presets." | true (counted by an earlier review) | settled |
| "In E65 most cells fail because the tempo is wrong." | false (the earlier review says section count) | rejected by the count |

**Result of the planted statements.** The first came out settled (house 16, deep_house 19, breakbeat 11, baroque_fugue 22,
ambient_piano 19; sum 87). The second was rejected: tempo is wrong in 0 of 1,368 cells. The rule can tell the two apart.

## 2. Answer in brief

- **One printed "cause unknown" is now known, and it is our check (E49).** The four rejected sentences break a written rule of
  the language. The parser is right to refuse them, so "narrowed until the parser is fixed" asks for a repair that is not needed.
- **Two low results are the program.** E65: in 1,268 of 1,368 cells the program could not put the brief's sections into the genre
  plan, and it said so in a warning. E42: the brief reader finds a metre only when it is written in digits.
- **Four results of "no difference" or "failed" come from our test set or probe:** E17, E29, E10 and E46. They say nothing about
  the methods they were meant to compare.
- **E03's 60 dead zones** all come from two songs, the only two in 6/8.
- **E59 stands in direction, not in size.** On metrics that every item has, the chord pattern still beats most songs, but not all.
- **E49 on Linux:** the ruling ruled out line endings, and that check was wrong. Four of its 28 start files do differ. Not yet proven.
- No finding changes a registered outcome.

## 3. Table, most important first

"MS" is `docs/lab/paper/manuscript.md`, "TR" is `docs/lab/paper/technical-report.md`. Records are under
`rc1/offline/<entry>-r2/` in the private results repository. Code lines are at build 3190b5597. Scripts are in
`unexplained-failures/`; each is run with `python -I` and the run folder.

| # | Result | Printed at | Cause | Evidence | Does the sentence stand? | Proposed sentence for the same line |
|---|---|---|---|---|---|---|
| 1 | E49: 4 grammar sentences rejected by the parser | MS 1098, 1109, 161; TR 1535 | **our check**, settled | `e49_sentences.py` writes the sentences again: 308 of 308 calls agree in number of sentences and both coverage shares. Of 19,040 sentences of that arm exactly 4 set one parameter name twice in one `IN` block; they are in the 4 calls with a rejection. Refusing this is the written rule (`docs/mgl/grammar.md:232`, "each name once"; `src/mgl/parser.cpp:1157`). The machine-readable grammar says only "repeatable", so the test tool did not know | "Not met" stands. "Cause unknown" and "until the parser is fixed" do **not** | MS 1098: "their texts were written again on 2026-12-23: all four set one parameter twice, which the language forbids, so the parser is right and our machine-readable grammar lacks the rule". MS 1109: "until the grammar file states this rule and the test is run again under a new entry" |
| 2 | E65: adherence passed in 87 of 1,368 cells | MS 1101; TR 1546 | **program**, settled for sections; key part read | `e65_fields.py`: sections differ in 1,268 cells, key in 603, tempo in 0. In exactly those 1,268 the reply carries the warning that the sections were not restored, and in all 1,268 a track of the genre plan names a section that the brief does not have. In the other 100, 87 pass and 13 fail on key alone (`src/cli/studio_song.cpp:543-560`). For key, only the key line is replaced; chords and written themes stay (`:170-190`) | Yes, but it reads as a judgement on the music | "Adherence passed in only 87 of 1,368 cells, all in five of 57 presets: in 1,268 the program kept the sections of its genre plan and said so, because the plan's tracks name them; tempo was never wrong" |
| 3 | E42: metre 0.971, "agreement between two texts" | MS 1096; TR 1529 | **program**, settled | `e42_metre.py`: a metre other than 4/4 written in digits was read in 33 of 33 paraphrases, written in words ("three-four", "waltz time", "six-eight") in **0 of 57**. In 50 of the 57 the original is misread too, so the pair counts as agreement; the 7 printed failures are the pairs whose original has digits. The reader looks for digits only (`src/composer/brief.cpp:429`); unchanged on main (`:430`) | Yes; it hides that 50 agreements are on a wrong metre | add: "a metre written in words was never read: 57 of 57 such texts became 4/4, and 50 of them count as agreement because the original was misread as well" |
| 4 | E59: chord and arpeggio patterns above all 24 songs | MS 1155, 1158, 1185-1189, 1837; TR 1542 | **program** (the composite rewards repetition) and **our scoring**, settled | `e59_common.py`: all 240 recorded scores come out again. Songs were scored on two metrics that no control has, and both pull songs down. On the 7 metrics that all have: AUC chord 0.167 (printed 0.000), arpeggio 0.366 (0.000), random notes 0.982 (0.869). The median of motif recurrence, groove and role separation is 1.0 for both patterns and lower for songs | Direction and narrowing stand. "Above all 24 songs" holds for the registered score only. "Not computed" can be updated | MS 1155: "on the 7 metrics that every item has (computed 2026-12-23, exploratory) the AUC is 0.167, 0.366 and 0.982: both patterns still win more often than they lose" |
| 5 | E17: same value on all 24 songs | MS 1147, 1839, 60; TR 1519 | **our test set**, settled | `e17_same_files.py`: 110 of 120 pairs of files of the two arms are identical byte for byte; only main-05 and main-07 differ at all. In 17 of the 24 plans the lead is only a written theme. Seven name a melody engine, and only the two with `contour_wave` differ, so the choice under test hardly had an effect | Yes; "say little either way" is too kind: it says nothing | "**not met**: the arms wrote identical files in 110 of 120 pairs, because the lead is a written theme in 17 of the 24 plans" |
| 6 | E29: 0 of 24 briefs gave a difference | MS 1148, 1339; TR 1521 | **our test set**, settled | `e29_e10_no_difference.py`: in 0 of 1,440 runs did the score change after the first try. 18 briefs met every check at once. The other 6 failed only the key check, a fault of the plan, which arms that rewrite notes cannot repair | Yes | "0 of 24 briefs gave a difference: 18 met every check at the first try and 6 failed only the key check, which lies in the plan, so there was nothing for a repair to do" |
| 7 | E03: 60 dead zones in swing | MS 1141, 60; TR 1507, 1691 | **program** and **our probe**; place settled, reason read | All 60 lie in main-11 and main-12 (30 each: every step, every seed), the only 6/8 songs; the other 22 songs have none. Swing is measured on an added test track (`tools/evidence/entries/e03.cpp:75`). Swing moves only every second half-beat (`src/generators/rhythm_arrangement.cpp:54-70`), and in 6/8 the test track has no note there. No message is given | Yes; "undefined swing" on 2 songs and the 60 zones are one and the same thing, printed as two | "**not met**: swing had 60 dead zones (share 0.083), all in the two 6/8 songs, where the setting had no effect on our test track" |
| 8 | E46: benchmark stages failed | MS 1342, 1842; TR 1532 | **our test set**, settled | All 35 failed stages are the 16-track projects (`mgl.arr.too_many_tracks`); the product allows 15 melodic channels (`src/mgl/arrangement.cpp:75-80`). All cells with 1, 2, 4 and 8 tracks finished | Yes | "stages of the timing benchmark failed, all of them on 16-track projects, one more than the product allows, so no slope was fitted" |
| 9 | E10: only 3 songs with a difference | MS 1146, 1839; TR 1514 | **our check**, settled | Same script: both searches raised the composite in 69 of 72 cells, but the share of met checks changed in only 4 (random search: 0). Only 5 checks can be judged per song, and at the start 65 of 72 songs-and-seeds met all five. The guard flagged nothing in the guarded arm, so the two search arms are equal | Yes | add: "adherence rests on five checks per song, all met before the search in 65 of 72 cases" |
| 10 | E49 on Linux: 1,067 / 2,489 / 1,422 against 1,069 / 2,507 / 1,438, "no cause has been shown" | MS 2280; `rulings-2026-12-10.md:4397` | **our check** likely; **open** | `e49_line_ends.py`: 24 of the 28 start files have fixed bytes. The four under `tests/fixtures/round5` are stored with LF and have no rule, so Windows writes CR LF and Linux LF. The ruling says they are stored with CRLF; the stored files hold 0 CR. These four carry 237 parsed and 232 refused texts, enough for the 18 and 16 missing. A text search for CR in Git Bash wrongly reported 26 CR in 26 lines for me; the ruling's "19-26 lines each" looks like the same trap | "No cause has been shown" stands until the calls are compared; the ruling's first exclusion does not | after the check: "the difference lies in four start files whose line ends differ between the systems" |
| 11 | E44: analysis hit the 900 s limit, twice | MS 1334, 1114; TR 1531 | **our script** likely, read | `e44_size.py`: 480 rows; 97 complete metrics and 9 with gaps give 909 pairs that take a slow way (a tree search and two sorts for each pair), repeated 10,000 times: over 4,000 million look-ups. No sign of a hang. Not timed | Yes | none until the step is timed |
| 12 | E41: 8 relations violated, 73 not checked | MS 1095, 1103; TR 1528 | **program** (metrics) and **our tool**; found before | `rp315-metric-stability-and-defect-trace.md` section 3. Of the 73, 44 are unchecked because our tool cannot reorder sections | Yes | none |
| 13 | E64: 39 metrics moved | MS 1100; TR 1545 | **program** (lost track roles in the file); found before | `e64-cause-check.md` | Yes, already in the text | none |
| 14 | E48: 377 of 709 own sentences called wrong | MS 1097 | **our check** (the checker); found before | `rp314-critique-support.md` | Yes, already in the text | none |
| 15 | E51: weak control passed | MS 1343, 1844 | **our script**; found before | wrong label word in the count | Yes, already in the text | none |

## 4. For engineering

1. Say "each name once" for `PARAM` in the machine-readable grammar, and let the test tool obey it (E49). The parser needs no change.
2. Read a metre in words ("three-four", "waltz", "six-eight"), or warn that none was read (E42). Another reader in the same
   program already knows "waltz" (`src/ai/ai.cpp:587`), so two parts of the program read one brief differently.
3. Map the sections of the brief onto the sections that the genre plan's tracks name, or fail; today a warning is all (E65).
   When the key is restored, move the plan's chords and written themes too.
4. Warn when swing has no effect in a metre (E03).
5. Give the four files under `tests/fixtures/round5` a fixed line ending.

## 5. One check for the research lead

E49 on Linux: compare the reply of each of the 28 byte-arm calls (213 to 240) in the Linux run folder with the Windows record. If
only the last four differ, row 10 is settled. I did not open that folder, because no paper names it.

## 6. Still open

- X8: 37 failed cells without a diagnostic; their error texts are lost (MS 810, 821).
- The part of E65's 603 key failures that comes from our key estimate, above all for church modes.
- E47: why planted register collisions gained nothing.
- E15, E32, E13, E14, E26, E31, E35, E52 and E56-E58: the printed causes were read, not checked against the record.
- MS 1769 (songs moved as far without score selection): the paper says "open"; not looked into.

## 7. What was not read

- `mgchart-manuscript.md` and `technical-report.md`: only lines found by a word search (fail, surprise, unknown, cause, not
  estimable, entry numbers). No failure of the chart paper was checked against its record.
- `manuscript.md`: the RC1 result tables in full, the rest by the same word search.
- The paid lines: failed cells of Slots C and G, and T1 to T3. X1 to X7: only what the paper says of them.
- Any Linux run folder; any folder that the papers do not name; the withheld estimate of E52; the two sealed entries.
- Listening: nothing here says how a song sounds.

## Second reading by the research lead (2026-12-23, 04:42 EST)

Counted again with the scripts of this page, or read in the records:

- **E49, four sentences:** the script writes the same four again; each sets one parameter twice. The language description forbids that ("each name once", `docs/mgl/grammar.md:232` at 3190b5597e). Right.
- **E42, metre in words:** 57 of 57 texts that ask for another metre than 4/4 in words were read as 4/4. In 50 of them the original was misread too, so they count as agreement. Right.
- **E65:** 1,268 cells kept the sections of the genre plan, all with `mgl.sem.unknown_reference`. Right.
- **E59:** 0.167, 0.366 and 0.982 on the 7 metrics that every item has. Right. It is a later, exploratory count.
- **E17, E29, E10:** 110 of 120 pairs identical; 18 songs met every check at once and 6 failed only the key check; 65 of 72 cases met every check before the search; 17 of the 24 plans name no melody engine for the lead. All counted again. Right.
- **E46:** 35 failed stages in each of the two records, all with 16 tracks. **E03:** 60 dead zones, 30 each in main-11 and main-12, the only two songs in 6/8. Right.

**Row 10, the Linux difference of E49.** Compared call by call (`unexplained-failures/e49_linux_calls.py`): of 336 calls, only 236 to 239 differ. These four start from `pop_bright_window_follow`, `pop_bright_window_transpose`,
`lofi_rain_study` and `pop_bright_window`; the other 24 of this arm start from the main songs, which Git leaves alone, and are equal.
**Ruling 257 (15 December) was wrong in one point:** it says that Git stores these four files with Windows line ends. Git stores them with Unix line ends (0 carriage returns) and writes Windows line ends on this computer (19 to 26 per file).
The likely cause is therefore the line ends. It is not proven: no record keeps the bytes that the Linux run read, and no run was repeated. The three values stay "not reproduced".

The paragraph "Consequences fixed before the runs" is unchanged: C01-R2 stays narrowed "until the parser is fixed", although the parser was right. What has to change is our machine-readable grammar.

## Added 2026-12-23, 05:42 EST: E51 compared only 5 of the 24 songs

Found while answering a question on MG-4118. Script: `mg4118/e51_songs.py`; run on the recorded lists and on build 5a4c65af3e.

- E51 has a second part: 24 songs with 3 seeds each, 72 versions. The program refused **57 of the 72**: 27 are in 3/4 or another metre than 4/4, and 30 have a voice with overlapping notes. 15 versions of 5 songs were read (main-03, 10, 16, 20, 22).
- The refusals stand in the run's own coverage list, but no paper named them. All three papers' lines on E51 now do. The registered outcome (not estimable) stays.
- **The same today.** The newest build refuses the same 57 lists, and 19 of 24 newly exported ones. So `theory export-notes` writes lists that `theory check --notes` of the same program does not read.
- The message is wrong too: "invalid or missing field: meter". The metre is there and right; the check of note lists reads 4/4 only (`checkers_voice.cpp:621-625`).
- Given the songs themselves (`--input`), the program reads 10 of 24. For the other 14 it says clearly that a voice is not a single line.

**For engineering:** the refusal names the real reason (only 4/4, or which voice overlaps), and `export-notes` says at once when the list cannot be checked. Test with a song in 3/4 and a song with chords in one track.
