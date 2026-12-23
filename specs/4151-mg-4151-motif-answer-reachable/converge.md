# Converge: MG-4151 (speckit-converge, 2026-12-22, by reading at 337b148677)

Outcome: two tasks appended (T010-T011, Phase 5). Checked 5 FR, 3 SC, the 6 acceptance scenarios (US1 AC1-2, US2 AC1-2,
US3 AC1-2), the plan's touch-points and constitution I-VII. Judged by reading; no script. Not yet built or run: the build
moved to a77's integration tree (integ/w1-batch-q-try).
G = src/generators/motif_develop.cpp, S = src/cli/studio/studio_motif.cpp, P = src/gui/develop_idea_panel.cpp,
K = tests/cli/studio/motif/mg4151_motif_answer_check.cpp, W = tests/gui/test_mg4151_motif_answer_window.cpp.

| Item | Met by (code) | Assertion read | Gap |
|------|---------------|----------------|-----|
| FR-001 | G:521-575 (`answerProposal`: answer, then `placeDevelopment` over the answer bars, a scoped proposal on the base token); S:50-51 (needs --base-revision unless --dry-run), S:71-86 (candidate saved, proposal staged event); registered S:117-127, src/cli/studio/studio_core.h:256, src/cli/studio/studio_commands.cpp:241 | K:196-200 exit 0, stored as a candidate, `proposals list` count 1, main head unchanged; K:192-194 dry run stores nothing | not run (T011) |
| FR-002 | G:568 (`relationReportText`), S:98 (`report`), S:69 (report warnings into the command's warnings) | K:201-207 relation real +5, 3 notes, report starts with the relation, first and third pair lines with `holds`, a `warning:` line outside C major; K:209 one warning "1 note out of the key" | not run |
| FR-003 | P:126 (button connected), P:219-240 (`answerMotif` builds the pending proposal, shows the report), P:357 (repropose), P:385 (disabled while a proposal waits) | W:142-149 pending, revision unchanged, no notes at bar 3 before Accept, report with the warning; Accept gives 65, 70, 76 from tick 1920 | not run |
| FR-004 | G:532 (overlap), G:536 (empty source bars), G:537 (locked part), G:543 (locked note), G:547 (region lock), G:550 (locked section); S:66 (`ws.service.locked`), S:23 (`studio.validation.motif`, "nothing was written"); P:235 ("No answer: ... Nothing was changed.") | K:215-217 empty bar refused naming bar 2, 0 proposals; K:219-223 locked note, region lock rl1 with its reason, locked part, 0 proposals each; K:227 overlap; W:153-157 locked note, W:158-164 empty bar | **partial**: the locked-section refusal (G:550, US3 AC2) has no test (T010) |
| FR-005 | P:82 and :95 (accessible names of the four spin boxes, the button and the report label) | W:168-171 every new control has a name and is reached with Tab | not run |
| SC-001 | as FR-001, FR-002 | K:199-200, K:209 | not run |
| SC-002 | as FR-003 | W:143-147 | not run |
| SC-003 | as FR-004 | K:217, K:223; W:155, W:162 | partial (T010) |
| US3 AC2 locked section | G:548-550 | none | **partial** (T010) |
| Constitution I | motif_develop.cpp is mg_core (Qt-free); the window code is in mg_gui | by reading | none |
| Constitution II, IV | no provider, no network; a proposal waits for approval, main unchanged until Accept | K:200, W:144 | none |

Planted faults (T009/T011): (a) `addMotifCommands` not called in studio_commands.cpp (K:196 fails, unknown command);
(b) the Answer motif button not connected (W:143 fails); (c) the lock checks G:537-550 left out (K:221 fails).
