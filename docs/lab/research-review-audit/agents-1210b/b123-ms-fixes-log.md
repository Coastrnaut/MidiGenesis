# b123: manuscript fixes from the b118 line review

Doc-only research agent, 2026-12-10, about 15:56-16:30 EST. Source: `agents-1210b/b118-ms-line-review.md` (8 major,
21 minor). Edited only `docs/lab/paper/manuscript.md` (CRLF kept: 1900 CR = 1900 LF after the edits) and
`docs/lab/paper/technical-report.md` (LF kept). Outcome-blind: no run output, result table, cells file or
MidiGenesis-out path opened; no result value added or inferred. Rulings read only §79-§99 by line range. Not committed.

Totals: 29 findings; applied 27, partial 2, not applied 0.

## Major

| # | Status | What was done |
|---|---|---|
| 1 | applied | Rulings pin 4227c8866 -> 5c8c3bcf6 (last commit of the rulings file; holds §1-§99), "re-pinned at each fill" |
| 2 | applied | "Summary of items 26-52" with two short sentences for items 51 and 52; Table 11 rows 51 and 52 (from main's deviations.md items 51-52); §8.3 item 19 -> "items 36-52 ...; items 32-35 were fixed before any paid call"; Slot D adds "deviation item 52" |
| 3 | applied | §4.5 item 41 and Table 11 row 41: owner moved the start forward on 2026-12-10 (PM session ~13:20 EST), cited to the `CLAUDE.md` amendment, not rulings §80; gates beside the paid runs, pause in quiet windows, never on the frozen binary folder; load cross-referenced to §8.3 item 4 |
| 4 | partial | §62 not read (out of scope). §8.3 item 23 and Slot G now split 12.57 = 4.20 + 6.40 + 1.97 and label the 1.97 USD "not explained in this text"; the §62 breakdown itself is not given |
| 5 | applied | §6.4 P lanes: never pooled with RC1 or each other, and never with any study above except P2's one labelled pooled sensitivity row with O (rulings §99) |
| 6 | applied | P1 cites §80-§87, §89-§92, §99 and deviation item 51; label from §90-§91; "cap up to 195 USD, or key 4's verified room less a margin if lower" (§89) |
| 7 | applied | §8.3 item 13: X8 replays answers recorded 2026-12-01/02 under the same Claude id string (and one Qwen build); change behind the id cannot be checked |
| 8 | applied | §3.5 locator -> `src/orchestration/melody_specialist.cpp:218-222` at f30c9b8d (fallback lambda, checked by `git show`); commentary fallback `specialist_util.cpp:162-164` |

## Minor

| # | Status | What was done |
|---|---|---|
| 9 | applied | §10.3 width 0.09-0.25 -> 0.10-0.26 (recomputed 0.104-0.257) |
| 10 | applied | "10 albums" -> "10 album pairs, about 450 USD" |
| 11 | applied | "807 distinct cached PDFs (868 files)" |
| 12 | applied | §10.2 item 4: "all metrics in the current registry (124; 110 in the unpinned inventory)" |
| 13 | applied | T6 defined in §6.1 before first use: the T6 closeout, research's final review step at which the slots are filled, not Table T6 |
| 14 | applied | DAW, GM, MOS, RP-031, REV-09, M3, R-1 to R-6 defined at first use; MDE and OD-R8-1 defined in the §6.1 glossary sentence (before their first use) |
| 15 | applied | Slot K forward pointer (Slot G now "Slot K only (Section 6.4)"); A5 "(the free engine-only pilot below)"; "T3 and T4 (defined below the table)" |
| 16 | partial | One statement added at the first path (l. 95): paths are relative to docs/lab unless they start with docs/, src/, scripts/ or tools/; `v2/` -> `paper/v2/`, `exp/` -> `paper/exp/`, bare `agents-1210b/` -> `research-review-audit/agents-1210b/`, `llm_song_plan.cpp` -> `src/orchestration/llm_song_plan.cpp`. Bare file names such as `candidate-studies.md`, `experiments.md` and `x8_run.py` left unchanged (not in the finding's list; their location needs a separate check) |
| 17 | applied | Slot D "not rerun a second time"; both placeholders -> "[T6: the one sentence fixed in rulings §79.]" (the sentence itself not copied: it states a run outcome) |
| 18 | applied | §8.3 item 15 made conditional: guard can refuse; status and reason from the result file (Slot H) |
| 19 | applied | §5.8: "30 development prompts (the same 30 tuning prompts named elsewhere in this report)"; P001-P030 label not added (not checked against the prompt file) |
| 20 | applied | §8.3 item 1: "run (or are set to run)"; P2 and P5 had not started when written (GO conditions, rulings §99) |
| 21 | applied | §8.3 item 2: P1 and P2 briefs from the isolated brief writer that saw no run output (§85-§86); item 29: "and the P-lane brief pools, written by agent sessions" |
| 22 | applied | §6.1 label list adds "not run / not estimable" |
| 23 | applied | RR passage kept in §6.4 and Table 11 row 45; Slot G now a cross-reference |
| 24 | applied | Re-scoping sentence shortened to "its primary is not yet decided (Section 10.3)" in the front matter, §1 and the open-question paragraph; full text kept in §10.3 and Section 9 item 24; §10 intro and §10.2 item 1 keep their distinct content |
| 25 | applied | "The 400 USD study is a draft" |
| 26 | applied | "23 corrections (20 distinct issues)" |
| 27 | applied | §8.2 item 16 now "amendments O4 and O8" |
| 28 | applied | TR Section 3 (l. 455): "at least 18 tests in the repository (13 recovery, archive and crash tests and 5 journal and checkpoint tests)" |
| 29 | applied | Front matter and §6.4 owner listening: "gated on the packet tool, Section 8.3 item 9" |
