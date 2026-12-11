# b74: independent critique of the 13.R4 research input (b70)

Doc-only research agent, independent review lane, Thu 2026-12-10 (EST). Read cold. Nothing was built, run, sent,
spent, committed or edited except this new file. No holdout path was opened, listed or searched. Outcome-blind: no
`result`/`result_outcome` field, cells.jsonl `status`, role-result token, RC1 result file, analysis output or
rulings §55 was read.

**Input.** `docs/lab/research-review-audit/agents-1210b/b70-r4-research-input.md` at research/paper 375d33afd
(last b70 change 9af7b329b, 12:16:44 EST), 1,344 lines. "Line" below means a line of that assembled file. Code checks
use 3190b5597; steer checks use origin/round8/integ c75cc899b (`docs/lab/engineering/steer.md`).

**Name clash.** Part 1 §6 (line 188) gives lane L4 the output `b74-stats-funding-check.md`, and part 1 (line 189) gives
L5 `b75-limitations-listening.md`. `b75-study400-design-v3.md` already exists (9af7b329b), and this file is b74. The
lead should renumber the L4 and L5 outputs (see m3).

## Counts

| Severity | n |
|---|---:|
| Blocker | 2 |
| Major | 15 |
| Minor | 16 |
| **Total** | **33** |

Commit sample: 26 cited commits checked with `git cat-file -t`. All 26 are `commit`: c75cc899b, d76a827a2, eb3e521dd,
fed116b43, ec61b93f8, 66fc190a9, 5caaf871c, 77abdce13, 26a7b404f, 8e6d52316, 0bde4ae8d, d4f159ca3, 2203c322b,
c34ad0cd4, 9dd0556c9, 3190b5597, cddd8b152, c268946b9, 65bcd68d7, 812556feb, f26e7dc61, 1eb1ad657, c973e7c97,
05f1cd502, 974ff9f07, 010fd163d. File pins spot-checked as blobs: b47@eb3e521dd, b54@9dd0556c9, b46@d4f159ca3,
b29@fed116b43, X06@26a7b404f. Code facts spot-checked at 3190b5597, and all match:
- `kMaxRoleTools = 16` (role_tools.h:26).
- `kMaxStrictTools = 20` (toolloop.h:20).
- `maxIterations = 8` and `maxResultChars = 16000` (toolloop.h:52, 55).
- `richTools` is set only when `--rich-tools yes` (rv:2029), and `extraWindowTools` is added only `if (richTools)`
  (rv:2041-2044).

The code facts behind part 4's blocking claim are therefore correct.

---

## Blockers

**B1. Part 1 §6 lanes brief agents on the superseded three-arm b47 design (part 1 vs part 4 and the summary).**
Part 4 replaces b47 rev 2 (lines 688-693 and 1003-1012) with two arms, a binary Q1-Q10 endpoint and one equal ceiling.
Part 1 §6 still assigns the work to the old design:
- L3 (line 187): scope "Close b47 rev 2 to freeze-ready"; acceptance "P, P+, T arms match 13.R4 item 3".
- L4 (line 188): "Per-song costs (P 0.915, P+ 1.325, T 2.466, triple 4.706 mid)".
- L8 (line 192): red-teams "b47 @ eb3e521dd" only.

Line 201 says b47 is "superseded as the primary by part 4", but line 202 still names "arms P, P+, T" as the agreed
direction. Agents briefed from this table would close and red-team the wrong protocol.

Fixes:
- L3 scope: "Close b47 rev 2 to freeze-ready, except owner choices" -> "Turn part 4 §10 into the prospective amendment
  draft. Carry over the b47 sections part 4 §11 keeps (2.7, 3.2-3.4, 5.6-5.7, 7-9) unchanged."
- L3 acceptance: "P, P+, T arms match 13.R4 item 3" -> "two arms (T vs strong P+, part 4 §2, 19 matched rows); Q1-Q10
  each with a planted pass and fail fixture".
- L4 acceptance: "(P 0.915, P+ 1.325, T 2.466, triple 4.706 mid)" -> "(P+ 1.325, T 2.466, pair 3.791 mid; 0.6x and 2x
  rows) and the part 4 §9 power table recomputed by an independent script".
- L8 inputs: "b47 @ eb3e521dd; b54 @ 9dd0556c9 (to avoid repeats)" -> "part 4 of b70 @ 9af7b329b (primary target);
  b47 @ eb3e521dd and b54 @ 9dd0556c9 (to avoid repeats)".

**B2. The part 5 R19 dispositions and the summary counts were not revised to part 4 (part 5 vs part 4; summary item 5).**
Only R19-06 was revised (line 1083). The following rows still rest on b19/b47 as the governing design:

| Row (line) | What it says now | Why that is wrong after part 4 |
|---|---|---|
| R19-05 (1082) | "superseded" by b19/b47 | b19/b47 are themselves superseded |
| R19-07 (1084) | "b19 2.4-2.5 and b47 define Y and S2" | The rubric is now Q1-Q10 (part 4 §5) |
| R19-15 (1092) | "done: b19 2.1-2.2 and b47" | Part 4 §2 replaces per-arm caps C_a with 19 matched rows and one ceiling, so this is not done |
| R19-19 (1096) | "done: b19 2.8-2.9 ... b47 3.5" | Part 4 §11 replaces 3.5, and part 4 §9 is a new power table, so this is not done |
| R19-21 (1098) | "b47 §6 drafts the pilot and triggers" | Part 4 §11 replaces 6.2-6.3 |
| R19-28 (1105) | "moves from option 3 to v2" | v2 is replaced |
| R19-29 (1106) | "done" | b54 red-teamed b47, and no independent red team of part 4 exists |

Summary item 5 (line 29: "done 11"), the counts in §5.3 (line 1130) and part 1 Q6 inherit these errors.

Fixes:
- R19-07: "b19 2.4-2.5 and b47 define Y and S2" -> "part 4 §5 defines Q1-Q10; the planted pass and fail cases are owed".
- R19-15 and R19-19: "done" -> "extend RP (RP-190, revised 12-10, part 4 §2/§9)".
- R19-28: "moves from option 3 to v2" -> "moves to the part 4 design (two arms, Q1-Q10)".
- R19-29: "done" -> "extend RP (RP-190): b54 covered b47; an independent red team of part 4 is owed (L8)".
- Recount §5.3 and summary item 5, for example "extend RP 9; done 8".

## Majors

**M1. The listening packet id is given three different ways (summary item 7, part 7.3, part 5 R19-24).**
- Line 33: "a new Round 8 id on MG-1045 and MG-1102 (rulings §66-§67)".
- Lines 1181-1183: "The packet tool is PB-35 (b22)", with answer-key separation in MG-1089.
- Line 1101: "once the PB-35 packet tool exists".

The research/paper commit 531a64398 (a correction to rulings §67) and steer.md on round8/integ (H7 row) say that
MG-1140 is the listening packet, built on MG-1045 and the MG-294/MG-284 render path, and that MG-1102 is the lock and
edit-cost oracle, not rendering.

Fixes:
- Line 33: "a new Round 8 id on MG-1045 and MG-1102 (rulings §66-§67)" -> "MG-1140 (allocated), on MG-1045 and the
  MG-294/MG-284 render path (rulings §66, §67 as corrected at 531a64398)".
- Line 1181: "is PB-35 (b22)" -> "is MG-1140 (formerly PB-35, b22)".
- Line 1101: "PB-35" -> "MG-1140".

**M2. MG-1141 and MG-1142 appear in the summary but not in the crosswalk (summary item 3 vs part 3).**
Line 17 says the T02 silent fallback is "now MG-1141" and T24 is "now MG-1142". Part 3 still reads "PROPOSED (fold
into MG-1128 or new id)" for T02 (lines 598, 653-654, 658) and "fold into MG-1088" for T24 (lines 620, 648-649, 661).
Commit 375d33afd (b81) records research acceptance for both ids. It also notes that `daw_ableton_reports` has the same
vacuous-pass defect, which T24 does not mention.

Fixes:
- T02 col 7: "**GAP**, PROPOSED (fold into MG-1128 or new id)" -> "MG-1141 (allocated; research acceptance b81 @
  375d33afd)".
- T24 col 7: "**GAP**: the vacuous-pass fix (below), PROPOSED (fold into MG-1088)" -> "MG-1142 (allocated; exit 77
  skip, b81). Same defect in `daw_ableton_reports`."
- Lines 656-662: remove T02 and T24 from the "no owner" list.

**M3. MG-1133 and FS-D are conflated (part 4, part 1 Q3 and part 11 D2 vs part 3 and steer).**
- Line 862 ("Either FS-D/MG-1133 builds a new fixed-subset flag"), line 223 and line 1319 treat FS-D as MG-1133.
- Part 3 T07 (line 603) says MG-1133 is the "fixed subset per arm", and that FS-D (`metrics_catalog` off, P+) is
  **unallocated**.
- Steer 13.R4 H1 (c75cc899b) says MG-1133 is "FS-B study inputs: fixed tool subset, turn bound" plus brief and seed
  inputs.

Fix: "FS-D/MG-1133" -> "MG-1133 (FS-B: fixed tool subset, turn bound, brief inputs), plus the unallocated FS-D strict
removal of `metrics_catalog` and `evaluate_*`". Apply this at lines 223, 862 and 1319, and to summary item 4.

**M4. The silent role fallback (MG-1141) is missing as an RC1 limitation and from the reuse classes (parts 1 and 2).**
Part 3 says the following are code facts:
- A role reply truncated at max_tokens is refused (role.cpp:422).
- The specialist then "falls back to offline silently" (specialist_util.cpp:161-163).
- The song ends rc 0 (lines 651-654).

T02 counts truncated role answers in stage 2, R-3, R-4 and R-6 (line 598). These are the paid lines that part 2
classes A (prov.) (lines 447-453), and part 2 rule 3 requires a "defensible measure". However:
- Part 2's Limits column never names the fallback.
- Part 1 item 8 (line 164, b46's 30 items) does not add it.
- The summary has no limitations line at all.

A song can be partly written by the offline engine while it is counted as a model arm. A steering reviewer will look
for exactly this.

Fixes:
- Part 2 Limits column for RP-031 stage 2, R-3, R-4 and R-6: append "MG-1141: truncated roles fell back to offline
  silently (rc 0); per-song model-written share unknown until the b81 retroactive bound is applied; class stays
  provisional on it".
- Part 1 item 8: add "b46 + MG-1141 silent fallback (new item; b81 @ 375d33afd)".
- Summary item 2: add "Paid-line A (prov.) classes carry the MG-1141 silent-fallback limit."

**M5. Part 1 Q6 contradicts part 5 (line 240-244 vs §5.2-§5.3).**
Q6 lists these as "Ready now": 03, 07, 10, 16, 18, 21, 27, 29, 36. Part 5 classes them as follows:
- 03 is a duplicate; 18 and 29 are done.
- 16 and 21 are blocked on the owner.
- 27 is blocked on evidence.

Q6 also says "blocked on T6: ... 11, 17", but part 5 has 11 blocked on engineering and 17 as extend RP (live). Q6
omits 25 and 27 from the evidence-blocked list, and its owner-blocked list (24, 28, 39) differs from part 5's
(16, 21, 24, 30).

Fix: replace Q6 from "Ready now: 03, 07 ..." to the end of its owner list with "Per part 5 §5.3 (after B2 is
applied): live at 0 USD 06, 07, 10, 15, 17, 19, 28, 29, 32, 36; blocked on evidence 01, 02, 09, 25, 26, 27, 33; on
engineering 11; on the owner 16, 21, 24, 30."

**M6. The repair count differs from 13.R3's, and the difference is not stated (part 4 §2 row 7, §1; part 11 D3).**
Part 4 fixes repairs at 2 (lines 711 and 741), and part 3 T05 says "the product limit is one repair turn" (line 601).
13.R3 says "at most one repair" (steer c75cc899b lines 771 and 775). Part 11 D3 (line 1320) reports agreement and says
only that "the repair count is fixed before the pilot and is equal across arms", which hides a real disagreement.

Fix: in D3, "The repair count is fixed before the pilot and is equal across arms." -> "Open: 13.R3 says at most one
repair; part 4 §2 row 7 uses 2 (the b47 F16 value), while the product limit is 1 (part 3 T05). Research proposes
[1 or 2, with reason]. The pilot fixes it, equal across arms." Add a matching 13.R5 question.

**M7. Part 11 does not record the departure from 13.R4's own agreed direction.**
Part 11 compares only with 13.R3. Steer 13.R4 item 3 (c75cc899b line 952-953) says "do the MCP tools improve full MIDI
songs?" and "arms P, P+ and T (research v2, b19)". Part 4 drops arm P and says item 3 "must be reworded" (line 793).
No D-row or 13.R5 question carries either change.

Fix: add "D9 | 13.R4 item 3: arms P, P+, T; 'MCP tools' | Two arms (T vs strong P+); plain P only as a 0 USD local
side table; wording 'in-process song tools' | Open: 13.R4 item 3 is reworded in the amendment." Also add question 8:
"Do you accept dropping arm P and rewording 13.R4 item 3?"

**M8. Part 3 column 9 ("Next-study relevance") is keyed to the superseded b47.**
Line 576 defines the next study as "protocol 400-T v2 (b47, design b19)". Rows then cite replaced sections:
- T05 (line 601): "b54 B2 blocker on the primary Y". Y is no longer the primary.
- T01 and T03 (lines 597, 599): b47 2.2 and 2.3.
- T10 (line 606): "per-arm caps C_a". These are replaced by one equal ceiling.
- T12 and T15 (lines 608, 611): b47 4.5 guards.

Fix: line 576, "protocol 400-T v2 (b47, design b19)" -> "the part 4 design (two arms, Q1-Q10, one ceiling); b47
section numbers are cited only where part 4 §11 keeps them". Then re-key T05 ("Q1 ceiling stop and exhausted-repair
rule") and T10 ("one equal ceiling, part 4 §2 row 13").

**M9. The part 4 design has no independent red team, but 13.R5 is asked to accept it (part 4; part 11.2 Q1-Q4).**
b54 red-teamed b47. Part 4 is a new design: a new endpoint, a new oracle (Q1-Q10), new caps logic and a new power
table. It was written by one agent and accepted after a PM review (line 43). Nothing in b70 records an independent
review of it, and L8 is not pointed at it (B1).

Fix: summary item 4 gets "Part 4 has not yet had an independent red team (L8, owed before 13.R5 sign-off)."

**M10. The power simulation cannot be reproduced from the document (part 4 §9).**
Line 928-932 reports a `python -I` simulation (10,000 replicates per cell, seed 20261210) and a golden-row match.
No script path, commit or output hash is given, so the table cannot be rechecked. The spot recomputation of the
normal-approximation n values does match: 233, 102 and 56 pairs at D = 0.30.

Fix: line 928, "Simulation with `python -I` (standard library only)" -> "Simulation script `<path>` @ <commit>
(sha256 <...>), run with `python -I`". Alternatively, attach the script as an appendix and mark the table
"unverified until L4 recomputes it".

**M11. Many claims have no commit pins (parts 2, 3, 5, 7-11).**
Part 1 (lines 58-75) and part 4 (lines 680-686) pin their inputs. The other parts do not:
- Part 2 §0 (lines 272-288): only DEF is pinned. b33, b38, b46, b49, REG, REGTXT, s2, T1B, MLP and RRP are not.
- Part 3 §0 (lines 566-576): no commits for RUL, REG, b40, b46, b47, b54, b63, b6 or the S12 files.
- Part 5 sources (lines 1039-1046): no commits.
- Part 4 line 859: "`origin/chore/reserve-share-midi-quality`, line 2088 onwards" has no commit.

Fix: add a pin row per source, as in part 1 §0, for example "b40 @ 812556feb; b46 @ d4f159ca3; b47 @ eb3e521dd; b54
@ 9dd0556c9; RUL @ ec61b93f8; REG @ 77abdce13". Line 859: "`origin/chore/reserve-share-midi-quality`" ->
"`origin/chore/reserve-share-midi-quality` @ <sha>".

**M12. b70 does not say how it relates to the b75 v3 design (summary item 4; part 4).**
Commit 9af7b329b (4 minutes after the b70 revision) adds `b75-study400-design-v3.md` (owner choices V3-1..3,
engineering E1-E19) in the same commit that reassembled b70. b70 never names it, so a steering reader cannot tell
whether part 4 or v3 is research's position.

Fix: add after line 44: "b75 (design v3, 9af7b329b) turns part 4 into a design draft; where they differ, [b75 | part
4] governs."

**M13. One per-arm, per-effort count in a registered contrast is stated without a release citation (part 3 T11).**
Line 607 gives "R-4 C-low 11/30 plan refused (process classification, RUL §57 F2)". R-4 is a registered effort
contrast. Part 2 says per-effort plan refusals are "descriptive only (RUL §4)" (line 451), and the b70 header says no
RC1 outcome is stated. A plan-refused count per effort arm can feed that contrast's ITT reading. T02's per-line
truncation counts (line 598, "R-4: 27") carry the same risk on a smaller scale.

Fix: "R-4 C-low 11/30 plan refused (process classification, RUL §57 F2)" -> "R-4 plan refusals by effort: [slot]
(process classification exists, RUL §57 F2)". The alternative is to cite the ruling line that releases the per-arm
count.

**M14. The summary is hard for a non-specialist to read, and "T" carries at least seven meanings.**
The summary uses P+, Y, S2, F16, NE5', FS-D, W, XC-nn, C_a and "40/300/60" without defining them. "T" means:
- T1-T11, the topic files (line 1048);
- T1, T1b and T2, the post-RC1 lines (part 2 §4);
- T01-T26, the crosswalk topics;
- the tools arm T;
- T6, the verdict;
- T3, a tally step ("recorded PASS (T3)", line 448);
- T0 and T2 in "aisong" (line 921).

Fix: add a 10-line glossary after line 6, for example:
- "P+ = plan-only baseline allowed the same revisions";
- "T = arm with typed song tools";
- "40/300/60 = pilot / evaluation / protected contingency, USD";
- "T6 = research's written 'experiments done' verdict";
- "T1..T11 = target topic files; T01..T26 = crosswalk topics".

Also rename the topic files "F1..F11" or the crosswalk rows "X01..X26" in the next revision.

**M15. The summary has no line for limitations, negative results or not-run records.**
The summary has no line for limitations, negative results, not-run records or the spend gap. It should cover:
- E31 D (material deviation);
- E32 and E52 not_run;
- E43 and E63 sealed;
- M5a refused at dry run;
- T2 closed at 6 of 24 blocks;
- E15's 3 failed attempts;
- the 6.40 USD unreconciled residue;
- the MG-1141 fallback (M4).

These are in parts 1-3 but not on the page an owner reads.

Fix: add summary item 11: "Limitations and not-run: [the list above], each with its rulings number; b46 (30 items) +
MG-1141; nothing reported as a result."

## Minors

| # | Part, line | Finding | Fix (old -> new) |
|---|---|---|---|
| m1 | part 4, lines 790, 792, 921 | Cites "steer 13.4 H2", "steer 13.4 item 3", "steer 13.4 Q4"; steer.md has no §13.4, only 13.R4 (line 926 at c75cc899b) | "steer 13.4" -> "steer 13.R4" (three places) |
| m2 | summary line 34; part 1 line 66; part 2 line 281; part 3 line 568 | Rulings range differs by part: §1-§65, §1-§64, §1-§63. The summary cites §66-§67, which is outside every pinned range | State one range and commit for all parts: "RUL §1-§67 @ <sha> (§55 not read); part 2 read §1-§64, part 3 §1-§63" |
| m3 | part 1, lines 188-189 | Planned outputs b74 and b75 already exist under other names (this file; `b75-study400-design-v3.md`) | "b74-stats-funding-check.md" -> next free bNN; "b75-limitations-listening.md" -> next free bNN |
| m4 | part 1 §1.2, lines 128-147 | C10 is missing from the C1-C20 table (C9 then C11) | Add "C10 \| XC-10 snapshot \| ... \| ..." or a note "C10 merged into C11 (reason)" |
| m5 | summary lines 10-12; part 2 lines 368, 523 | E44 is "halted" in the summary and "running at 11:44" in part 2. Commit 74fb36f0c records an E44 owner approval at about 12:13 EST | Summary: "HALTED at 12:03:33 on E44" -> "halted at 12:03:33 on E44 (owner approval ~12:13 EST, 74fb36f0c; restart time pending)"; part 2 E44: "running at 11:44 (r2)" -> "halted 12:03:33 for lead review (OPLOG)" |
| m6 | part 2 rule 5 (line 322) vs §5 table and summary line 14 | "Provisional rows are listed, never counted", yet the table and summary give "50 provisional" | Rule 5: "never counted or turned into proportions" -> "counted only as a number awaiting T6, never as a share" |
| m7 | part 2 line 505 vs line 474 | "b40 counted ... over the same 61 rows", but M5a has b40 "-" and E32 line 3 is not classed, so b40 cannot cover 61 | "over the same 61 rows" -> "over the rows it held (M5a had no b40 class)" |
| m8 | part 2 line 326-327; line 397 | Rel is defined against "design v2, b19", and E02's Eng says "input for P vs P+" | "design v2, b19" -> "the part 4 design"; E02 Eng "plan-ablation design input for P vs P+" -> "plan-ablation design input (P vs P+ side table only)" |
| m9 | part 3 lines 634-635 | MG-1109/MG-1110 (scoped study, brief overlap audit) mapped to "T08, T17"; T08 is Claude + Qwen | "(OPP-24; T08, T17)" -> "(OPP-24; T17)" |
| m10 | part 4 line 681 vs part 5 line 1098 | b47 rev 2 "answers all 25 b54 findings", but R19-21 still needs "b54 B1, M1, M3 and M4 fixed first" | R19-21: "and b54 B1, M1, M3 and M4 fixed first" -> "and the part 4 funding rule (40/300/60) drafted" |
| m11 | part 4 §2 row 14 (line 748) vs §7 (line 886) | Critique rounds are fixed at 0, but §7 counts "repairs and critique"; the code default is 1 (rv:2031 at 3190b5597) | Row 14: "identical (0)" -> "identical (0; `--critique 0` set explicitly, the default is 1)" |
| m12 | part 4 §8, lines 918-921 | The pair price 3.79 USD is b47's window-route price. The new route (empty start, base facts inline, Q10 provenance, one ceiling) is not priced | Add: "b47 prices are from the reference-edit window route; the new route is unpriced until the 0 USD mock census and pilot" |
| m13 | part 8.1 line 1212 vs part 9.2 line 1274 | "total still under 39" vs "39 total, at the cap" vs the "under-40" target | "total still under 39" -> "total at most 39 (target: under 40)" |
| m14 | part 2 line 405 | E10 follow-up "(L29 group; MG-1129 unrelated)" is unclear | -> "(L29 group; not covered by MG-1129, which is the Newcombe fix)" |
| m15 | part 3 T24, line 620 | Only `daw_reaper_reports` is named; b81 (375d33afd) finds the same vacuous pass in `daw_ableton_reports` | col 5: "Vacuous PASS" -> "Vacuous PASS (`daw_reaper_reports`, `daw_ableton_reports`)" |
| m16 | part 1 line 201-202 | "13.R4 agreed direction (arms P, P+, T; ...)" is listed as a fact without noting that part 4 departs from it | append: "(research now proposes two arms, part 4; see part 11 D9)" |

## Checks that found nothing

- **"MCP" wording.** No sentence claims MCP tools, MCP transport or Claude Code over MCP. Part 4 §4 and part 11 D2 state
  the MG-1135 precondition correctly, and the steer text confirms MG-1135 is proposed and unallocated. The only "MCP"
  phrasing is the quoted 13.R4 item 3, which M7 asks to carry as an explicit disagreement.
- **Tested-Live claims.** None. T24 says no DAW claim (Live or REAPER) is established.
- **RC1 results.** No adherence value, estimate, interval or verdict is stated. The final A, B and C classes rest on
  process facts (part 2 lines 491-495). The only borderline item is M13.
- **Arithmetic.** These all check out:
  - Part 2 counts: 42 offline rows; 37 provisional = 7 A + 25 B + 5 C; 61 rows in total; 10 final = 1 A + 1 B + 2 C +
    6 D.
  - Part 1 offline count: 8 final + 1 E44 + 25 queued + 6 quiet = 40.
  - Part 5 total: 40.
  - Part 4 funding: 300 / 3.791 = 79 -> 70; at 0.6x, 131 -> 130; at 2x, 39 -> no-go.
  - Normal-approximation n at D = 0.30: 233, 102 and 56.
