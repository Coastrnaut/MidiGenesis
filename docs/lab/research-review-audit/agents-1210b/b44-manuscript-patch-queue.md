# b44: single ordered patch queue for the post-run manuscript pass (2026-12-10)

Doc-only research agent, research/paper. Nothing in `docs/lab/paper/` was edited. Nothing was built, run, sent or
committed. Outcome-blind: this file states no RC1 outcome and no adherence value. Slots stay empty here.

## 0. How to use this file

- One pass, top to bottom. Each queue entry (Q01-Q73, with Q58b) is applied once and then ticked here, so nothing is applied twice.
- Old texts were re-checked at research/paper HEAD 812556feb (working tree clean for docs/lab/paper; the manuscript and
  the other paper files are unchanged since 05f1cd502). Check method: CRLF normalised to LF, exact substring count over
  the whole file (script in the agent's scratchpad, not kept).
- Check column: **once** = the old text occurs exactly once in the file. **field** = it occurs more than once in the
  file, but only once in the named live JSON field; the other copies are history strings (`wording_log`,
  `revised_claim_before_round*`) and must not change. **append** = no old text (a new JSON entry or line).
  Result of the check: **missing 0, moved 0.** Line numbers are those found today; where a source gave another line,
  this is noted.
- Phase column: **pre** = wording only, needs no result value (it may still wait on a number or a merge, given under
  Dependency). **post** = needs a verified result, a run that has happened, or a decision not yet made.
- Where an entry says "as source", the new text is the source proposal's text verbatim. Where it is amended or merged,
  the full new text is given here and replaces the source text.

Sources merged:

| Source | Proposals | Paper patches here | Note |
|---|---|---|---|
| agents-1210b/b7 | 39 (M1-M39) | 39 (M19 merged into Q08; M21, M23, M28, M14, M15 amended) | manuscript only |
| agents-1210b/b17 | 11 change items (P1-P7 with P7 in two parts, CSyMR limitations, ScoreSpeak contrary entry, AB-01/AB-02, wording_log) | 11 (Q43-Q53) plus one optional manuscript clause folded into Q26 | C05.json, then regenerate |
| agents-1210b/b26 | 12 proposals, 3+1 rulings notes | **0** | none targets docs/lab/paper. Its targets are t1-report.md, steer13 notes, two working notes, protocol O, the 400 USD design and b8. b26 §7 and rulings §38 confirm the paper v1 post hoc Newcombe intervals are true method 10. Its method-10 rule reaches the paper only through Slot K (Q01, Q62). |
| agents-1210b/b38 | 8 old-text edits, 3 Table 11 rows, 1 wording_log line, 1 fill rule | 11 (Q03, Q08, Q24, Q34, Q54-Q58, Q58b, Q60) | E2 merged into Q08 |
| agents-1210b/b10 | songwriter-guide draft | **0** | targets docs/lab/songwriter-guide.md only; no paper text |
| rulings-2026-12-10 §60 U-1 (with agents-1210b/b51) | m = 17 Holm applied to single entries | 7 (Q67-Q73) | added 2026-12-10 after §60; old texts checked at research/paper HEAD 77abdce13 (manuscript.md CRLF, technical-report.md LF; LF-normalised exact count, each once) |
| rulings-2026-12-10 §34-§46 | "reported"/"paper must" lines | folded as amendments (Q01, Q03, Q05, Q08, Q26, Q31) and fills (Q59-Q65) | §47-§49 (committed after b38) also read, because §47 and §49 change Q01, Q03 and Q08 |

Rulings lines used (each applied once, at the entry named):

| Ruling | Line | Where applied |
|---|---|---|
| §34 G5, §45 | cost is billed wire-log USD, booked-not-billed beside | Q01 (6.4 intro), Q62 |
| §34 RR | RR-1 verdict is the replication criterion only; pooled T1 + RR-1 reported with a method-10 interval and no verdict | Q01 (RR bullet), Q62 |
| §34 O-h, §44 | two listening seeds: 20261210 draws songs; 20261211 sets side, order and blind codes | Q01 (listening), Q63 |
| §34 listening defaults, §44 | RMS matching; LUFS logged as a check only | Q01 (listening) |
| §36 ruling 2, §40 | post-RC1 intervals use method 10, method 8 beside | Q01 (6.4 intro), Q62 |
| §36 ruling 3, §38 update | T1 re-reported; a disclosure item | Q01 (T1 bullet), Q62 |
| §36 ruling 1, §38 update | no RC1 registered analysis uses the mislabelled function | no paper patch needed (nothing to disclose in RC1) |
| §38 | E52 reported with status, reason and cluster count only, as a design finding, no estimate; disclosure item | Q03 (row), Q08 (Slot H), Q61 |
| §39, §47 | O-min = T0 (`--role-tools off`), recorded before any O send; calls per song reported beside it | Q01, Q26, Q31 |
| §42 O-min label | "exploratory tools-off pilot on development briefs"; §39's "tool-turn pilot" wording superseded | Q01 |
| §42 notes 1-3, exits | minor deviation (briefs share songs), A/B/C realisation disclosed, material deviation (B equals C), no source for primary and link-based secondaries; "paper must not report it as no shared-bible effect" | Q03, Q08, Q24 |
| §43 item 1 | any `budget.tokens` refusal or reduced cap reported per arm (O) | Q62 |
| §45 item 4 and addendum | T1b "not estimable at 12" wording | Q62 |
| §46 | C18 marked "not evaluated in RC1"; diversity check and B's bible scope disclosed; false zero reported as "no source"; b38 applied with this pass | Q03, Q08, Q24, Q34, Q54-Q55, Q60 |
| §49 | E31 exit 5 cause: an entry-script fault on record before the freeze; minor deviation; no rerun, no exclusion | Q03, Q08 (replaces b38's "cause pending lead facts") |
| §60 U-1 | each entry's sentence uses its family Holm value with m stated (m = 1 for 15 families, m = 2 for C13-R1); m = 17 only in the round-level count (`v2/decision-rules.md` RL-1); fill-sheets step 1.7's "must equal" is wrong | Q67-Q73 (Block 6) |

## 1. Prerequisites (not patches; do these first)

| Id | Step | Needed by |
|---|---|---|
| PRE-1 | Merge main's `docs/lab/paper/deviations.md` items 42-46 (and the v2 log rows) into research/paper. Today research/paper stops at item 41; main has 42, 44, 45, 43, 46 (item 46 at ca639d7ac, rulings §48). | Q01-Q08 |
| PRE-2 | Protocol O's deviation item number (owed by protocol O §5 step 4). Fallback if it does not exist at pass time: cite "protocol O, midi-frozen-vs-optimised-draft.md at <sha>" in place of `<item N>`. | Q01 |
| PRE-3 | Deviation item numbers for E31 (§42 notes 1 and 3, the exits, §49 minor deviation) and E52 (§38). These entries need the owner's words like other items; the lead assigns numbers. If E52 goes only to the disclosure register, cite that register item instead. | Q03, Q04, Q05 |
| PRE-4 | Add the CS-12 row to `docs/lab/paper/candidate-studies.md` (b7 M35 reason). | Q09 |
| PRE-5 | After Q43-Q54: run `docs/lab/paper/tools/integrate.py` once (it rewrites assertionoutline.md and other generated files) and `build_sources.py --offline` once (SOURCES.md). Never hand-edit assertionoutline.md or SOURCES.md. | Q55 |
| PRE-6 | Lead or research runs `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8` through the build token on the merged result before any merge request (governed outputs changed). Not run by this agent. | after Q58 |

## 2. Queue

### Block 1: the Section 6.4 home (first, because Q05, Q07 and Block 3 cite Section 6.4)

| Q | Target | Old (start) | New | Source | Dependency | Phase | Check |
|---|---|---|---|---|---|---|---|
| Q01 | manuscript.md:949 | `\| the entry or slot it touches; SLOT J \|` | **amended**, full text in 3.1 | b7 M21; rulings §34, §36, §39, §42, §44, §45, §47 | PRE-1 (items 43-45), PRE-2 | pre | once |

### Block 2: deviation-item entries

| Q | Target | Old (start) | New | Source | Dependency | Phase | Check |
|---|---|---|---|---|---|---|---|
| Q02 | manuscript.md:948 | `\| 36 \| RC1 exploratory supplement: owner-approved…` | as source (rows 42-46) | b7 M20 | PRE-1 | pre | once |
| Q03 | manuscript.md:949 (row start) | `\| new \| **[RC1 placeholder, empty:` | **merged**, full text in 3.2 | b38 2.1 Table 11 rows; rulings §38, §42, §46, §49 | PRE-3; apply after Q02, and Q01's anchor (end of the same line) stays unique | pre | once |
| Q04 | manuscript.md:523 | `**Summary of items 26-41.**` | **amended**: `**Summary of items 26-<last>.**`, where <last> is the highest item number in deviations.md at pass time (46 if PRE-3 adds none) | b7 M14 | PRE-1, PRE-3 | pre | once |
| Q05 | manuscript.md:536-537 | `has ended, while the MIDI lane still runs. Evidence and repr…` | **amended**: b7 M15 new text, then, only if PRE-3 numbered items exist, append: ` Items <n1>-<n3> disclose how E31 ran on the frozen build, and item <n4> how E52 is reported (Section 6.2, Slot H).` | b7 M15; rulings §38, §42 | PRE-1, PRE-3, Q01 | pre | once |
| Q06 | manuscript.md:917-918 | `  agreeing check it gives no direction reading.\n- **[RC1 SLOT F` | as source (E32 in three lines) | b7 M17 | PRE-1 (item 46); §48: item 46 is cited at ca639d7ac | pre | once |
| Q07 | manuscript.md:923 | `failures. Exploratory; RP-031 has no significance test by its protocol.` | as source | b7 M18 | PRE-1 (item 45), Q01 | pre | once |
| Q08 | manuscript.md:926 | `  (item 29); each status is confirmed from the run list or result file. A part not run is not counted as an exclusion` | **merged**, full text in 3.3 | b7 M19 + b38 E2 (SLOT H); rulings §38, §46, §49 | Q06 (Slot E text it points to) | pre | once |
| Q09 | manuscript.md:1313 | `\| CS-11 Basic vs contextual regeneration \|…` | as source (new CS-12 row) | b7 M35 | PRE-4 | pre | once |

### Block 3: wording only, file order

| Q | Target | Old (start) | New | Source | Dependency | Phase | Check |
|---|---|---|---|---|---|---|---|
| Q10 | manuscript.md:9 | `One team, one Windows host, no human participants and no listening.` | as source | b7 M1 | Q01; see Q64 if the session has happened | pre | once |
| Q11 | manuscript.md:10 | `exploratory and descriptive. The registered primary question is not answered here.` | as source | b7 M2 | Q01 | pre | once |
| Q12 | manuscript.md:12 | `under locks and about declared context (Section 10.3). It is planned as` | as source | b7 M3 | see Q66 | pre | once |
| Q13 | manuscript.md:29-30 | `the later 400 USD study asks narrower questions about scoped regeneration` | as source | b7 M4 | see Q66 | pre | once |
| Q14 | manuscript.md:52 | `planned on the frozen release-candidate build) had not ended when this text was written.` | as source | b7 M5 | none | pre | once |
| Q15 | manuscript.md:83-84 | `The later 400 USD study does not test it;\n  it asks narrower…` | as source | b7 M6 | see Q66 | pre | once |
| Q16 | manuscript.md:96 | `held as empty slots (Section 6). Section 9 lists the claims this report does not make.` | as source | b7 M7 | Q01 | pre | once |
| Q17 | manuscript.md:112 | `This report covers a system and an offline audit. It describes` | as source | b7 M8 | none | pre | once |
| Q18 | manuscript.md:114 | `No experiment calls a language model: X8 replays plans` | as source | b7 M9 | none | pre | once |
| Q19 | manuscript.md:135 | `The scope is narrow by choice: no listening or user study,` | as source | b7 M10 | Q01; see Q64 | pre | once |
| Q20 | manuscript.md:239 | `No experiment calls a model (Section 1).` | as source (keep the trailing space; figure column width) | b7 M11 | none | pre | once |
| Q21 | manuscript.md:280 | `no experiment here calls a language model` | as source (optional) | b7 M12 | none | pre | once |
| Q22 | manuscript.md:437 | `outputs. No experiment used the network or called a language model.` | as source | b7 M13 | none | pre | once |
| Q23 | manuscript.md:891 | `**No RC1 result is reported or predicted in this version.**` | as source | b7 M16 | none | pre | once |
| Q24 | manuscript.md:914 | `estimable, status from the result file; its secondaries are observed); E43 and E63 are registered not_run because the` | as source | b38 2.1 (SLOT E) | Q08 (it points to Slot H) | pre | once |
| Q25 | manuscript.md:982 | `The later 400 USD study does not test it (Section 10.3)` | as source | b7 M22 | see Q66 | pre | once |
| Q26 | manuscript.md:1019-1020 | `the tool-grounded diagnosis arm did not\nrun (Section 10.1).` | **amended**, full text in 3.4 | b7 M23; rulings §39; b17 §1.3 (optional clause) | Q01; optional clause needs References entries for CSyMR and ScoreSpeak (neither is in bibliography.bib) | pre | once |
| Q27 | manuscript.md:1041 | `what listeners hear is untested; no listening study was run (Section 8.2, item 16).` | as source | b7 M24 | Q01 | pre | once |
| Q28 | manuscript.md:1144 | `2. **No language model was run;** X8 replays one recorded…` | as source | b7 M25 | none | pre | once |
| Q29 | manuscript.md:1187 | `No metric has listener evidence; no listening study was run.` | as source | b7 M26 | none | pre | once |
| Q30 | manuscript.md:1196 | `19. **[RC1 SLOT J, empty: limitations…` | as source (adds items 20-21) | b7 M27 | Q01 | pre | once |
| Q31 | manuscript.md:1211 | `5. That roles, tools, critics or several agents help.` | **amended**, full text in 3.5 | b7 M28; rulings §39 | Q01 | pre | once |
| Q32 | manuscript.md:1235 | `The "400 USD study" is the later study named in the abstract.` | as source (adds items 21-24) | b7 M29 | Q01; item 24 see Q66 | pre | once |
| Q33 | manuscript.md:1241-1242 | `The planned 400 USD study does not run these arms or reruns\n(Section 10.3).` | as source | b7 M30 | see Q66 | pre | once |
| Q34 | manuscript.md:1250 | `an album-level plan (the pinned build had no album layer; the album claim C18 is a design proposal).` | as source; wording subject to conflict K5 | b38 2.1 (optional, recommended); rulings §46 | none | pre | once |
| Q35 | manuscript.md:1259 | `400 USD study does not include them.` | as source | b7 M31 | see Q66 | pre | once |
| Q36 | manuscript.md:1271 | `has run. The design is chosen but not registered.` | as source | b7 M32 | see Q66 | pre | once |
| Q37 | manuscript.md:1273 | `a pre-specified exploratory study on development briefs (2026-12-09).` | as source | b7 M33 | see Q66 | pre | once |
| Q38 | manuscript.md:1308 | `\| CS-6 Tool grounding \|…` | as source | b7 M34 | Q09 (CS-12 named) | pre | once |
| Q39 | manuscript.md:1318 | `human listening as a confirmatory primary` | as source | b7 M36 | Q01 | pre | once |
| Q40 | manuscript.md:1334 | `test set for the 400 USD study (Section 9, item 20).` | as source | b7 M37 | Q01 | pre | once |
| Q41 | manuscript.md:1384 | `(Section 8), so defaults and metric guards can steer revisions toward them. We ran no study with people.` | as source | b7 M38 | Q01; see Q64 | pre | once |
| Q42 | manuscript.md:1393 | `written by Claude and Qwen; no experiment called a model.` | as source | b7 M39 | none | pre | once |

### Block 4: other paper files (JSON first, then one regeneration, then hand-edited files)

All b17 entries are literature wording, independent of RC1. Every edit in C05.json goes into the live field named, never
into the history strings.

| Q | Target | Old (start) | New | Source | Dependency | Phase | Check |
|---|---|---|---|---|---|---|---|
| Q43 | evidence/literature/C05.json:4 `revised_claim` | `Whether musical tools reduce unsupported diagnoses is untested;` | as source | b17 P1 | PRE-5 after | pre | field (4 in file; others at :2341, :2473 x2) |
| Q44 | C05.json:502 `reasons[C05-R1].note` | `Narrowed: evidence concerns generic tools; note-level inspection tools are untested.` | as source | b17 P2 | PRE-5 | pre | once |
| Q45 | C05.json:503 `reasons[C05-R1].argument_note` | `none measures unsupported diagnoses of an artifact being revised, and CSyMR stays context.` | as source | b17 P3 | PRE-5 | pre | field (3; others :2325, :2342) |
| Q46 | C05.json:1047 `reasons[C05-R2].argument_note` | `and no music editing study is counted:` | as source | b17 P4 | PRE-5; Q51 (ScoreSpeak entry it names) | pre | field (2; other :2370) |
| Q47 | C05.json:2094 `reasons[C05-R4].argument_note` | `and no study of musical tool traces exists.` | as source | b17 P5 | PRE-5 | pre | field (3; others :2338, :2359) |
| Q48 | C05.json:2280 `counterargument` | `the endpoint, unsupported revision diagnoses, is measured by no study with musical tools; tools ground facts, not diagnoses.` | as source | b17 P6 | PRE-5 | pre | field (2; other :2318) |
| Q49 | C05.json:2291 `gaps` (two replacements in one field) | `No study of tool grounding for symbolic-score or MIDI diagnoses;` and `no study of musical tool traces.` | as source (both) | b17 P7 | PRE-5 | pre | field (3 each; others :2339, :2340) |
| Q50 | C05.json:101 CSyMR link `limitations` | `scores converted by OMR; hallucination shown by one case study.` | as source | b17 3.1 | PRE-5 | pre | once |
| Q51 | C05.json `reasons[C05-R2].contrary` | none | ScoreSpeak entry, as source (`openalex:W7165984335`, access abstract, never counted) | b17 3.2 | PRE-5 (`pdf_url_method` none) | pre | append (W7165984335 occurs 0 times today) |
| Q52 | C05.json `review_response` | none | AB-01 and AB-02 entries, as source | b17 3.1, 3.2 | after Q43-Q51 (their `action` fields name them) | pre | append ("AB-01" occurs 0 times today) |
| Q53 | C05.json `wording_log` | none | the b17 3.3 line, as source | b17 3.3 | last C05 edit | pre | append |
| Q54 | evidence/literature/C18.json:4 `revised_claim` (tail) | `and no album plan has been run (RQ18 has not been run; its offline arms no longer need a product change, an LLM-planned arm needs a provider cap; RQ19 deferred).` | b38 2.2 new text, wording subject to K5; then append a `wording_log` line with the old text (b38 2.2 form, date filled at pass time) | b38 2.2; rulings §46 | PRE-5 after; K5 | pre | field (6 in file; others :1539, :1540 x2, :1542 x2 are history) |
| Q55 | assertionoutline.md:938 and SOURCES.md | (generated) | regenerate with integrate.py and build_sources.py --offline (PRE-5); check that outline :229, :241, :251, :273, :275 (C05) and :938 (C18) now carry the new text | b17 §4; b38 2.2 | Q43-Q54 | pre | generated, not hand-edited |
| Q56 | argument-nodes/C18.md:6 | `- **Experiments:** None tests C18 (RQ18 offline arms runnable, not run; RQ19 deferred).` | as source; wording subject to K5 | b38 2.2 | none (not generated by integrate.py; hand edit). Line 5 is a quoted counterargument and stays. | pre | once |
| Q57 | technical-report.md:1484 | `These rows never say "null", "no effect" or "not distinguished".` | as source | b38 2.6 | none | pre | once (b38 cited ~1486) |
| Q58 | technical-report.md:1510 | `so the offline arms (shared bible vs independent songs vs shuffled order) can run at 0 USD, off the pinned build.` | as source | b38 2.6 | none | pre | once |
| Q58b | experiments.md:55 | `RC1 E31 and E32 part 1 test it (deviation item 17)` | as source | b38 2.6 | none | pre | once |

(Q58b is counted as its own patch.)

### Block 5: post-result fills (only from verified result files, after research's verification)

| Q | Target | What is filled | Source | Dependency | Phase |
|---|---|---|---|---|---|
| Q59 | manuscript Slot E, E32 rows (text from Q06) | lines 1 (E32-r2 status and reason) and 2 (E32-r3-analysis) from the verified result files; line 3 reads "planned, no result" | b7 M17; rulings §25, §29, §48 | Q06; E32-r3-analysis verified (§29) | post |
| Q60 | manuscript Slots E and H, E31; experiments.md:591 (E31 outcome row) | every no-source part reads "no source"; where the summary writes 0 through `meanOr0`, cite the per-cell nulls (`orders.json`); raw p and Holm-adjusted p read "not estimable, p = 1 in Holm"; the "Not run / not estimable parts" cell names the primary, link-based secondaries, B vs C, A's order percentile and the diversity check | b38 2.6 fill rule; rulings §46, §49 | Q08, Q24 | post |
| Q61 | manuscript Slot H, E52 | status, reason and cluster count from the result file; no estimate | rulings §38 | Q08 | post |
| Q62 | manuscript Slot K (from Q01) | one row per study (T1, T1b, T2, RR, O, O-min, plan16k): intended, attempted, completed, missing with reasons, billed USD with booked-not-billed beside; paired intervals as method 10 with a method-8 row; T1 as re-reported (method 10, method 8 beside); RR-1 verdict on its replication criterion only, pooled T1 + RR-1 with an interval and no verdict; T1b "not estimable at 12" wording where its rules say so (§45 item 4 and addendum); O and O-min per-arm `budget.tokens` refusals and reduced caps; O-min calls per song | b7 M21; rulings §34, §36, §40, §43, §45 | each study's verified report | post |
| Q63 | manuscript Slot L (from Q01) | owner's preference and garbage-screen counts, session date and length, the two seeds | b7 M21; rulings §34 O-h, §44 | recorded ratings | post |
| Q64 | Q10, Q19, Q41 and the Q01 listening paragraph | tense check: if the owner's session has happened by the pass, "planned" / "may listen" become past tense; if it did not happen, say so | b7 M1, M10, M38, M21 | session record | post |
| Q65 | Q06 line 3 | replace "planned, no result" only once the post-MG-1111 rerun exists and research has verified it | b7 M17; b35 | rerun record | post |
| Q66 | Q12, Q13, Q15, Q25, Q32 (item 24), Q33, Q35-Q38, Q09 | if the 400 USD primary is decided before the pass, replace "not decided" / "being re-scoped" with the decision and its amendment record; otherwise apply as written | b7 M3-M6, M22, M29-M35 | owner decision (not a result) | post (conditional) |

### Block 6: Holm wording, family value per entry and m = 17 only for the round-level count (rulings §60 U-1)

Each old text occurs once (checked at research/paper HEAD 77abdce13, LF-normalised). manuscript.md is CRLF: write the
new lines with CRLF. technical-report.md is LF. Q70 and Q72 lengthen a line past the wrap width: rewrap the paragraph
in the pass without changing words. Q67 and Q24/Q06 edit the same Slot E bullet on different lines (909-910 against
914 and 917-918); they do not overlap and any order works.

| Q | Target | Old (once) | New | Source | Dependency | Phase | Check |
|---|---|---|---|---|---|---|---|
| Q67 | manuscript.md:910 (Slot E) | `  raw p (exploratory, unadjusted), Holm-adjusted p (m = 17, exploratory) as computed, and the MDE at the achieved n.` | full text in 3.6 | §60 U-1; b51 1.3 | none | pre | once |
| Q68 | technical-report.md:1461-1462 | `Every Holm value is written "Holm-adjusted p (m = 17,\nexploratory)".` | full text in 3.6 | §60 U-1; DR O-2, RL-1 | none | pre | once |
| Q69 | technical-report.md:1468-1469 | `- Holm-adjusted p and the predicate on the adjusted p, from the R6-242 family table (the fill sheets' Holm step 1.7\n  recomputes them and must match);` | full text in 3.6 | §60 U-1 (step 1.7 "must equal" is wrong) | none | pre | once |
| Q70 | technical-report.md:1475 | `The 17 primaries enter Holm in this order:` | `The 17 primaries enter the round-level Holm (m = 17, rule RL-1) in this order:` | §60 U-1; DR RL-1 | none | pre | once |
| Q71 | technical-report.md:1476 | `A member that is not run or not estimable enters with p = 1 (rule RL-1).` | `A member that is not run or not estimable enters with p = 1, here and in its own family's Holm (rules RL-1, O-5, O-6).` | §60 U-1; DR O-5, O-6, RL-1 | Q70 | pre | once |
| Q72 | technical-report.md:1487 | `test of the loss rate against 0.01 (label: exploratory association; raw p, then Holm-adjusted p with m = 17).` | `test of the loss rate against 0.01 (label: exploratory association; raw p, then Holm-adjusted p in family C09-R1, m = 1). A loss count above 0 is stated beside the outcome in the same sentence and does not change the outcome category.` | §60 U-1, U-2 | none | pre | once |
| Q73 | technical-report.md:1489-1490 | `raw p; Holm-adjusted p; predicate on\nthe adjusted p;` | full text in 3.6 | §60 U-1 ("both columns, each labelled with its m") | none | pre | once |

Fill-sheets step 1.7: `rev11-fill-sheets.md` is in docs/lab/research-review-audit, not docs/lab/paper, so it gets no
queue entry here. §60 U-1 replaces its step 1.7 step 4 ("They must be equal") and its per-entry "Holm-adjusted p
(m = 17, exploratory)" template text; the research lead corrects that file directly, outside this queue. Q69 removes
the technical report's own copy of the "must match" statement.

## 3. Amended and merged texts

### 3.1 Q01 (b7 M21, amended)

Old: `| the entry or slot it touches; SLOT J |`

New:
```
| the entry or slot it touches; SLOT J |

### 6.4 Separate prospective exploratory studies (not RC1)

Studies started after the freeze are not RC1. Each was fixed in its own protocol or deviation entry before its first
send, runs on development briefs, has its own table and labels, and is never pooled with RC1 or used as an RC1 estimate.
None is confirmatory. Their data are never a test set for the 400 USD study, which uses fresh briefs and seeds and
cites them as design input only (Section 10.3). Paired intervals use Newcombe's method 10 (continuity-corrected phi),
with method 8 (plain phi) beside it as a sensitivity row. Cost is billed USD from the wire logs, with booked but not
billed USD beside it.

- **T1** (protocol midi-lane-studies-protocol.md, the protocol cited by item 43): frozen bench, claude-tools at 6 tool
  iterations against claude-direct-mgl on the tuning prompts. MIDI lane; not evidence. Its first report printed a
  method-8 interval under the method-10 label; it is re-reported with method 10, method 8 beside it, as a disclosed
  correction.
- **T1b** (item 44): frozen bench, claude-tools at 6 against 12 tool iterations. MIDI lane; not evidence.
- **T2** (item 43): the unfrozen reserve build 8555d5e46, a 2 x 2 song design. MIDI lane; not evidence.
- **RR** (item 45): a replication supplement on the frozen bench and the RC1 tuning briefs; RR-1 repeats T1.
  Exploratory; not RC1. RR-1 gets a verdict on its replication criterion only; T1 and RR-1 pooled are reported with an
  interval and no verdict.
- **Protocol O** (`<item N>`): the frozen-build songs (F) against an optimised build (O), paired completion as its
  primary, with an O-min arm in which the roles are offered no tools (`--role-tools off`), chosen and recorded before
  the first O send. O-min against O is labelled "exploratory tools-off pilot on development briefs", is reported with
  calls per song beside it, and is not pooled with F against O. Production batches are reported as production, never
  as a comparison.
- **plan16k** (research rulings 2026-12-10 §1, §27): frozen-build songs at a 16000-token plan limit, labelled and never
  pooled with the 8192-token songs. MIDI lane; not evidence.

**[SLOT K, empty: one row per study: intended, attempted, completed and missing units with reasons, cost, and the
primary estimate with its interval where the protocol has one. Filled only from verified result files.]**

**Owner listening (limited evidence).** The project owner may listen blind in one session of at most 60 minutes
(protocol O amendments O4 and O8): 20 frozen-against-optimised pairs of fixed 45 s excerpts, then a 10-excerpt garbage
screen. Loudness is matched by RMS; integrated loudness is logged as a check only. One recorded seed draws the songs and
a second sets the side, the order and the blind file codes. The answer key stays outside the listening folder until
every rating is recorded. It is one listener, not a participant study. It is reported as counts only, in its own table,
never pooled with metrics, never as a primary outcome and never as general listener evidence or a quality judgement.
Agreement with metrics is described only.

**[SLOT L, empty: the owner's preference and garbage-screen counts, with the session date and length. Filled only
from the recorded ratings.]**
```

Changes against b7 M21: T1 bullet added (§36 ruling 3, §38 update; b7 lists RR without the study it replicates);
method-10 and billed-USD sentence (§34 G5, §36 ruling 2, §40); RR verdict sentence (§34); O-min fixed as T0 with the
single §42 label and calls per song (§39, §42, §47); seeds and loudness (§34, §44; b36 O8).

### 3.2 Q03 (b38 Table 11 rows, merged with §38, §42 note 2, §46, §49)

Old: `| new | **[RC1 placeholder, empty:` (start of row 949; keep the rest of the row unchanged)

New (rows in item-number order, then the old row start):
```
| <n1> | E31: arms B and C realise the same songs and both carry a bible (B's holds only the key set and tempo band), so B equals C by construction; the registered shared-bible vs independent-songs number cannot be produced and is not reported as "no shared-bible effect". Declared before the run | E31; SLOT H |
| <n2> | E31: the 24 album briefs are built from the 24 fixture songs; neighbouring briefs share 5 of 6 songs, so the units are not independent albums | E31 |
| <n3> | E31: the primary and the link-based secondaries have no source on the frozen build (no `studio album links`); E31 keeps p = 1 in its Holm family. The within-album diversity check is written not estimable by the analyzer. A's order-percentile secondary has no source because the entry script passed the wrong run index to `auto log`, a fault on record before the freeze (no rerun, no exclusion). A's conformance and duplicate secondaries come from the loop's own checks; B and C use the album commands | E31; SLOT H |
| <n4> | E52: reported with the status, reason and cluster count from its result file only, as a design finding; no estimate, no rerun and no analysis-only treatment | E52; SLOT H |
| new | **[RC1 placeholder, empty:
```
If the lead makes one E31 item instead of three, merge rows n1-n3 into one row with that number. If E52 is in the
disclosure register only, its Item cell names the register item.

### 3.3 Q08 (b7 M19 + b38 Slot H, merged with §38, §46, §49)

Old (once):
```
  (item 29); each status is confirmed from the run list or result file. A part not run is not counted as an exclusion
```
New:
```
  (item 29); each status is confirmed from the run list or result file. E32's primary, with its three lines, is in Slot
  E. E31 parts with no source on the frozen build: the primary and every link-based secondary (no `studio album links`),
  the B vs C shared-bible vs independent-songs number (B equals C by construction), A's order percentile (`studio auto
  log` exit 5 in every A cell, an entry-script fault on record before the freeze) and the diversity check; each is
  reported as "no source", never as zero, null or "no effect", also where the summary file writes 0 for an arm with no
  values (A's order percentile and `relations_pass`); the per-cell nulls are the cited source. E52 is reported with the
  status, reason and cluster count from its result file only, as a design finding, with no estimate. A part not run is not counted as an exclusion
```

### 3.4 Q26 (b7 M23, amended; optional b17 clause)

Old (once): `the tool-grounded diagnosis arm did not\nrun (Section 10.1).`

New:
```
the tool-grounded diagnosis arm did not
run (Section 10.1). T1, T1b and RR vary tool use or tool turns on development briefs, and the O-min pilot offers the
roles no tools; they are separate exploratory studies (Section 6.4) and test no such hypothesis.
```
Optional, only with References entries for both works (b17 §1.3; neither is in bibliography.bib), appended to the same
paragraph: `Outside work tests neighbouring questions only: one model's multiple-choice accuracy on given scores with and
without music21 tools (CSyMR), and score edits with typed tools against a coding agent (ScoreSpeak, read from its
abstract only).` Use the numbers only as b17 §4 asks (no "significantly").

### 3.5 Q31 (b7 M28, amended)

Old (once): `5. That roles, tools, critics or several agents help.`

New:
```
5. That roles, tools, critics or several agents help. The tool lines of T1, T1b, RR and the O-min pilot are
   exploratory studies on development briefs (Section 6.4), not such a test.
```

### 3.6 Q67, Q68, Q69, Q73 (rulings §60 U-1)

**Q67.** Old (once, manuscript.md:910, CRLF):
```
  raw p (exploratory, unadjusted), Holm-adjusted p (m = 17, exploratory) as computed, and the MDE at the achieved n.
```
New:
```
  raw p (exploratory, unadjusted), the Holm-adjusted p within the entry's registered claim family with its m stated
  (exploratory; m = 1 for every family except C13-R1, where E43 and E59 give m = 2) as computed, and the MDE at the
  achieved n. Holm across all 17 primaries (m = 17) is used only for the round-level count of newly backed reasons
  (`v2/decision-rules.md` rule RL-1; technical report Section 7.2), never in a single entry's row.
```

**Q68.** Old (once, technical-report.md:1461-1462):
```
Every Holm value is written "Holm-adjusted p (m = 17,
exploratory)".
```
New:
```
Every family Holm value is written "Holm-adjusted p (family {F}, m = {m},
exploratory)". The value across all 17 primaries is written "Holm-adjusted p (m = 17, exploratory)" and is used only
in the round-level count (rule RL-1).
```

**Q69.** Old (once, technical-report.md:1468-1469):
```
- Holm-adjusted p and the predicate on the adjusted p, from the R6-242 family table (the fill sheets' Holm step 1.7
  recomputes them and must match);
```
New:
```
- Holm-adjusted p within the entry's family, with its m, and the predicate on that value, from the R6-242 family table
  (rules O-1, O-2);
- Holm-adjusted p across the 17 primaries (m = 17), from the fill sheets' Holm step 1.7, for the round-level count
  only (rule RL-1); step 1.7 checks it against an independent m = 17 recompute, not against the family table;
```

**Q73.** Old (once, technical-report.md:1489-1490):
```
raw p; Holm-adjusted p; predicate on
the adjusted p;
```
New:
```
raw p; Holm-adjusted p within the family (m stated); predicate on
that value; Holm-adjusted p across the 17 primaries (m = 17, round-level count only);
```

## 4. Conflicts (two proposals, or a proposal and a later ruling, touch the same text or fact)

| K | What collides | Resolution in this queue |
|---|---|---|
| K1 | b7 M19 and b38 E2 have the same old text (Slot H, line 926). Applying both in sequence fails on the second. | Merged into Q08 (3.3). |
| K2 | b7 M21 offers two O-min labels and "tools off if ready, else 2 turns"; rulings §42 fixes the single label and §39/§47 fix O-min = T0. | Q01 amended (3.1). |
| K3 | b7 M23 and M28 say the O-min pilot "varies tool turns"; under §39 O-min offers no tools. | Q26 and Q31 amended (3.4, 3.5). |
| K4 | b7 M14, M15 and M20 assume the item list ends at 46; b38 and §38/§42/§49 add E31 and E52 items after 46. | Q04 takes the last number at pass time; Q05 adds one sentence; Q03 inserts after Q02's row 46 and before the "new" row. |
| K5 | b38 E3/E4/E5 and §46 write "C18 was not evaluated in RC1"; b7 (claim-matrix note) and b38 §3 say E32 bears on C18-R4 (duplicate guard). The unscoped phrase would hide E32's exploratory C18-R4 reading. | Open for research to rule before Q34, Q54, Q56. Suggested scope: "C18's coherence contrast (C18-R2) and its shared-bible comparison were not evaluated in RC1; E32 gives an exploratory reading of the duplicate guard (C18-R4) only." |
| K6 | b7 M23 and b17's optional manuscript clause touch the same sentence (line 1019-1020). | Folded into Q26 as an optional second sentence. |
| K7 | b38 (Table 11 row "§42 exits", Slot H text) says the exit-5 cause is pending the lead's facts; §49 closed it (entry-script fault, known before the freeze, minor deviation). | Q03 and Q08 use the §49 wording. |

Not conflicts, noted only: b7 M17 (Q06, line 917) and b38 E1 (Q24, line 914) edit the same Slot E bullet but do not
overlap; any order works. b7 M2, M5, M7 and M16 restate the "registered exploratory" definition four times; research
may shorten two of them in the pass, but no text collides.

## 5. Counts

- **Queue entries: 74 patches** (Q01-Q58, Q58b, Q59-Q66, Q67-Q73) = 66 pre-result + 7 post-result fills +
  1 conditional post-decision. Counted as asked: **total 74 incl. Q66; pre-result 66; post-result 8 (Q59-Q66).**
  - Block 6 (added after rulings §60): 7 pre-result entries, Q67 in manuscript.md and Q68-Q73 in technical-report.md;
    every old text found once at HEAD 77abdce13 (missing 0). The fill-sheets step 1.7 correction is outside the queue
    (file not under docs/lab/paper).
  - Pre-result entries gated on a number or merge: 9 (Q01-Q09); entries that need the regeneration step: 13 (Q43-Q55).
- Source proposals merged: b7 39 (1 merged, 5 amended), b17 11, b38 11 queue entries from 13 items, b26 0, b10 0,
  rulings §34-§46 15 lines (plus §47-§49).
- **Conflicts: 7** (K1-K7); 6 resolved in the queue, 1 open for a research ruling (K5).
- **Missing: 0. Moved: 0.** Every old text was found at HEAD 812556feb; 8 JSON old texts occur more than once in their
  file and are unique only within the live field (Q43, Q45-Q49, Q54); one line number differs from its source
  (technical-report.md 1484, b38 said about 1486).
