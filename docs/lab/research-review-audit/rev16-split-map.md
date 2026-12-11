# REV-16: split map for the manuscript and `technical-report.md`

Research lead, 2026-12-09 (EST). Map only. This file edits nothing. It prepares the split that
[rev06-16-internal-paper-plan.md](rev06-16-internal-paper-plan.md) (sections 2 and 6.1) asks for: the manuscript keeps
10 sections, and the appendices and long method detail move to `docs/lab/paper/technical-report.md`.

Source of every line number: `docs/lab/paper/manuscript.md` at HEAD `51932a9796e208a6c4b2d529a77d7fba0918785f` of
`research/paper` (file last changed in `687eda93`), 2,709 lines, sha256
`bc702df7e3158e926ffe9c95874e3d4c8c15f6a93f12a8a27a274dd6d32bb6e4`. A heading's range runs from the heading to the line
before the next heading, so it includes trailing `---` separators. If the manuscript changes before the split, redo the
ranges with `grep -n "^#" docs/lab/paper/manuscript.md`.

Abbreviations: **MS** = the new manuscript, **TR** = `technical-report.md`. "MS §5.8" means manuscript Section 5.8;
"TR §6.8" means technical report Section 6.8.

---

## 1. Target structure

### 1.1 Manuscript (10 sections, plan section 2)

| New | Heading | Filled from (HEAD lines) |
|---|---|---|
| front | Banner, title, status, Abstract | 1-46 (unchanged) |
| §1 | 1. Introduction (with Contributions) | 47-116; evidence-label table is new text (plan 2.1) |
| §2 | 2. Related work (short) | 117-126 intro; new short prior-art paragraph; Table 1 at 222-238 |
| §3 | 3. System (3.1-3.9) | 242-374; Figure 1 and Table 2 (acceptance flow) are new text (plan sections 4, 5) |
| §4 | 4. Method (4.1-4.6) | 375-438 |
| §5 | 5. Results (offline audit and X8 replay; 5.1-5.12) | 439-751. The heading line must stay exactly `## 5. Results` (section 4 below) |
| §6 | 6. Results: RC1 exploratory runs | 752-789 (old 5.13) |
| §7 | 7. What the evidence does and does not reach | 1039-1058 (old Conclusion) as 7.1; 806-807 (RC1 SLOT I) in 7.2; the rest new (plan 2.9) |
| §8 | 8. Limitations | 802-831 minus 806-807 (old §7 threats) as 8.1; 927-975 (old §8) as 8.2 |
| §9 | 9. Claims not made | 976-1004 and the first sentence of 1005 |
| §10 | 10. What the $400 study should test | 790-801 (old §6) as 10.1; 1059-1072 (old Future work) as 10.2; 10.3 new (plan 2.12) |
| end | Reproducibility statement, Ethical considerations, Statement on AI assistance, References | 1073-1084, 1100-1250 |

### 1.2 Technical report (12 sections)

TR mirrors the MS order: related work, system, rationale, post-pin changes, method, results, RC1 detail, blocked arms,
threats, reviews, reproducibility, verification. The full outline with source ranges is in section 6 below.

---

## 2. Every heading at HEAD, with its range and destination

Counts. The manuscript has 107 headings: 53 in the body (lines 1-1250) and 54 in the appendix block (1251-2709).

- **Stay in MS with the same number:** 40 headings (title, Abstract, §1 and Contributions, §2, §3 and 3.1-3.9, §4 and
  4.1-4.6, §5 and 5.1-5.12, §9, and the four end-matter headings).
- **Stay in MS, renumbered or re-homed:** 6 headings (5.13 → §6; §6 → §10.1; §7 → §8.1; §8 → §8.2; §10 Conclusion →
  §7.1; Future work → §10.2). Two new section headings are written (§7 and §10).
- **Move to TR:** 59 headings. 7 from the body (2.1-2.6 and 7.1) and 52 from the appendix block (all but two).
- **Cut:** 2 headings (`# Appendices` with its preamble, and J.1).
- **Untitled blocks that move:** 1005 (from its second sentence) to 1038, and 1085-1099. See section 3.

| HEAD lines | Heading | Destination | Note |
|---|---|---|---|
| 1-2 | (banner) | MS front | unchanged |
| 3-15 | # MidiGenesis RC1: an internal exploratory report ... | MS front | unchanged |
| 16-46 | ## Abstract | MS front | 41: "Section 5.13" → "Section 6" |
| 47-95 | ## 1. Introduction | MS §1 | add the evidence-label table (new text) |
| 96-116 | ### Contributions | MS §1 | refs renumbered (section 5) |
| 117-126 | ## 2. Related work | MS §2 | intro kept; 122-123 repointed to TR §1 |
| 127-162 | ### 2.1 What the language model writes | TR §1.1 | merged with D.1; MS §2 keeps one short prior-art paragraph (new) |
| 163-174 | ### 2.2 Roles and multiple agents | TR §1.2 | merged with D.2 |
| 175-193 | ### 2.3 Edits, transactions and safety | TR §1.3 | merged with D.3; co-creation paragraph 186-192 becomes TR §1.3 end |
| 194-200 | ### 2.4 Objective evaluation | TR §1.4 | merged with D.4 |
| 201-205 | ### 2.5 Local models | TR §1.5 | merged with D.5 |
| 206-241 | ### 2.6 Pre-LLM composition formalisms | prose 206-221 → TR §1.6; Table 1 at 222-238 stays in MS §2 | 239-241 is the `---` before §3 |
| 242-250 | ## 3. System | MS §3 | 247, 249 repointed to TR |
| 251-259 | ### 3.1 Architecture | MS §3.1 | Figure 1 (new) goes here |
| 260-277 | ### 3.2 The MGL plan language ... | MS §3.2 | |
| 278-287 | ### 3.3 Procedural engines ... | MS §3.3 | |
| 288-300 | ### 3.4 Provider layer ... | MS §3.4 | |
| 301-305 | ### 3.5 Roles and tools ... | MS §3.5 | |
| 306-322 | ### 3.6 Song workspace ... | MS §3.6 | |
| 323-334 | ### 3.7 Evaluation layer ... | MS §3.7 | |
| 335-347 | ### 3.8 Reproduction and export ... | MS §3.8 | |
| 348-374 | ### 3.9 Not implemented | MS §3.9 | holds old Table 2 → Table 3; Table 2 (acceptance flow, new) goes before it |
| 375-376 | ## 4. Method | MS §4 | chronology per block is new text (plan 2.6) |
| 377-386 | ### 4.1 Analysis plans committed before the runs | MS §4.1 | |
| 387-398 | ### 4.2 Build and environment | MS §4.2 | RC1 SLOT B stays here |
| 399-408 | ### 4.3 Briefs and fixtures | MS §4.3 | |
| 409-416 | ### 4.4 Units and statistics | MS §4.4 | |
| 417-430 | ### 4.5 Deviations | MS §4.5 | plan 2.6: short list naming items 1-34 |
| 431-438 | ### 4.6 Execution | MS §4.6 | |
| 439-449 | ## 5. Results | MS §5 | heading text frozen by the drift test; put "offline audit and X8 replay" in the first sentence, not the heading |
| 450-464 | ### 5.1 X1: Determinism | MS §5.1 | |
| 465-481 | ### 5.2 X2: ... | MS §5.2 | Table 3 → Table 4 |
| 482-496 | ### 5.3 X3: Parameter control | MS §5.3 | |
| 497-517 | ### 5.4 X4: Transactional edit safety | MS §5.4 | Table 4 → Table 5 |
| 518-532 | ### 5.5 X5: Roundtrip ... | MS §5.5 | |
| 533-559 | ### 5.6 X6: ... | MS §5.6 | Table 5 → Table 6 |
| 560-572 | ### 5.7 X7: Pareto vs a single score | MS §5.7 | |
| 573-704 | ### 5.8 X8: Recorded LLM-written plans ... | MS §5.8 | Tables 5a, 6, 7 → Tables 7, 8, 9 |
| 705-720 | ### 5.9 Design limits of X1-X7 ... | MS §5.9 | Table 8 → Table 10 |
| 721-732 | ### 5.10 Earlier negative results | MS §5.10 | |
| 733-742 | ### 5.11 Exploratory provider observations ... | MS §5.11 | |
| 743-751 | ### 5.12 Claims-versus-code audit | MS §5.12 | |
| 752-789 | ### 5.13 RC1 exploratory runs (empty slots) | MS §6 | becomes `## 6. Results: RC1 exploratory runs`; 754-758 → 6.1 scope and labels; 760-772 → 6.2 slots C-H; 774-786 → 6.3 disclosures (Table 11) |
| 790-801 | ## 6. Blocked and deferred arms | MS §10.1 | "Arms that did not run" |
| 802-831 | ## 7. Threats to validity | MS §8.1 | 806-807 (RC1 SLOT I) moves to MS §7.2 |
| 832-926 | ### 7.1 Objections from two simulated review waves, and a fact audit | TR §10 | MS keeps one new limitation sentence: all reviews were simulated, AI-assisted passes |
| 927-975 | ## 8. Limitations | MS §8.2 | keep items 1-18 with their numbers (section 5.4) |
| 976-1038 | ## 9. Claims not made | 976-1004 and 1005 first sentence → MS §9; 1005 second sentence to 1038 → TR §9.3 | the notes are evidence for the list, kept in TR |
| 1039-1058 | ## 10. Conclusion | MS §7.1 | "Principal findings"; rewrite to the plan's positive and negative findings side by side |
| 1059-1072 | ### Future work | MS §10.2 | "Planned reruns and deferred tests" |
| 1073-1099 | ## Reproducibility statement and artifact availability | 1073-1084 → MS end; 1085-1099 → TR §11 | CI hash agreement, CRLF fixture hashes, artifact gaps and licence classes go to TR |
| 1100-1112 | ## Ethical considerations | MS end | unchanged |
| 1113-1123 | ## Statement on AI assistance | MS end | 1118 repointed to TR §10 |
| 1124-1250 | ## References | MS end | stays whole; see section 4.3 |
| 1251-1254 | # Appendices | **cut** | the preamble describes the old appendix layout; the TR preface replaces it |
| 1255-1290 | ## Appendix A. Changes after the pinned build | TR §4 | Table A1 → Table T2 |
| 1291-1311 | ## Appendix B. Exploratory provider-run counts | TR §6.11 | merged after G.11 text; Table B1 → Table T10 |
| 1312-1381 | ## Appendix C. Design rationale by component | TR §3 | bold labels C.1-C.4 become headings 3.1-3.4 |
| 1382-1396 | ## Appendix D. Related work in full | TR §1 (intro) | |
| 1397-1460 | ### D.1 What the language model writes | TR §1.1 | with MS 127-162 |
| 1461-1481 | ### D.2 Roles and multiple agents | TR §1.2 | with MS 163-174 |
| 1482-1500 | ### D.3 Edits, transactions and safety | TR §1.3 | with MS 175-193 |
| 1501-1517 | ### D.4 Objective evaluation | TR §1.4 | with MS 194-200 |
| 1518-1524 | ### D.5 Local models and availability | TR §1.5 | with MS 201-205 |
| 1525-1544 | ### D.6 Works considered but not compared | TR §1.6 | with MS 206-221 |
| 1545-1575 | ### D.7 Summary and full table | TR §1.7 | Table D1 → Table T1 |
| 1576-1579 | ## Appendix E. System details at the pinned build | TR §2 (intro) | |
| 1580-1605 | ### E.1 Provenance of counts, repository gate and architecture | TR §2.1 | |
| 1606-1626 | ### E.2 The MGL plan language ... | TR §2.2 | |
| 1627-1639 | ### E.3 Procedural engines ... | TR §2.3 | |
| 1640-1685 | ### E.4 Provider layer ... | TR §2.4 | |
| 1686-1696 | ### E.5 Roles and tools ... | TR §2.5 | |
| 1697-1710 | ### E.6 Song workspace ... | TR §2.6 | |
| 1711-1734 | ### E.7 Evaluation layer ... | TR §2.7 | |
| 1735-1743 | ### E.8 Reproduction and export ... | TR §2.8 | |
| 1744-1747 | ## Appendix F. Method details | TR §5 (intro) | |
| 1748-1768 | ### F.1 Units and statistics | TR §5.1 | |
| 1769-1830 | ### F.2 Deviations (all 22 entries) | TR §5.2 | items 23-34 are not in the manuscript; adding them from `deviations.md` is a separate edit |
| 1831-1840 | ### F.3 Execution | TR §5.3 | |
| 1841-1886 | ### F.4 Analysis plan, build and briefs | TR §5.4 | |
| 1887-1890 | ## Appendix G. Results detail | TR §6 (intro) | |
| 1891-1911 | ### G.1 X1: Determinism ... | TR §6.1 | |
| 1912-1947 | ### G.2 X2: ... | TR §6.2 | Table G2 → T3 |
| 1948-1981 | ### G.3 X3: Parameter control ... | TR §6.3 | |
| 1982-2022 | ### G.4 X4: Transactional edit safety ... | TR §6.4 | Table G4 → T4 |
| 2023-2062 | ### G.5 X5: Roundtrip ... | TR §6.5 | Table G5 → T5 |
| 2063-2105 | ### G.6 X6: ... | TR §6.6 | Table G6 → T6 |
| 2106-2149 | ### G.7 X7: Pareto vs a single score ... | TR §6.7 | |
| 2150-2300 | ### G.8 X8 detail | TR §6.8 | Tables G8a, G8b, G8c → T7, T8, T9 |
| 2301-2338 | ### G.9 Earlier negative results | TR §6.9 | |
| 2339-2369 | ### G.10 Claims-versus-code audit | TR §6.10 | |
| 2370-2399 | ### G.11 Exploratory provider observations ... | TR §6.11 | Appendix B follows it |
| 2400-2420 | ## Appendix H. Blocked and deferred arms | TR §8 | Table H1 → T11 |
| 2421-2424 | ## Appendix I. Threats, limitations and claims in full | TR §9 (intro) | |
| 2425-2426 | ### I.1 Threats to validity | TR §9.1 | |
| 2427-2454 | #### I.1.1 Construct validity | TR §9.1.1 | |
| 2455-2475 | #### I.1.2 Internal validity | TR §9.1.2 | |
| 2476-2488 | #### I.1.3 External validity | TR §9.1.3 | |
| 2489-2496 | #### I.1.4 Conclusion validity | TR §9.1.4 | |
| 2497-2538 | ### I.2 Limitations | TR §9.2 | first-revision list, numbered 1-13; not the MS list |
| 2539-2579 | ### I.3 Claims this paper does not make | TR §9.3 | with MS 1005-1038 |
| 2580-2602 | ### I.4 Future work (first revision) | TR §9.4 | |
| 2603-2629 | ### I.5 Conclusion (first revision) | TR §9.5 | |
| 2630-2635 | ## Appendix J. Verification notes | TR §12 (intro) | rewrite 2632-2634 for the new layout |
| 2636-2647 | ### J.1 Draft status note (first revision header) | **cut** | it marks itself superseded (2645-2646); the MS status box replaces it; text stays in git |
| 2648-2679 | ### J.2 Argument-node tags by passage | TR §12.1 | "Now in" column rewritten (section 5.3) |
| 2680-2706 | ### J.3 Verification and citation notes | TR §12.2 | |
| 2707-2709 | ### J.4 Pass-2 placement of X8 | TR §12.3 | |

---

## 3. Untitled blocks and new text

| HEAD lines | Content | Destination |
|---|---|---|
| 222-238 | Table 1, closest-work comparison (condensed) | MS §2, still Table 1. Plan 2.4 wants it re-cut along the review axes (REV-07); that is a content edit after the split |
| 774-786 | Disclosure table, items 26-34 | MS §6.3, numbered Table 11. Plan section 7 also wants a summary in MS §4.5 |
| 806-807 | RC1 SLOT I | MS §7.2 |
| 1005 (2nd sentence)-1038 | Evidence notes behind the claims list | TR §9.3, after the first-revision list |
| 1085-1099 | CI hash agreement, CRLF fixture hashes, artifact gaps, licence classes | TR §11 |
| new | Evidence-label table (plan 2.1) | MS §1 |
| new | Short named-prior-art paragraph (M6(GPT)3, SeraEdit, ComposerX, MuseCoco, StruSpec), drawn from 108-110, 140, 144-148, 154-155, 178-179, 217-220 | MS §2 |
| new | Figure 1 architecture; Table 2 acceptance flow (plan sections 4, 5) | MS §3 |
| new | §7.2 per-step paragraphs, §7.3 alternative explanations (plan 2.9) | MS §7 |
| new | §10.3 candidate questions (from `candidate-studies.md`) | MS §10 |
| new | TR preface (status banner, relation to MS, numbering note) | TR top |
| new | TR §7 RC1 entry detail and historical grades (empty slots) | TR §7 |

---

## 4. Constraints that the split must not break

### 4.1 Drift test (`tests/r6/paper/drift/drift.cpp`, CTest `governance.r6_drift_{clean,planted,unmarked}`)

The test reads `docs/lab/paper/manuscript.md` read-only and builds fixture manuscripts from it. It requires:

1. **Path.** The manuscript stays at `docs/lab/paper/manuscript.md` (drift.cpp:692). The same path is hard-coded in
   `tools/evidence/tables.h:18` (`kManuscriptFile`), `scripts/experiments/citations.py`, `tests/r6/release/` and
   `docs/lab/paper/tools/reread_audit.py`. Do not rename it or split it into `manuscript-*.md`.
2. **The heading `## 5. Results`, exactly.** One line must equal `## 5. Results` with nothing after it: DRF-026 checks
   for `\n## 5. Results\n` (drift.cpp:703), and `fixtureLines` (drift.cpp:182) throws if no line equals it, which fails
   DRF-027 and every case. The fixture's results block is inserted right after that line. So the new §5 heading cannot
   carry a subtitle. RC1 §6 must not reuse that exact text.
3. **No r6 markers in the real manuscript.** DRF-017 (drift.cpp:638-643) runs the drift check on the real file and
   expects outcome `clean`, coverage `{marked 0, ratio 0, total 0}` and the single warning
   `no r6 marker in the manuscript`. Any `<!-- r6:table ... -->`, `<!-- r6:num E-NN/field -->`,
   `<!-- r6:results-section -->` or `<!-- /r6:results-section -->` line in `manuscript.md` fails it. An unknown table or
   number id would also make the tool exit 3. A real `<!-- r6:results-section -->` line would also confuse `regions()`,
   which takes the first such line (drift.cpp:223). This binds RC1 slot filling: numbers go in as plain text, or
   engineering changes DRF-017 first (a Round 8 item, not a research edit).
4. **Region counts on the fixture.** DRF-003 expects `{"numbers": 19, "tables": 2}` and DRF-004 no warnings on the
   fixture. Both hold only if the real manuscript adds no markers (point 3).
5. **At least three lines.** DRF-016 inserts a line at index 2. Trivially met.
6. **Speed.** DRF-012 requires the 320-manuscript planted study to finish in under 60 s. A shorter manuscript only helps
   (MS drops from 2,709 to about 1,010 lines plus new text).
7. **Golden report.** `report-golden.json` holds counts only (40 planted, 40 detected, 0 misplaced, 0 alarms per
   class). It does not depend on manuscript text as long as detection stays perfect. No golden update is needed for the
   split.
8. **Headings end a results section.** The drift tool closes a results section at any heading line
   (`tables.cpp:619-624`). The fixture block contains no heading, so the split does not matter here; noted for any later
   real results section.

`technical-report.md` is read by no test, tool or script today (checked: `tests`, `tools`, `scripts`, `cmake`). It
carries no drift constraint.

### 4.2 r6 markers that must stay in the manuscript

None. At HEAD the manuscript has **0** `r6:` markers and **0** HTML comments. Point 3 above requires it to stay at 0.

### 4.3 `[@key]` citations and identifiers

- At HEAD the manuscript has **0** `[@key]` citations and **0** `\cite{}` commands. Text citations are author-year.
- `scripts/experiments/citations.py keys` (CTest `governance.r6_citations_keys`, `test_real_paper_identifiers`) reads
  **only** `manuscript.md` for DOIs, arXiv ids and `[@key]` groups. At HEAD the identifiers sit on 111 reference-list
  lines (of 1129-1247) and on two appendix lines: 1392 (`doi:10.5281/zenodo.23117392`, the SeraEdit deposit) and 2704
  (`arxiv:2604.02460`, `arxiv:2601.12307`, C04-R1 contrary entries; both in `sources.json`, not in
  `bibliography.bib`).
- **Rule:** keep the whole References list (1124-1247) in the manuscript, unpruned, including works cited only in TR
  text. TR cites author-year against it and has no reference list of its own.
- Moving 1392 and 2704 to TR takes three identifiers out of the `keys` check. The test passes either way (it asserts
  the check's own verdict), but the identifier counts printed for the real paper change. To keep them checked, ask
  engineering (Round 8) to add `technical-report.md` to the `keys` input, or quote those three identifiers in the
  matching MS reference entries.
- `docs/lab/paper/tools/reread_audit.py` reads the manuscript at the manifest pin through `git show`, so the split does
  not change its results.

---

## 5. Cross-references to renumber

### 5.1 Renumbering rules (old target → new target)

| Old target | New target |
|---|---|
| Section 1, 3.x, 4.x, 5.1-5.12, 9 | unchanged in MS |
| Section 2 | MS §2 (summary); where the detail is meant, "MS §2 and TR §1" |
| Section 2.1, 2.2, 2.6 | TR §1.1, §1.2, §1.6 |
| Section 5.13 | MS §6 |
| Section 6 (blocked arms) | MS §10.1 |
| Section 7 (threats) | MS §8.1 |
| Section 7.1 | TR §10 |
| Section 8 | MS §8 (list in §8.2) |
| Section 10 (conclusion) | MS §7.1 |
| Appendix A; Table A1 | TR §4; Table T2 |
| Appendix B; Table B1 | TR §6.11; Table T10 |
| Appendix C, C.1-C.4 | TR §3, §3.1-3.4 |
| Appendix D, D.1-D.7; Table D1 | TR §1, §1.1-1.7; Table T1 |
| Appendix E, E.1-E.8 | TR §2, §2.1-2.8 |
| Appendix F, F.1-F.4 | TR §5, §5.1-5.4 |
| Appendix G, G.1-G.11 | TR §6, §6.1-6.11 |
| Tables G2, G4, G5, G6, G8a, G8b, G8c | Tables T3, T4, T5, T6, T7, T8, T9 |
| Appendix H; Table H1 | TR §8; Table T11 |
| Appendix I, I.1 (I.1.1-I.1.4), I.2-I.5 | TR §9, §9.1 (9.1.1-9.1.4), §9.2-9.5 |
| Appendix J, J.2, J.3, J.4 | TR §12, §12.1, §12.2, §12.3 |
| MS tables 1, 2, 3, 4, 5, 5a, 6, 7, 8 | Tables 1, 3, 4, 5, 6, 7, 8, 9, 10 (new Table 2 = acceptance flow; new Table 11 = RC1 disclosures; new Figure 1) |
| "reproducibility statement" (as the home of CI, CRLF and artifact-gap text) | TR §11 |

The plan names the acceptance flow "Table 1" and the X8 denominator flow "Table 2". Numbered by order of appearance,
they become Table 2 and Table 7, because closest-work Table 1 (MS §2) comes first. Reversible lead decision; the plan's
Table 2 rows (no repair 48, one 77, two 58, replayed 183, scored 176) replace the rows of old Table 5a in a later
content edit. TR tables take a `T` prefix so they never collide with MS numbers.

Inside TR, every reference to a manuscript place gets the "MS" (or "manuscript") prefix, for example "(manuscript
Section 3.4)".

### 5.2 Every reference, by line

Lines that stay in the manuscript:

| Line | Old | New |
|---|---|---|
| 12 | Section 9 | unchanged |
| 30 | Section 5.8 | unchanged |
| 41 | Section 5.13 | Section 6 |
| 50, 53 | Section 2 | unchanged |
| 76 | Section 5.13; Section 9 | Section 6; unchanged |
| 94 | Sections 6 and 9 | Sections 9 and 10 |
| 98, 99, 102, 107, 108 | Sections 3, 5.12, 5.8, 5.9, 5.10, 2 | unchanged |
| 122 | Appendix D; "the full Table 1" | technical report Section 1; Table T1 |
| 123 | Table 1 | unchanged |
| 125 | Section 3.8 | unchanged |
| 223 | Table D1 (Table 1 caption) | Table T1 in the technical report |
| 247 | Appendix A | technical report Section 4 |
| 249 | Appendix E | technical report Section 2 |
| 276 | Appendix C.1 | TR §3.1 |
| 285 | Appendix C.2 | TR §3.2 |
| 299 | Appendices C.3 and E.4 | TR §3.3 and §2.4 |
| 317, 320 | Appendix C.4 | TR §3.4 |
| 353 | Table 2 (caption) | Table 3 |
| 360 | Appendix B | TR §6.11 (Table T10) |
| 371 | Appendix A | TR §4 |
| 384 | Sections 5.8, 4.5 | unchanged |
| 405, 407 | Sections 5.2, 5.8 | unchanged |
| 415 | Appendix F.1 | TR §5.1 |
| 424 | Appendix F.2 | TR §5.2 |
| 428 | Section 5.13 | Section 6 |
| 435 | Section 5.8 | unchanged |
| 442 | Appendix G | TR §6 |
| 447 | Section 5.9 | unchanged |
| 467 | Table 3; Appendix G.2 | Table 4; TR §6.2 (Table T3) |
| 494 | Appendix G.3 | TR §6.3 |
| 503 | Table 4 | Table 5 |
| 530, 531 | Appendix G.5 | TR §6.5 |
| 539 | Table 5; Appendix G.6 | Table 6; TR §6.6 (Table T6) |
| 557 | Section 7 | Section 8.1 |
| 577, 579 | Sections 5.10, 3.1 | unchanged |
| 599 | Table 5a | Table 7 |
| 618, 626 | Appendix G.8 | TR §6.8 |
| 636 | Table 6 | Table 8 |
| 664 | Table 7; Appendix G.8 | Table 9; TR §6.8 |
| 684 | Appendix G.8 | TR §6.8 |
| 691 | Appendix G.8, Table G8c | TR §6.8, Table T9 |
| 703 | Sections 7 and 8 | Section 8 (8.1 threats, 8.2 limitations) |
| 707, 709 | Table 8 | Table 10 |
| 731 | Appendix G.9 | TR §6.9 |
| 736 | Appendix B | TR §6.11 |
| 749 | Appendix A | TR §4 |
| 750 | Appendix G.10 | TR §6.10 |
| 752 | heading `### 5.13 RC1 exploratory runs (empty slots)` | `## 6. Results: RC1 exploratory runs` |
| 792 (now §10.1) | Appendix H, Table H1 | TR §8, Table T11 |
| 804 (now §8.1) | Appendix I.1; Section 5.8 | TR §9.1; unchanged |
| 929 | Appendix I.2 | TR §9.2 |
| 932 | Section 5.8 | unchanged |
| 938 | Appendix I.2 | TR §9.2 |
| 942 | Appendix E.1; Appendix C | TR §2.1; TR §3 |
| 966, 971 | Sections 3.8, 5.8 | unchanged |
| 1063 (now §10.2) | Table 8 | Table 10 |
| 1077, 1103, 1104, 1110, 1111 | Sections 4.2, 3.4, 3.6, 9, 8 | unchanged |
| 1118 | "simulated review panel of Section 7.1" | technical report Section 10 |
| 1127 | Appendix J.3 | TR §12.2 |

Lines that move to TR (manuscript targets get the "manuscript" prefix):

| Line | Old | New |
|---|---|---|
| 203 | Table D1; Section 3.4 | Table T1; manuscript §3.4 |
| 218 | Table 1 | manuscript Table 1 |
| 846 | Section 2.1 | TR §1.1 |
| 850 | Appendix C.1 | TR §3.1 |
| 851, 871, 914 | Section 9 | manuscript §9 |
| 855 | Section 5.7 | manuscript §5.7 |
| 856 | Table 8 | manuscript Table 10 |
| 861 | Section 5.1; limitation 10 | manuscript §5.1; manuscript limitation 10 |
| 864 | Section 3.6; limitation 11 | manuscript §3.6; manuscript limitation 11 |
| 866, 869 | Section 3.4 | manuscript §3.4 |
| 868, 914 | Section 3.8 | manuscript §3.8 |
| 869 | Appendix C.3 | TR §3.3 |
| 871 | limitation 9 | manuscript limitation 9 |
| 873 | Section 2 | manuscript §2 and TR §1 |
| 902 | Section 3.2 | manuscript §3.2 |
| 903 | Sections 5.5 and 5.8 | manuscript §§5.5 and 5.8 |
| 906 | Section 5.8 | manuscript §5.8 |
| 908 | limitations 13, 14 | manuscript limitations 13, 14 |
| 911 | (reproducibility statement) | TR §11 |
| 917 | Sections 2, 3.6; Appendix G.3 | manuscript §2 and TR §1, manuscript §3.6; TR §6.3 |
| 1008 | Table 1 | manuscript Table 1 |
| 1257, 2368 | Section 3 | manuscript §3 |
| 1259 | Section 5.12; Appendix G.10 | manuscript §5.12; TR §6.10 |
| 1264, 2365 | Table A1 | Table T2 |
| 1268, 1269, 1278, 1286 | Section 3.4 | manuscript §3.4 |
| 1270 | Section 3.6 | manuscript §3.6 |
| 1271 | Section 3.2 | manuscript §3.2 |
| 1272 | Section 3.7 | manuscript §3.7 |
| 1273 | Appendix G.9 | TR §6.9 |
| 1274 | Section 3.3 | manuscript §3.3 |
| 1275 | Appendix I.1.1 | TR §9.1.1 |
| 1276 | Section 5.11 | manuscript §5.11 |
| 1277 | Section 3.9 | manuscript §3.9 |
| 1278 | Appendix E.4 | TR §2.4 |
| 1279 | Section 3.8 | manuscript §3.8 |
| 1280 | Appendix G.10 | TR §6.10 |
| 1281 | Appendices G.9, G.10 | TR §§6.9, 6.10 |
| 1282 | Sections 3.8, 5.5 | manuscript §§3.8, 5.5 |
| 1283 | Section 5.8; Appendix G.8 | manuscript §5.8; TR §6.8 |
| 1284 | Sections 3.2, 3.7, 5.3, 5.6 | manuscript §§3.2, 3.7, 5.3, 5.6 |
| 1285 | Sections 5.5, 5.8 | manuscript §§5.5, 5.8 |
| 1287, 1288 | (reproducibility statement) | TR §11 |
| 1289 | limitation 10 (twice); Section 5.1 | manuscript limitation 10; manuscript §5.1 |
| 1293 | Table B1; Section 5.11 | Table T10; manuscript §5.11 |
| 1314 | Section 3 | manuscript §3 |
| 1317, 1340, 1350, 1367 | bold labels C.1-C.4 | headings 3.1-3.4 |
| 1319, 1323, 1624 | Section 2.1 | TR §1.1 |
| 1384 | Section 2 | manuscript §2 |
| 1452 | "§2.2" | **no change**: SeraEdit's own section |
| 1459, 1480 | Section 6 | manuscript §10.1 |
| 1465 | "its Table 2" | **no change**: CoComposer's table |
| 1497 | Section 8 | manuscript §8 |
| 1547 | Table D1 | Table T1 |
| 1554 | Table D1; Table 1; Section 2 | Table T1; manuscript Table 1; manuscript §2 |
| 1578 | Section 3 | manuscript §3 |
| 1590 | Section 8 | manuscript §8 (limitation 8) |
| 1619 | Section 5.5 | manuscript §5.5 |
| 1625 | Appendix C.1 | TR §3.1 |
| 1633, 1638 | Section 5.3 | manuscript §5.3 |
| 1637 | Appendix C.2 | TR §3.2 |
| 1683, 2696 | Appendix C.3 | TR §3.3 |
| 1695, 1944, 2419 | Section 5.11 | manuscript §5.11 |
| 1705, 1708 | Appendix C.4 | TR §3.4 |
| 1715 | Appendix F.2 | TR §5.2 |
| 1721 | Section 5.12 | manuscript §5.12 |
| 1746 | Section 4 | manuscript §4 |
| 1783 | "see 4.2" | manuscript §4.2 |
| 1798 | Section 4.1 | manuscript §4.1 |
| 1810 | Section 5.4 | manuscript §5.4 |
| 1814, 1946, 2319, 2348, 2364, 2374, 2412, 2413, 2453 | Appendix A | TR §4 |
| 1816 | Section 4.2 | manuscript §4.2 |
| 1824, 1910 | Section 3.4 | manuscript §3.4 |
| 1828, 1829 | Appendix G.8 | TR §6.8 |
| 1838 | Sections 5.2, 5.3, 5.5 and 5.7 | manuscript §§5.2, 5.3, 5.5, 5.7 |
| 1850 | Section 4.5 | manuscript §4.5 |
| 1875, 2113, 2460 | Section 5.2 | manuscript §5.2 |
| 1889 | Sections 5.1-5.7 | manuscript §§5.1-5.7 |
| 1914 | Table G2 | Table T3 |
| 1929 | Appendix I.1.1 | TR §9.1.1 |
| 1989 | Table G4 | Table T4 |
| 2029 | Section 3.8 | manuscript §3.8 |
| 2033 | Table G5 | Table T5 |
| 2070 | Table G6 | Table T6 |
| 2214, 2236, 2268 | Tables G8a, G8b, G8c | Tables T7, T8, T9 |
| 2299, 2483, 2709 | Section 5.8 | manuscript §5.8 |
| 2376 | Appendix B (Table B1) | "below" in TR §6.11 (Table T10) |
| 2405 | Table H1 | Table T11 |
| 2423 | Sections 7-9 | manuscript Sections 8-9 |
| 2467 | Section 5.4 | manuscript §5.4 |
| 2472 | Section 5.6 | manuscript §5.6 |
| 2482 | Section 4.3 | manuscript §4.3 |
| 2541, 2543 | Table 1 | manuscript Table 1 |
| 2553 | "CoComposer's Table 2" | **no change**: external |
| 2559 | Section 2 | manuscript §2 and TR §1 |
| 2632-2634 | "Appendices C-I", "Appendix C" | TR Sections 1-3, 5, 6, 8 and 9; TR §3 |
| 2652-2678 | J.2 "Now in" column (27 rows) | rewrite, see 5.3 |
| 2685 | Section 2; Table 1 | manuscript §2; manuscript Table 1 |
| 2687 | Appendix G.7; Section 2.6 | TR §6.7; TR §1.6 |
| 2691 | Section 5.1; Appendix G.1 | manuscript §5.1; TR §6.1 |
| 2693 | Section 2.2 and Appendix D.2 | TR §1.2 (one place after the merge) |
| 2694 | Appendices C.3 and E.4 | TR §§3.3, 2.4 |
| 2709 | Appendix G.8 | TR §6.8 |

Cut lines carry references that vanish with them: 1253 (Appendices C-I, J, Section 5.8, Appendix G.8).

### 5.3 J.2 table (2650-2678): new "Now in" column

Column 1 keeps the first-revision headings as historical labels. Column 2 changes as follows.

| First-revision passage | Now in (HEAD) | Now in (after split) |
|---|---|---|
| 2.1, 2.2, 2.4 | Section 2; Appendix D.1 / D.2 / D.4 | MS §2; TR §1.1 / §1.2 / §1.4 |
| 3.2, 3.3, 3.4, 3.6, 3.7, 3.8 | Section 3.x; Appendix E.x | MS §3.x; TR §2.x (same x) |
| 5.1-5.7 | Section 5.x; Appendix G.x | MS §5.x; TR §6.x (same x) |
| 5.8 Earlier negative results | Section 5.10; Appendix G.9 | MS §5.10; TR §6.9 |
| 5.9 Exploratory provider observations | Section 5.11; Appendix G.11 | MS §5.11; TR §6.11 |
| 6. Blocked | Section 6; Appendix H | MS §10.1; TR §8 |
| 7.1 Construct validity | Section 7; Appendix I.1 | MS §8.1; TR §9.1 |
| 8. Limitations | Section 8; Appendix I.2 | MS §8.2; TR §9.2 |
| 9. Claims | Section 9; Appendix I.3 | MS §9; TR §9.3 |
| 10. Conclusion | Section 10; Appendix I.5 | MS §7.1; TR §9.5 |
| Appendix C.1-C.4 | C.1-C.4 | TR §3.1-3.4 |

The J.3 bullets at 2704-2705 start with first-revision headings ("2.2 Roles ...", "5.8 Earlier negative results").
Keep them and add "(first revision)".

### 5.4 Numbers that are not renumbered

- **Limitations 1-18 (MS §8.2).** Six references use them (861, 864, 871, 908 twice, 1289), all moving to TR. Keep the
  numbers stable. When plan 2.10 merges `v2/limitations-prerun.md` and `rev11-limitations-register.md`, append new
  items from 19 on (RC1 SLOT J stays item 18). If the list is reordered instead, those six references change.
- **Deviation items 1-34**, claims-versus-code audit items 1-25, claim ids C01-C20 and reason ids, RQ ids, experiment
  ids X1-X8 and E-NN, and RC1 slot letters A-J. These are registered or external identifiers.
- **External section and table numbers**: 1452 (SeraEdit §2.2), 1465 and 2553 (CoComposer Table 2).
- **TR §9.2 first-revision limitations 1-13** are a separate list from MS §8.2. Refer to them as "first-revision
  limitation N" if ever cited.

---

## 6. `technical-report.md` outline (headings only, with source ranges)

All ranges are HEAD lines of `docs/lab/paper/manuscript.md`. Text moves unchanged except for the reference renumbering
of section 5 and the heading levels below.

```
# MidiGenesis RC1: technical report (companion to the internal RC1 report)
    new: banner "Internal RC1 exploratory research - not for submission"; status as manuscript 8-12;
    relation to the manuscript; numbering note (T-tables; "manuscript Section N"); references live in the manuscript

## 1. Related work in full                                  1384-1396
### 1.1 What the language model writes                      1397-1460 + 127-162 (MusicConstraintBench, Fernandes and C. Dai
                                                             are already in D.1;
                                                             add 149-155 PAL, Logic-LM, grammar-constrained decoding,
                                                             LLM-Modulo; 159-161 MusiChat)
### 1.2 Roles and multiple agents                           1461-1481 + 163-174 (add 169-172 C.-H. Yang, Sajjadi
                                                             Mohammadabadi)
### 1.3 Edits, transactions, safety and co-creation         1482-1500 + 175-193 (add 180-184 RevGuard; 186-192
                                                             human-AI co-creation)
### 1.4 Objective evaluation                                1501-1517 + 194-200
### 1.5 Local models and availability                       1518-1524 + 201-205
### 1.6 Pre-LLM formalisms and works not compared           1525-1544 + 206-221 (add 210-217 Strasheela, Pachet and
                                                             Roy, Impro-Visor, Euterpea)
### 1.7 Full comparison table (Table T1)                    1545-1575

## 2. System details at the pinned build                    1576-1579
### 2.1 Provenance of counts, repository gate and architecture   1580-1605
### 2.2 The MGL plan language                               1606-1626
### 2.3 Procedural engines                                  1627-1639
### 2.4 Provider layer                                      1640-1685
### 2.5 Roles and tools                                     1686-1696
### 2.6 Song workspace                                      1697-1710
### 2.7 Evaluation layer                                    1711-1734
### 2.8 Reproduction and export                             1735-1743

## 3. Design rationale by component                         1312-1316
### 3.1 Plan language                                       1317-1339
### 3.2 Engines                                             1340-1349
### 3.3 Provider layer                                      1350-1366
### 3.4 Workspace                                           1367-1381

## 4. Changes after the pinned build (Table T2)             1255-1290

## 5. Method details                                        1744-1747
### 5.1 Units and statistics                                1748-1768
### 5.2 Deviations 1-22                                     1769-1830
### 5.3 Execution                                           1831-1840
### 5.4 Analysis plan, build and briefs                     1841-1886

## 6. Results detail: offline audit and X8                  1887-1890
### 6.1 X1: Determinism                                     1891-1911
### 6.2 X2: Brief-constraint adherence (Table T3)           1912-1947
### 6.3 X3: Parameter control                               1948-1981
### 6.4 X4: Transactional edit safety (Table T4)            1982-2022
### 6.5 X5: Roundtrip compile, decompile, compile (Table T5) 2023-2062
### 6.6 X6: Metric behaviour under perturbations (Table T6) 2063-2105
### 6.7 X7: Pareto vs a single score                        2106-2149
### 6.8 X8 detail (Tables T7, T8, T9)                       2150-2300
### 6.9 Earlier negative results                            2301-2338
### 6.10 Claims-versus-code audit                           2339-2369
### 6.11 Exploratory provider observations (Table T10)      2370-2399 + 1291-1311

## 7. RC1 entry detail                                      new, empty slots; no manuscript source
### 7.1 Per-entry detail                                    new slot (from the RC1 run inventory, after the runs)
### 7.2 Historical grades under v2/decision-rules.md        new slot (plan 8 item 1; not in the main text)

## 8. Blocked and deferred arms (Table T11)                 2400-2420

## 9. Threats, limitations and claims in full               2421-2424
### 9.1 Threats to validity                                 2425-2426
#### 9.1.1 Construct validity                               2427-2454
#### 9.1.2 Internal validity                                2455-2475
#### 9.1.3 External validity                                2476-2488
#### 9.1.4 Conclusion validity                              2489-2496
### 9.2 Limitations (first revision)                        2497-2538
### 9.3 Claims not made: first-revision list and evidence notes   2539-2579 + 1005 (second sentence)-1038
### 9.4 Future work (first revision)                        2580-2602
### 9.5 Conclusion (first revision)                         2603-2629

## 10. Simulated review waves and fact audit                832-926

## 11. Reproducibility and artifact detail                  1085-1099

## 12. Verification notes                                   2630-2635 (intro rewritten)
### 12.1 Argument-node tags by passage                      2648-2679
### 12.2 Verification and citation notes                   2680-2706
### 12.3 Pass-2 placement of X8                             2707-2709
```

Coverage check. Every HEAD line 1-2709 has one home: MS (1-126, 222-238, 239-831 less 806-807 re-homed in MS,
927-1005 first sentence, 1039-1084, 1100-1250), TR (127-221, 832-926, 1005 second sentence-1038, 1085-1099,
1255-2635, 2648-2709) or cut (1251-1254, 2636-2647). The MS falls to about 1,010 lines before new text; TR is about
1,680 lines.

Other inputs the plan sends to TR, outside this map (not manuscript lines): `novelty-matrix.md`, `baseline.md`,
`exp/x8-results.md`, `v2/decision-rules.md`, `v2/regrade-worksheet.*`, `v2/sections-5-7-draft.md`, `mcp-trial.md`
(plan 6.2); `power-recheck.md`, `oracle-independence.md`, `theory-definitions/`, `rev11-limitations-register.md`,
`rev12-metric-validity.md` (`lab-consolidation-map.md`). Each needs its own placement under the outline above.

---

## 7. Lead decisions in this map (reversible)

1. MS §2 keeps only its intro, one new prior-art paragraph and Table 1; all of 2.1-2.6 merges into TR §1 with
   Appendix D, because several 2.x passages (MusiChat, RevGuard, co-creation, C.-H. Yang, Sajjadi Mohammadabadi,
   PAL/Logic-LM, Strasheela) exist nowhere in D.
2. Old threats to validity become MS §8.1; MS §8 keeps its heading `## 8. Limitations`.
3. Old Conclusion becomes MS §7.1; old blocked arms and Future work become MS §10.1 and §10.2.
4. The review-wave record (old 7.1) goes to TR §10 now, and later into `reviews.md` when that merge runs.
5. Tables are numbered by order of appearance (section 5.1); TR tables use a `T` prefix.
6. Only two pieces are cut: the `# Appendices` preamble and J.1, both superseded and kept in git.
7. The References list stays whole in the manuscript, the only file the citation check reads.
