# Analysis: MG-1399

## 2026-12-13

Checked again after the code was written.

Checklist: 6 of 6 items in title.md and 16 of 16 in requirements.md read against the spec; all are met, no tick
changed. CHK001 holds for the forms with quotes and for "title:"; the spec does not say what an empty pair of quotes
or an unclosed quote means, so the code must decide that sensibly.

Analysis: FR-001 T002, T003; FR-002 T001, T003; FR-003 T004; FR-004 T005; FR-005 T003, T008; SC-001 and SC-002 T006. 5
of 5 requirements have a task and every named file exists. To be looked at in the convergence: the contract promises
that four options win over the brief, and the test's task names only titles. 0 critical, 0 high, 0 medium, 1 low.

Converge: 5 requirements, 5 scenarios and 3 edge cases read in brief.cpp, ws_cli.cpp, the planner and the test. The
titles are right. The song behind them was not always the one described, four gaps, all closed: --preset together with
--brief threw away the tempo, key, metre and length of the brief; a jig or another genre with its own metre came out
in 4/4 unless the text named the metre; a tempo above 200 became 200 without a word; and the guide still told people
to pass --title. Known and left: only straight double quotes state a title, so a title in curly or single quotes is
read as ordinary words. Nothing was run; nobody has heard a song made from a brief with a preset.

Second correction after the lead's read (amendment 001, tasks T014 to T017). Tried by hand with the compiled program
against one built before the corrections: briefs at 220 and 30 BPM, a brief without details with the presets pop and
celtic_jig, a jig with the preset pop and a brief without a preset give the same project files byte for byte; the first two
now also say that the tempo was moved to the limit. A jig without a preset differs on purpose: 6/8 instead of 4/4. The
test was compiled, not run.

Read again on 2026-12-13 with the rule that each half of every MUST has a test of its own (all in
cli.compose.title_from_brief). Covered before: FR-001 both forms of a brief, FR-003 two long briefs with the same
beginning, FR-004 no composed song with the title of the study. Missing until today, now added: FR-002 that --title
wins over a stated title (only over a derived one was tested); FR-005 the reference study under its own name and with
its seven tracks when no option is given; and two edge cases, a record without text and the refusals that write
nothing. That the notes of the study are unchanged is not compared with a recorded hash in this test; the request for
it is the untouched default of the workflow (read in ws_cli.cpp). No fault in the code was found. The last case
composes the whole study and can take a minute. Written, not run.
