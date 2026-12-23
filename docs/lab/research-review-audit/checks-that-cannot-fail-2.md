# Checks that cannot fail, part 2

2026-12-23 (EST), group R78. Exploratory. Continues `checks-that-cannot-fail.md`. Nothing here changes a frozen record, a registered
outcome or a claim grade.

## 1. Method, fixed before the records were opened

**Question.** The same as in part 1: could this "all passed" have failed?

**Which results.** (a) Chart paper: "MIDI is equal on 200 of 200" and "199 agree"; "0 of 1,032" for MG-3628; "0 of 97 hook occurrences".
(b) RP-342: "all 304 cells failed again when repeated offline". (c) The Linux comparison: 1,670 equal songs and 35 of 35 equal
offline results. (d) Sentences in the pages beside the papers that disagree with the four audit pages of today.

**Steps for (a) to (c).** (1) Find the script and the record by the exact path that the paper or its source page names. (2) Read what is
compared and what is left out. (3) Name the cases where the rule would break. (4) Count these cases in the stored files, where a short
script can. (5) Plant one fault in a copy and see whether the check catches it.

**Classes** are those of part 1: strong, narrow, cannot fail for case X, open. "Read", "run" and "inferred" are said for each statement.

**A planted fault counts as caught** only if the repeated check gives a different answer than without it. Each script also repeats the
printed number first. If it does not come out, the script is not used.

**Steps for (d).** List the pages beside the papers that make present statements (not dated logs, reviews of an earlier text, or frozen
records). Search them for each statement that the four audit pages found wrong. Give old text, new text on the same line, reason.

## 2. Answer

- **Two more complete passes could not have been anything else:** the repeat of the 304 failed cells (RP-342) and the three zeros of MG-3628.
- **Three are strong:** equal MIDI for the 200 funk songs, 0 of 97 hooks in the eight titles, and the Linux song files. Each was
  repeated here from the stored files, and a planted fault was caught.
- **Narrower than it reads:** the 328 plans of the Linux comparison name only 7 of the 292 engines.
- **"199 agree" shows little:** only that today's judge does not hold songs that were delivered.
- **One sentence of the chart paper is wrong:** "every step at or above 90 loses every hook occurrence". Six of 113 steps keep 2 of 12.
- **Two checks that the chart paper still lists as owed by research are done here:** the 182 industrial songs with another conductor track, and the hook count.
- No number of a result changes.

| Result as printed | Class | Case X, or limit | How known |
|---|---|---|---|
| RP-342: 304 of 304 failed again | cannot fail | any fault in the plan checker | run |
| MG-3628: 0 of 1,032 steps, 0 newly strict, 0 cleared | cannot fail | a clearing rule that takes a wrong receipt or rejects a right one | read |
| Chart paper: 199 and 193 agree | cannot fail for case X | a judge that no longer holds a bad song | read |
| Chart paper: MIDI equal 200 of 200 (and 17, 182) | strong for notes | the label "conductor only" does not tell a key from a tempo | run |
| Chart paper: 0 of 97 hooks | strong for the eight titles | the rule alone sees one place in one track | run |
| Linux: 1,670 songs equal | strong, narrow in cover | an engine outside the 7 whose result depends on the math library | run |
| Linux: 35 of 35 offline results equal | strong as a repeat of the calculation | a fault in the program itself: both systems compile the same source | run, read |

## 3. Findings, most important first

"Run" means counted here with a script in `checks-that-cannot-fail-2/`; its output stands beside it.

### G1. RP-342: "all 304 cells failed again when repeated offline" had to come out

- Printed: `technical-report.md`:188; also `rp342-replay-from-cause.md`:77 and 94, there with an interval of 98.8% to 100%.
- **Run** (`replay_model.py`): ten lines that copy only the loop, *without any plan checker*, end all 304 cells with the recorded error.
- Why. In 268 cells the saved answers already fill the request limit, and the repeat sends the same answers. In the other 36 the last
  saved answer is the error itself. Nothing is left to be decided.
- **Planted:** a checker that accepts every plan, and one that refuses every plan. Both give 304 of 304 again.
- It could still have failed if the repeat had lost an answer or counted requests wrongly. That is all it tests.
- **The real test is on the same page:** 494 of 494 good endings were accepted again and 112 of 115 refusals refused again (the three others
  come from MG-3712). There the two planted checkers score 494 and 115 of 609.
- The findings that use the repeat (28 of 222 cured, no draft accepted in 148) do not rest on the 304 and are not touched.

**Class: cannot fail** for the checker. Fault that would have gone unnoticed: a checker that is too strict or too loose.

### G2. MG-3628: none of the three zeros could be anything but zero

- Printed: `mgchart-manuscript.md`:642, "0 of 1,032 steps; 0 newly strict; 0 cells cleared". **Read**, not run: `f-programme/mg3628-t014-side-by-side.md`.
- By its own rule FR-6 the sound decision never changes a verdict. So "0 steps" and "0 newly strict" follow from the rule.
- 1,024 of the steps need no receipt. The other 8 have 370 cells that ask for one, but no receipt exists for any of these eight titles.
  With no receipt, no cell can be cleared.
- The paper says this about MG-3676, two lines further down, but not about MG-3628.

**Class: cannot fail.** To test it, one right receipt must clear its cell, and one with a wrong hash must not.

### G3. Hooks: 0 of 97 stands, but the sentence about all steps above 90 does not

- Printed: `mgchart-manuscript.md`:95, 677, 739 and 1271.
- **Run** (`hooks.py`, with an own MIDI reader): 0 of 97 at the old place. The same melody also stands nowhere else in the lead
  (0 of 97). Three stand in another track; the originals had four there. Of the single hook notes, 60 of 432 are unchanged.
- The original against itself keeps 97 of 97, and 4 of the 75 registered steps of the eight titles keep all hooks. So the rule can say "kept".
- **Planted:** one hook put back is counted. A hook moved by one beat, or given to another instrument, counts as lost by the rule; the wider count finds both.
- **The wrong sentence** (739): "Every step at or above 90 so far loses every hook occurrence". In today's list 113 registered steps have
  90 or more: 102 keep none, **6 keep 2 of 12** (060-s001 to s005 and 161-s012), and 5 belong to titles without a mapped hook.
- The crossings that the paper counts keep none, or have no hook in the map. No crossing is a counterexample.

**Class: strong** for the eight titles, with the wider count. The rule alone is narrow, and six titles have no hook in the map.

### G4. "MIDI is equal on 200 of 200": right, and the owed check is done

- Printed: `mgchart-manuscript.md`:192-199 and 1255.
- **Run** (`parity.py`): the same three groups: funk 200, industrial 17 and 182, and 067 not built. No file is equal byte for byte: the
  delivered ones name the model in a text, the rebuilt ones say "MG Chart". The paper says "apart from the credit text".
- **New: what differs in the 182.** Only the key signature, and text. The tempo marks give the same time in seconds for every note.
- 067: the chart is refused with 8 errors; the first is a bar of 24 steps where whole bars of 16 are needed. There is no file to compare.
- **Planted:** one changed pitch is caught. A tempo cut in half is still called "conductor only", so the label alone could not say what the
  paper needs. A wrong credit text is not noticed, by design.
- The hard cases are in the set: tempo changes in 100 funk and 121 industrial songs, pitch bends, controllers, metre changes.

**Class: strong** for the notes.

### G5. "199 agree" and "193 agree" say only that the judge does not hold

- Printed: `mgchart-manuscript.md`:192-193. **Read:** all 400 songs are recorded as "delivered"; none as "held". So "agrees" means "today's
  judge does not hold it". A judge that never holds a song would score 200 and 200.
- The 8 songs that are held show that the judge can hold. They do not show that it holds what it should.

**Class: cannot fail** for a judge that lets a bad song pass. A set with songs that were held, and their reasons, would test it.

### G6. Linux: 1,670 equal songs, from seven engines

- Printed: `manuscript.md`:1639, 2271 and, with the counts, the reproduction text around it.
- **Run** (`linux.py`): 1,670 of 1,670 have the same hash, newly computed. **Read:** the Linux build wrote its files into a new folder, so no file is compared with itself.
- **Planted:** one changed bit makes a song unequal.
- **Run:** 1,640 of the songs come from 328 plans at five seeds each, the other 30 from the offline arm. There are 1,662 different files, so
  the set is not a few songs repeated. One plan gives the same file at all five seeds.
- **Run:** the 328 plans name 7 of the 292 engines: `bass_octave`, `drums_rock`, `comp_block`, `pad_voice_led`, `arp_up`, `contour_wave`, `contour_arch`.
  By reading, `contour_wave` uses a sine; no other math-library call was found for the seven by a word search.
- The entries that were run again add engines (E01 names 42).

**Class: strong** for these files, narrow in cover. The paper names math-library functions as the risk; this set touches them in one engine.

### G7. Linux: 35 of 35 offline results

- Printed: `manuscript.md`:2273. **Run:** 35 of 35 are equal, 40,903 values, after 13 fields that the runner adds (times, paths, host) are taken off
  and the keys are sorted. "Byte-identical" is true of that reduced text, not of the files as stored.
- Ten of the 35 have no estimate. **Read:** the step calculates again from the stored calls; the run-again entries are another list.

**Class: strong** as a repeat of the calculation. It cannot show a fault in the calculation itself, because both systems compile the same source.

## 4. Proposed sentences for the papers

Each replaces text inside one line. The old text stands once in its line (checked by `proposals_check.py`).

- **docs/lab/paper/mgchart-manuscript.md:739** *wrong* (G3).
  - now: "Every step at or above 90 so far loses every hook occurrence, as Music reports; research has not yet"
  - proposed: "Of the 113 steps registered at or above 90 (read 2026-12-23), 102 keep no mapped hook occurrence, 6 keep 2 of 12 (five of 060, one of 161) and 5 have no mapped hook; research"
- **docs/lab/paper/mgchart-manuscript.md:740** *same sentence* (G3).
  - now: "re-derived that from the hook maps."
  - proposed: "counted this from the MIDI files with Music's hook maps."
- **docs/lab/paper/technical-report.md:188** *true, but had to be so* (G1).
  - now: "All 304 cells with saved answers failed again when repeated offline."
  - proposed: "All 304 cells with saved answers failed again when repeated offline, as they had to, because the saved answers fill the limit or hold the error; the test of the repeat is that 606 of 609 other endings came out as recorded."
- **docs/lab/paper/mgchart-manuscript.md:642** *zeros by construction* (G2).
  - now: "0 of 1,032 steps; 0 newly strict; 0 cells cleared"
  - proposed: "0 of 1,032 steps; 0 newly strict; 0 cells cleared (none was possible: the rule never changes a verdict, and no receipt exists for the 8 pending titles)"
- **docs/lab/paper/mgchart-manuscript.md:192** *reads as more than it is* (G5).
  - now: "Funk: 199 agree and 1 differs (073, which today's judge holds)."
  - proposed: "Funk: 199 agree and 1 differs (073, which today's judge holds); all 400 songs were delivered ones, so \"agree\" means only that today's judge does not hold them."
- **docs/lab/paper/mgchart-manuscript.md:198** *no longer owed* (G4).
  - now: "Two steps are still owed: the same run on a gated build, and research's own event-level check of the 182"
  - proposed: "One step is still owed: the same run on a gated build. Research's own event-level check (2026-12-23) found only another key signature and text in the 182"
- **docs/lab/paper/mgchart-manuscript.md:199** *same sentence* (G4).
  - now: "conductor-only rows and the 067 refusal."
  - proposed: "conductor-only rows, with every note at the same time in seconds, and confirms the 067 refusal."
- **docs/lab/paper/mgchart-manuscript.md:1255** *no longer owed* (G4).
  - now: "research's event-level check owed"
  - proposed: "research's event-level check done 2026-12-23 (the 182 differ in key signature and text only)"
- **docs/lab/paper/mgchart-manuscript.md:678** *no longer true* (G3).
  - now: "and research has not recomputed it."
  - proposed: "and research counted it again from the MIDI files on 2026-12-23 (0 of 97; the melody stands nowhere else in the lead)."
- **docs/lab/paper/mgchart-manuscript.md:1271** *no longer true* (G3).
  - now: "Music's figure, checked by Codex"
  - proposed: "Music's figure, checked by Codex and by research (2026-12-23)"
- **docs/lab/paper/manuscript.md:1639** *narrower than it reads* (G6).
  - now: "(Linux build, 1,670 songs identical; reproducibility statement)"
  - proposed: "(Linux build, 1,670 songs identical, whose 328 plans name 7 of the 292 engines; reproducibility statement)"
- **docs/lab/paper/manuscript.md:2273** *exact meaning* (G7).
  - now: "35 of 35 results are byte-identical,"
  - proposed: "35 of 35 results are byte-identical once the runner's own fields (times, paths, host) are taken off,"

## 5. Pages beside the papers that disagree with the four audit pages

There is no separate file named "supplement". Read for this part: the argument nodes, `README.md` (the closeout), `experiments.md`, `assertionoutline.md`,
`candidate-studies.md`, `counterarguments.md`, the pages in `v2/` and the pages in `research-review-audit/` that restate results. `docs/lab/paper/handoff.md` only
points to another page. `rp-loop-handoff.md` and `rev10-round8-handoff.md`: no disagreement found.

**Wrong or out of date**

- **docs/lab/paper/argument-nodes/C12.md:10** *wrong for one path*; `tool-faults-against-papers.md` W2.
  - now: "never auto-resends uncertain calls (R3;"
  - proposed: "never auto-resends uncertain calls, except that Generate > Compose asked a local model a second time until MG-2570 (R3;"
- **docs/lab/paper/assertionoutline.md:635** *wrong for one path*; W2. The page is generated: change `evidence/literature/C12.json`, line 1090, the same way.
  - now: "leaving any resend to the user prevents automatic resends by the application;"
  - proposed: "leaving any resend to the user prevents automatic resends by the application (at the pin Generate > Compose breaks this rule: it asks a local model a second time after any failed call);"
- **docs/lab/paper/argument-nodes/C20.md:12** *wrong*; W1.
  - now: "LLM calls recorded as hashes and results, text"
  - proposed: "LLM calls recorded in the AI song flow as brief, hashes, plan and tool-use answers; the full request"
- **docs/lab/paper/argument-nodes/C20.md:13** *same sentence*; W1.
  - now: "only with opt-in transcripts."
  - proposed: "is not kept."
- **docs/lab/paper/argument-nodes/C10.md:3** *too broad*; W1. Answers of roles that use tools are kept in full in the song.
  - now: "no retained transcripts by default)"
  - proposed: "the full request is not retained; role answers from tool use stay in the song)"
- **docs/lab/paper/README.md:170** *out of date*; `unexplained-failures.md`, second reading, row 10.
  - now: "three counts of E49's bytes arm (cause not shown, no rerun)"
  - proposed: "three counts of E49's bytes arm (they differ only in the 4 calls that start from files whose line ends differ between the systems; likely the cause, no rerun)"
- **docs/lab/paper/experiments.md:710** *wrong*; `checks-that-cannot-fail.md` F1. The used preset comes from a second call of the planner, not from the song.
  - now: "It reads the preset from each realisation record;"
  - proposed: "It reads the preset that the program reports, and the program sets its notice by the same comparison, so the count of silent fallbacks could not differ from 0;"
- **docs/lab/paper/candidate-studies.md:435** *now known*; `unexplained-failures.md` row 6.
  - now: "the follow-up to E29, whose seed-independent ties may leave its registered contrast"
  - proposed: "the follow-up to E29, whose 24 ties (18 briefs met every check at once, 6 failed only the key check) left its registered contrast"
- **docs/lab/research-review-audit/mgchart-paper-numbers.md:99** *no longer true* (G3).
  - now: "was compared with the hook map's own result, not derived again from the MIDI."
  - proposed: "was compared with the hook map's own result; derived again from the MIDI later (`checks-that-cannot-fail-2.md`, G3)."
- **docs/lab/research-review-audit/rp342-replay-from-cause.md:77** *true, but had to be so* (G1).
  - now: "Every recorded failure can be repeated offline."
  - proposed: "Every recorded failure can be repeated offline, which says nothing about the checker (`checks-that-cannot-fail-2.md`, G1)."
- **docs/lab/research-review-audit/rp342-replay-from-cause.md:94** *the interval has no meaning when the count cannot differ* (G1).
  - now: "R: 304 of 304 (98.8% to 100%)."
  - proposed: "R: 304 of 304; this had to be so."

**Not wrong, but a known limit is missing** (Section 5.3 of `experiments.md` was written before the runs; the additions are later knowledge and should be dated so)

- **docs/lab/paper/experiments.md:683** `unexplained-failures.md` row 5.
  - now: "and only the melody engine is active."
  - proposed: "and only the melody engine is varied (known since 2026-12-23: 17 of the 24 plans name no melody engine for the lead)."
- **docs/lab/paper/experiments.md:688** F3.
  - now: "it is a property check, not a model result."
  - proposed: "it is a property check, not a model result. In 60 of the 240 cases it could not have shown a failure (2026-12-23)."
- **docs/lab/paper/experiments.md:690** F5.
  - now: "seed repeats are not trials and the result is not a model result."
  - proposed: "seed repeats are not trials and the result is not a model result. The section case renames a locked section; it does not touch its notes (2026-12-23)."
- **docs/lab/paper/experiments.md:692** F2.
  - now: "Many sub-beat and section-reorder cells are undeclared and not tested."
  - proposed: "Many sub-beat and section-reorder cells are undeclared and not tested. 113 respelling cells compare a song with itself (2026-12-23)."
- **docs/lab/paper/experiments.md:693** F11 and `unexplained-failures.md` row 3.
  - now: "E42 measures the offline parser only."
  - proposed: "E42 measures the offline parser only. Its length and section count are always 20 bars and 4 sections, and it never reads a metre written in words (2026-12-23)."
- **docs/lab/research-review-audit/support-validity-review.md:38** F1.
  - now: "No silent genre change, as reported by the program itself;"
  - proposed: "No silent genre change, as reported by the program itself, in a count that could not differ from 0 (`checks-that-cannot-fail.md` F1);"

**Engine swaps** (`engine-swap-in-results.md`): no page beside the papers was found that rests on a swapped part. That page already covers `exp/x8-plan.md`:74.
"No engine-fallback line" in `exp/x8-results.md` is true and empty: that build has no fallback.

**Looked at and left:** `candidate-studies.md`:765 and 800 and the paid protocols in `v2/` ("never resent") speak of the validation tool, which does not use the
faulty path. `counterarguments.md`:255 speaks of the rule, not of what every path does. `record-trace.md`:69-70 repeats numbers, and these are unchanged.

## 6. Tests to add (for engineering)

1. Parity report: name the conductor events that differ. Planted: a halved tempo must not get the label of a key change.
2. Parity set: add songs that were held, with their reasons. Planted: a judge with one rule off must lose agreement.
3. MG-3628: one song with a right receipt (its cell clears) and one with a wrong hash (it does not).
4. Hook report: search the whole lead and the other tracks too. Planted: a hook moved by one beat, and one given to another track.
5. Two systems: a small plan set that names every engine once; without it 285 engines rest on the re-run entries or on nothing.

## 7. Not read, and faults of my own

- **Not read:** the 400 songs by ear; the C++ judge line by line; how the hook maps were made; the plan checker behind RP-342; the closed request logs; macOS.
- MG-3628 was not counted again. That the C++ port is independent of the Python builder is inferred from the paper and the credit text.
- The lists of engine functions rest on a word search.
- Side pages were searched by words for the known faults, not read from first to last. A sentence in other words can be missed.
- **My faults, corrected:** the first parity run compared the rebuilt funk songs with a version installed after the run, and all 200 came out different;
  the scripts now match by the hash of the chart. My first copy of the RP-342 loop gave 272 of 304, because answers that were cut off are stored in another way.

## Second reading by the research lead (2026-12-23, 05:14 EST)

- `hooks.py`, `replay_model.py` and `parity.py` were run again: the output is the same, line for line. G1, G3 and G4 are confirmed.
- All 29 sentences are applied, the one of the generated outline also in its source (`C12.json`). No number changed.
- G2, G5, G6 and G7 were read on this page, not counted again.
