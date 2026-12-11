# b84: fix log for b70 after the b74 critique

Doc-only research agent, Thu 2026-12-10 (EST). It applies `b74-b70-critique.md` to the five part files in `b70/` and
reassembles `b70-r4-research-input.md` (summary rewritten where b74 targets it; parts concatenated in order). Nothing
was built, run, sent, spent or committed. Outcome-blind: no `result`/`result_outcome`, cells.jsonl `status`, RC1 result
file or rulings §55 was read. Line endings are unchanged (LF).

Lead-research decisions applied: both blockers; MG-1140 as the listening packet (rulings §67 correction, 531a64398);
T02 -> MG-1141 and T24 -> MG-1142 including `governance.daw_ableton_reports` (b81, 375d33afd); MG-1133 = FS-B; the
MG-1141 silent fallback as an RC1 limitation (rulings §70, 6a715d265); T11's R-4 count kept with rulings §4; D9 (arm P)
and D10 (repairs) added; relation to b75 v3 stated; glossary; E44 not_run of record with the approved rerun at the E13
boundary (§69, §71); L4/L5 outputs renumbered to b88/b89 (coordinator correction: b85 and b86 are taken; v4 is
`b87-study400-design-v4.md`, the 13.R6 input `b85-r6-research-input.md`).

## Dispositions

| Id | Disposition | Where / note |
|---|---|---|
| B1 | fixed | Part 1 §6: L3 scope and acceptance re-pointed to part 4 §10 and b75 v3 (two arms T vs P+, 19 matched rows, Q1-Q10 planted fixtures); L4 costs P+/T/pair with 0.6x and 2x rows plus an independent power-table recompute; L8 targets part 4 and v3 (b82 pending); start order and §10 facts updated |
| B2 | fixed | Part 5: R19-05, 07, 21, 28 reasons revised to part 4; R19-15, 19, 29 moved from done to extend RP (RP-190). §5.3: extend 9, done 8 (total 40). Summary item 5 and part 1 Q6 follow |
| M1 | fixed | MG-1140 in summary item 7, part 5 §7.3 (also "the listening tool's MG id" -> MG-1140), §7.4 and R19-24 |
| M2 | fixed | Part 3 T02 col 7 -> MG-1141, T24 col 7 -> MG-1142 incl. `daw_ableton_reports`; "Fact" notes and the no-owner list updated |
| M3 | fixed | "MG-1133 (FS-B ...) plus the unallocated FS-D" in part 1 Q3, part 4 §6.3, part 5 D2; summary item 4 and glossary |
| M4 | fixed | Part 2 Limits for RP-031 stage 2, R-3, R-4, R-6, plus a §3 paragraph on §70's full scope; part 1 item 8; summary items 2 and 11 |
| M5 | fixed | Part 1 Q6 replaced from part 5 §5.3; 06 noted as waiting in part on the lead's part 4 §6.4 items |
| M6 | fixed in part | D3 now points to a new D10 stating both counts (13.R3 at most one; part 4 and v3 use 2; product 1; harness 0..4) and 13.R5 question 9; part 4 §2 row 7 annotated. Not done: "Research proposes [1 or 2, with reason]"; the lead's decision was to state both with no hidden agreement, so no research value is asserted |
| M7 | fixed | D9 row and 13.R5 question 8; m16 note in part 1 §10 |
| M8 | fixed | Part 3 "next study" and column 9 rule redefined to part 4; T05 and T10 re-keyed as b74 gives; T01, T02, T03, T07, T08, T09, T12, T13, T14, T15, T16, T19 and T23 also re-keyed from replaced b47 sections to part 4 |
| M9 | fixed | Summary item 4; part 4 b75 relation paragraph; R19-29 |
| M10 | fixed (alternative) | Part 4 §9 marks the table unverified until L4 (b88) recomputes it with a stated script path, commit and sha256; the script itself is not available to this pass |
| M11 | fixed | Pins added to part 2 §0, part 3 §0 and part 5 sources (per-file last commit in the tree each part was written from); part 4 branch pinned @ 3df1337d6 (branch head at writing) |
| M12 | fixed | Summary "Relation to b75" and part 4 header paragraph |
| M13 | fixed in part | Kept "R-4 C-low 11/30 plan refused" per the lead's decision, now citing rulings §4 (rc 3 process count, ruled a descriptive per-effort rate, not a test). T02's per-line truncation counts kept as REG item 10 process counts |
| M14 | fixed in part | Glossary added to the summary. Renaming the topic files or crosswalk rows rejected for now: b74, b81, rulings §70 and part 3's notes cite T02/T24 by these ids, and renaming would break those references; reconsider at the next consolidation |
| M15 | fixed | Summary item 11 (limitations and not-run, each with its rulings number) |
| m1 | fixed | "steer 13.4" -> "steer 13.R4" in three places (part 4) |
| m2 | fixed | Summary states RUL §1-§71 @ 531a64398 (§55 not read) and each part's range; parts 2 and 3 carry their RUL commit |
| m3 | fixed | L4 -> b88, L5 -> b89 (not b85/b86, per the coordinator's correction); part 1 notes that b71, b72, b73 and b76 are also taken |
| m4 | fixed | C10 row added to part 1 §1.2 (from B49 C10, status per b80 B7) |
| m5 | fixed (superseded wording) | E44 is now a not_run of record (§69) with an approved analysis-only rerun at the E13 boundary (§71), in the summary, part 1 and part 2. Consequences: offline count 9 of 40 (b80); part 2 E44 is D (final) and a not-classed "E44 line 2" row is added, so part 2 counts become 62 rows, 11 final (A 1, B 1, C 2, D 7), 49 provisional, 2 not classed |
| m6 | fixed | Part 2 rule 5 and the §5 column heading |
| m7 | fixed | "over the rows it held (M5a and E44 line 2 have no b40 class)" |
| m8 | fixed | Part 2 Rel definition and E02 Eng; the O row's "v2 splits P, P+, T" also updated |
| m9 | fixed | "(OPP-24; T17)" |
| m10 | fixed | R19-21 reason |
| m11 | fixed | Part 4 §2 row 14 |
| m12 | fixed | Part 4 §8 unpriced-route sentence |
| m13 | fixed | Part 5 §8.1 |
| m14 | fixed | Part 2 E10 follow-up |
| m15 | fixed | Part 3 T24 cols 2, 5 and 7 |
| m16 | fixed | Part 1 §10 facts line |

## Counts

33 findings (2 blockers, 15 majors, 16 minors): **30 fixed**, **3 fixed in part** with the unapplied part stated and
reasoned (M6, M13, M14), **0 rejected outright**. The assembled file is 1,436 lines (was 1,344).
