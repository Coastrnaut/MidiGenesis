# b115: line-by-line internal review of `docs/lab/paper/technical-report.md`

Reviewer: doc-only research agent (internal, AI-assisted; not peer review). Date 2026-12-10. Input: the worktree's
`technical-report.md` (2,065 lines) at f01520f51, read in full. Compared with `manuscript.md` at the same commit.
Rules kept: outcome-blind (no RC1 run outputs, result tables, `cells.jsonl` or MidiGenesis-out opened; X1-X8 result
files of the earlier offline audit were also not opened, so their values are marked U unless an internal sum or a
committed non-result source checks them); rulings read only §97-§99; no holdout path opened or listed; no edits to
existing files; no commit.

Severity: **B** blocker (a wrong fact or a rule conflict that would mis-grade or mis-state), **M** major, **m** minor.
Verdicts per number: **V** verified against the cited source or an exact internal sum, **R** refuted, **U** not verified
(source not opened under the rules, literature not cached, or no source cited).

## 1. Counts

| Item | Count |
|---|---|
| Findings | 24 (B 3, M 11, m 10) |
| Number groups in Section 3 | 44 rows: V 34, R 4, U 6 (all other X1-X8 result values: U by rule, not counted) |
| Relative file links checked | 123 backticked paths: 94 resolve as written; 28 are bare code basenames at the pin or file names given in context (named in full nearby or run-output names; not broken); 1 broken (finding 15) |
| Manuscript consistency items | 8 checked: 5 consistent, 3 gaps (findings 4, 5, 6) |
| Stale "Round N" wording | 2 (findings 15, 22) |

## 2. Findings

1. **B. Section 7.2, inputs, M-2.** Quoted: "if E39 is not run, 'M-2 input: not available (E39 not run)', handled as
   for M-3". `v2/decision-rules.md:72-74` says "no label (E39 not run, incomplete or not covering this primary) counts
   as `mixed`", while M-3 gives "holds" (`:75-76`). Handling M-2 like M-3 would grade differently from the frozen rule.
   Replace the sentence after "(rulings §97)." with: "Where E39 has no curve for a primary, or E39 is not run, the row
   reads 'M-2 input: no label (<reason>)' and M-2 counts it as `mixed`, as `v2/decision-rules.md` M-2 states."
   (This also replaces "'M-2 input: pending <entry> record'", which the rule does not define once the record exists.)
2. **B. Section 7.2, inputs, M-3.** Quoted: "How a missing M-3 input enters the grade is taken from
   `v2/decision-rules.md` as written; if the rules do not cover it, the handling is a `v2/deviation-log.md` row". The
   rules do cover it: "or E26 is not run or incomplete for this entry, O-1 gives 'holds' (no link)"
   (`decision-rules.md:75-76`). Replace with: "M-3 applies as written: E26 is not run, so O-1 gives 'holds' (no link)
   for every entry (`v2/decision-rules.md` M-3). No deviation-log row is needed for it."
3. **B. Section 6.11, item 1 and Table T10 note.** Quoted: "Invalid plans were refused after one repair turn rather
   than passed on. ... compiler refusals occurred in two of the four MG-286 real arms (Claude direct 2, Qwen direct
   13)." R twice: the MG-286 harness allowed two repair turns (Table T15, `maxRepairs = 2`), and Table T14 shows only 9
   of the 46 failed cells ended on a compiler diagnostic (Claude direct 2; 7 across both Qwen arms, not split by arm);
   37 Qwen failures carry none. Replace with: "In P1a, two local-model plans were refused after the product's one repair
   turn, one with seven duplicate-name errors and one that ran out of MIDI channels. In the MG-286 real arms (harness
   with up to two repair turns), 9 of the 46 failed cells ended on a compiler diagnostic (Claude direct 2; 7 across the
   two Qwen arms, not split by arm); the other 37 Qwen failures carry no diagnostic (Table T14)."
4. **M. Section 7.2, last paragraph.** Quoted: "Later exploratory studies and the production and cost lanes (P1, P2,
   P3, P5) are described in manuscript Section 6.4; none is an RC1 entry." Missing the manuscript's pooling rule
   (manuscript lines 55, 1081; rulings §99(a)). Replace with: "... none is an RC1 entry, none is pooled with RC1, and
   none enters a grade here. P2 (protocol O's arms on new briefs) is reported apart from O and never pooled into O's
   primary, except one labelled pooled sensitivity row (rulings §99)."
5. **M. Section 7.2, verb rules.** No interval label rule. The manuscript (Section 6.4 lines 1053-1056; Section 8.3
   item 14) says paired intervals printed by the RC1 code are Newcombe method 8 whatever the output label. Add after
   "...rule RL-1).": "Paired intervals printed by the RC1 code are Newcombe's method 8 (plain phi), whatever label the
   output carries, and are written as method 8; a method-10 interval, where given, is a labelled recomputation beside
   it (manuscript Section 6.4). The X2 post hoc intervals of Sections 5.1 and 6.2 are true method 10
   (`exp/posthoc_genre.py:22-39`, corrected numerator), so their label stands." (V: the script subtracts n/2.)
6. **M. Section 7.2, inputs, `outcome`.** For E32 the manuscript has three lines (frozen record E32-r2; corrected-build
   re-analysis E32-r3-analysis, deviation item 46; a planned exploratory rerun) and says "E32's conclusion rests on line
   1" (manuscript lines 976-985). The TR says only "from the entry's result file". Add: "For E32 the outcome is line 1
   (the frozen record E32-r2); the E32-r3-analysis line is a disclosed deviation (item 46) and modifier M-4 applies;
   the planned rerun gives no grade input."
7. **M. Table T11, RQ18 row.** Quoted: "RC1 E31 ran them on the frozen build, but the shared-bible vs
   independent-songs contrast cannot be computed there". Stronger than the manuscript ("RC1 entry E31 could not estimate
   its registered contrasts on the frozen build", line 1584-1585) and states a run fact the empty slots do not yet
   carry. Replace with: "RC1 entry E31 registered them on the frozen build but could not estimate its registered
   contrasts there (no link command; arms B and C are equal by construction; rulings §42; manuscript Section 10.1)".
8. **M. Section 9.2, item 10.** Quoted: "Hosted model versions cannot be pinned by the platform." Contradicts Section
   2.4 ("the pinned snapshots on offer were not used"), Table T2 (optional pinned model on main) and manuscript Section
   8.3 item 6 (paid lines used one pinned id). Replace with: "Model versions were recorded, not pinned, at the pin:
   pinned snapshots were on offer but not used, and no check compared the requested with the served model (Section
   2.4)."
9. **M. Section 10, Fact audit.** Quoted: "Of these, 531 were verified, 30 were wrong and 5 could not be verified." R:
   531 + 30 + 5 = 566, not 586. The five slice files give verified 116 + 94 + 119 + 125 + 97 = 551, wrong 30,
   unverifiable 5, total 586 (`archive/review-wave2/fact-audit-{A..E}.json`). The same 531 is in `fact-fixes.md:4`.
   Replace "531" with "551" (and fix `fact-fixes.md:4` by a separate wording note; this review edits neither).
10. **M. Section 6.11 intro and after Table T10.** Quoted: "Total Claude spend was about 62.24 USD." The 62.24 is the
    harness's booked total before P1a, counting a dispatch without a result at its worst case (`docs/lab/p1/PLAN.md:3`:
    "62.241685 already counted by the harness"); the P1a Claude arm's 1.21 USD (Table T10) is outside it, yet the
    intro sentence follows a list of both sources. Replace both sentences with: "Claude spend booked by the harness over
    the earlier engineering runs was about 62.24 USD (worst case for dispatches without a result; not billed spend);
    the P1a Claude arm added 1.21 USD."
11. **M. Section 11, RC1 evidence build.** Quoted: "passed 2007 of 2007 Release and 921 of 921 core tests". The counts
    rest on the ledger alone; the gate logs are not in git (`paper/v2/reproduction-C.md:26-28`). Add: "(counts from the
    ledger entry; the gate logs are not committed, so they are not verifiable from commits; `v2/reproduction-C.md`)".
12. **M. Section 1.1, 1.3, 1.4, 1.5, 1.6: unmerged split text.** Six HTML comments say "overlaps the text above until the
    content merge" (lines 124, 168, 192, 226, 239, 273), and the merge was not done: "Tool calls" (line 105) and "Tool
    calls and edits" (line 134) repeat IteraSong, WeaveMuse, MusicAgent, DAWZY and SeraEdit; "Edits" (line 112) repeats
    SeraEdit; lines 66, 80-83, 91-93 and 218-219 still argue between "the pre-split Section 2.1" and "the pre-split
    Appendix D.1". Do the content merge: keep one paragraph per system, delete the comments and every "pre-split"
    attribution, and keep MusiChat (line 136-138) as a non-counted related work.
13. **M. Section 1.1, M6(GPT)3 ranking.** Quoted: "The two pre-split texts merged here rank M6(GPT)3 ... differently
    ... calls M6(GPT)3 the closest of the sixteen, with no qualifier." The report states a contradiction instead of a
    position. Replace lines 80-83 with: "M6(GPT)3 (Poćwiardowski et al. 2025) is the closest of the sixteen on the plan
    side; IteraSong is the closest on the tool side (below)."
14. **M. Section 11, reproduction.** Quoted: "E43 and E63 (holdout sealed), E26 (not run) and any other not-run entry
    are listed as not re-executed". E44 is not run of record (manuscript line 53, Section 8.3 item 27; E44-r2-analysis
    class D, final, rulings §87). Name it, in the TR and in manuscript line 1715 alike: "... E26 (not run), E44 (not run
    of record; its E44-r2-analysis line is reported apart and not re-executed as a primary) and any other not-run
    entry ...".
15. **m. Section 6.10, Method.** Quoted: "kept with the round-6 planning documents (`paper-code-mismatches.md`)". Bare
    name does not resolve and uses round wording. Replace with: "kept in `docs/lab/round6/paper-code-mismatches.md`".
16. **m. Section 6.10, Result.** Quoted: "Engineering has since fixed 20 of items 1-23 ... Items 8 and 13 are fixed in
    part. ... Items 16 and 17 need no code change ... Item 1 is stated rather than fixed". The partition closes at 23
    only if the 20 include items 8 and 13. Replace the first sentence with: "Engineering has since fixed 20 of items
    1-23 on the main branch (items 8 and 13 among them, in part), and items 24 and 25."
17. **m. Table T2, row "13, 15, 23 (rest)".** Quoted: "`analyze --all` reports all 118 catalogue metrics". V at
    c68c9b4d (`paper-code-mismatches.md:125`), but Sections 2.7 and 9.2 say 110 and manuscript limitation 16 says 124.
    Add: "(118 at that commit; 110 in the unpinned inventory, 124 in the current registry)".
18. **m. Table T10, MG-286 Claude tools row.** Quoted: "86" tool calls. Section 6.8 says the tool-call counts "cannot
    be re-verified" (deviation 23). Replace "86" with "86 (lost raw record; deviation 23)".
19. **m. Section 6.9, MG-287.** Quoted: "bootstrap agreement O1 0.55, O2 1.00 ... Only O4 gave a stable full ranking."
    O2's 1.00 reads as stable without a reason. Add: "(O2's 1.00 covers only the arms where O2 was known; O1 and O2
    were unknown for the MGL arms)" if that is the source's reason; otherwise state the reason from the MG-287 report.
    U: source not opened (result file).
20. **m. Section 9.5.** Quoted: "When they run, replay removes engine variance from those comparisons." Stronger than
    X1/X8 (one build, one machine). Replace with: "When they run, replay can remove engine variance from those
    comparisons on the same build and machine."
21. **m. Section 12.3.** Quoted: "C20 (recorded plans re-execute bitwise on two builds)". The census compared 181 plans
    directly and 2 through a re-encoder validated on all 183 (Section 6.8). Replace with: "C20 (recorded plans
    re-execute bitwise on two builds: 181 compared directly, 2 through a validated re-encoder)".
22. **m. Section 10, second wave.** Quoted: "(`archive/review-wave1/claim-strength.md`, Round 2)". After the Terminology
    note, "Round 2" reads as a planning round. Replace with: "(`archive/review-wave1/claim-strength.md`, section
    'Round 2', the second review wave)".
23. **m. Section 11.** Quoted: "Commands: `docs/lab/research-review-audit/trackA-commands.md` (in preparation)." The
    file exists as "research DRAFT rev 2 ... Not frozen" (its line 1-3). Replace "(in preparation)" with "(draft rev 2,
    not frozen)".
24. **m. Section 10, Citation health.** Quoted: "For the 302 works behind counted links". Section 10 later gives 317
    distinct works. Replace with: "For the 302 works then behind counted links (317 now; `paper/validation-report.md:7`)".

## 3. Number verdicts (selected; every number in the cited sections was read)

| Location | Number(s) | Source checked | V/R/U |
|---|---|---|---|
| 1 intro; T1 | 16 systems = 7 + 4 + 5; 16 rows; 7 with listening or ratings | internal | V |
| 1.1 | StruSpec 4,000; 81.03%; 15.98%; 23.17% vs 18.67% | `docs/lab/pdf/ding2026-engrxiv-struspec.pdf` | V |
| 1.3, 9.2 item 6 | SeraEdit 180/180, 20 controls, 3 of 20, 0 of 73, 34 of 110 | `pdf/zenodo-23117392-seraedit_softwarex.md` | V |
| 1.1-1.6 | other literature figures (MusicConstraintBench, IteraSong, RevGuard, MusiChat, Text2Score, Logic-LM, Atil, Ouyang, Rover, Pillai) | not cached in `docs/lab/pdf` | U |
| 2.1, T13 | 4,096; 64 KiB; 20 reasons; 300 bytes; 1 repair turn (`llm_song_plan.h:46-50`); 21 failure kinds (`provider.h:83-88`, 22 enumerators incl. None); 1,000,000 notes (`compiler.h:26-28`); default preset (`ai.cpp:361`); 480 PPQ (`score.h:115`) | `git show f30c9b8d:` | V |
| 2.1 | x8_run.py changed four times after 826ebb787 (1dd8a5a2c, d2ffc2471, 7dbbb02ed, 4fdf5fee3) | `git log` | V |
| 2.2 | 126 = 101 + 9 + 16 | internal | V |
| 2.4 | retry 500/502/503, 408 (`retry_policy.cpp:60-76`) | `git show f30c9b8d:` | V |
| 2.5 | 11 never-run roles named = 11 | internal | V |
| 2.7 | archive 0.05 RMS (`ranking.cpp:142-157`); impute 0.5 (`diversity_search.cpp:187`) | `git show f30c9b8d:` | V |
| 2.1, 2.3 | 1,059/468 tests; 292; 52; 66; 5; 108; 70 vs 69; 5 of 7 lead engines | not traced (2.3: `params/REPORT.md` has no "5 of 7" phrase found) | U |
| T2 intro | 22 rows; 21 item numbers; 7 rows without; 21 fixes | row count | V |
| 5.1, 6.2 | Newcombe method 10 in `posthoc_genre.py` | `exp/posthoc_genre.py:22-39` | V |
| 5.2 | 50 deviation entries; 22 - 3 = 19 experiment entries; items 38-40 content | `paper/deviations.md` | V |
| 5.3 | 336 + 144 + 616 = 1,096; 26.8 s / 1,096 = 25 ms | internal | V |
| 5.4 | plan commit 8e671c2c at 04:36 UTC 12-03 | `git log` | V |
| 5.4, 6.7 | 18 + 1 = 19 of 24; 19 x 10 = 190 of 240 | internal | V |
| 6.2 | 6/24 Wilson 0.12-0.45; 18 of 72; McNemar b 18 c 0 p 7.6e-6 | arithmetic | V |
| 6.2 note | `preregistration.json:10, 23-28`; `exp/stats.py:30`; `x12_analyze.py:53-73` | files | V |
| 6.4 | 56 + 24 = 80; 1 + 1 + 10 = 12 fault types | internal | V |
| 6.5 | 2,505/57,529 = 4.4%; 2,505 + 16 = 2,521; 22 + 1 = 23; 21/44 Wilson 0.34-0.62 | internal | V |
| 6.6 | 19/24 = 79%; 11 within = 13 moved | internal | V |
| 6.8, T14 | 229 = 56+55+59+59; 46 = 2+0+13+31; 37 + 9; 4+3+2; 183; 48/77/58 by arm; 176 = 54+55+42+25 and the eight measure-5 halves; 7 = 4 + 3; 187 inputs | internal sums | V |
| 6.8 | `fact-audit-D.json:877` (D-079 text) | file | V |
| 6.8 | `docs/lab/p1/RESULTS.md:14, 16` codes | file | V |
| T7, T8 | per-row b - c equals LLM minus proxy count (all 16 rows); McNemar p 0.00195, 0.0156, 0.125 | arithmetic | V |
| 6.8 | 10 parser misses listed = 10; 7 bare-tonic prompts; 18 of 30; 275/278, 3,061/3,066 = 8 lost; 181 + 2 | internal | V |
| 6.8 | 1,036 commands; per-arm message counts; declared-scale shares; T9 cells | x8 result files, not opened by rule | U |
| 9.3 notes | 137 = 54 + 40 + 26 + 17 THEME plans | T9 | V |
| 9.1.4 | SE 1/sqrt(9) = 0.33 | arithmetic | V |
| 9.2 item 4 | 110 - 39 - 1 = 70 | internal | V |
| 6.11 | 62.24 USD as a total of both sources | `docs/lab/p1/PLAN.md:3` | R (finding 10) |
| 6.11 | "Qwen direct 13" compiler refusals; "refused after one repair turn" for MG-286 | Tables T14, T15 | R (finding 3) |
| 6.11 | MG-375 132 + 2 + 6 = 140 | internal | V |
| 9.2 item 10 | versions "cannot be pinned" | Section 2.4 | R (finding 8) |
| 10 | 63 = 5+2+34+20+2; 49 = 3+32+14; grades 3/12/5, 4/11/5, 0/15/5; 644 + 21 = 665 | internal | V |
| 10 | 531 verified | `fact-audit-{A..E}.json` verdict counts | R (finding 9) |
| 10 | 392; 317; 196 indirect (and 196 direct = 392 - 196); 10 unreviewed | `paper/validation-report.md:5-9` | V |
| 10 | 21 = 13 + 8 of 80; 59 of 80; 239 + 153 = 392; 126 of 201 at 643eb104d; 351 at 3b955a8bb | `rev09-evidence-separation.md:22, 208, 255-289` | V |
| 10 | 240 links, bounds 120-300 (`research.md:21`); `search-design.md:46`; `integrate.py:278-284, 364, 482`; `claim-evidence-matrix.csv:96, 122` | files | V |
| 11 | 2007/2007, 921/921 | ledger only (`v2/reproduction-C.md:26-28`) | U (finding 11) |
| T12 | blob 874881e3 / sha256 f3557d99; `reproduction-rules.md:74-79`; `rev13...:90` corrected; `sources.json:88-94`; `C01.json:31, 37`; 868 files, 807 contents; `experiments.md:453` | files | V |
| 7.2 | 17 primaries listed = 17; rule ids RL-1, O-1..O-6, M-1..M-4, G-1, G-2, D-1 exist | `v2/decision-rules.md` | V |
| 7.2 | E43/E63 not run holdout sealed; E39 staged records; E26 not run | rulings §97, §98 | V |
| 7.2 | E08 family C09-R1 m = 1; E03/E59 "largest of five or of three"; Holm step 1.7 | fill sheets, R6-242 not opened | U |

## 4. Manuscript consistency (same facts)

| Fact | TR | Verdict |
|---|---|---|
| Method 8 label | X2 intervals method 10 (true); no RC1 label rule | gap (finding 5) |
| E26 not run | 7.2 and 11 | consistent |
| E39 staged-record plan | 7.2 and 11 (rulings §97) | consistent; M-2 rule conflict (finding 1) |
| E43/E63 not run, holdout sealed | 7.2 and 11 | consistent |
| E44 not run of record, E44-r2 class D | absent | gap (finding 14) |
| P1/P2/P3/P5 never pooled; P2 one labelled sensitivity row | 7.2 last paragraph lacks it | gap (finding 4) |
| Owner listening apart (manuscript 6.4) | Status block | consistent |
| Manuscript limitation numbers 5, 8, 9, 10, 11, 13, 14, item 19 | cross-references | consistent |
