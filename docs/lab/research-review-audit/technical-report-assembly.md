# REV-16: technical-report assembly log

Research, 2026-12-09 (EST). Log of the first draft of `docs/lab/paper/technical-report.md`, assembled from
`docs/lab/paper/manuscript.md` by the split map [rev16-split-map.md](rev16-split-map.md) (commit a20ebd4bc).
`manuscript.md` was not edited; the split of the manuscript itself is a later, single commit.

## 1. Input check

- `manuscript.md` sha256 `bc702df7e3158e926ffe9c95874e3d4c8c15f6a93f12a8a27a274dd6d32bb6e4`, equal to the map's value;
  2,709 lines; all 107 headings sit at the line numbers the map gives.
- The map's hash is of the **CRLF working copy** (this Windows checkout, `core.autocrlf=true`), not of the git blob,
  which is LF (`git show HEAD:docs/lab/paper/manuscript.md | sha256sum` gives
  `eebc5849813d80e00c448df394c86739c491a8708a2f59c324ecec58555e2c27`). A check on another checkout should compare
  the blob hash, or normalise line endings first. The draft is written with LF line endings.

## 2. Result

`technical-report.md`: 1,747 lines, 61 headings (title plus 60 section headings in the map's 12-section outline and
order). The text is the manuscript text verbatim except for the reference renumbering listed in section 4 and the
changes listed in section 5. A line-by-line check found every non-blank, non-heading source line of the moved ranges
in the draft (1,399 lines), after the substitutions, except the three intro lines of old Appendix J (2632-2634),
which the map asks to rewrite.

Cut, as the map says: 1251-1254 (`# Appendices` and its preamble) and 2636-2647 (J.1). Left in the manuscript, as the
map says: the 1005 first sentence and 1085's opening fragment ("same-machine repeatability."), which close
manuscript sentences.

## 3. Line counts per section

Body lines exclude the heading line and the blank line after it; leading and trailing blank lines and trailing `---`
separators of each source block are dropped. Sources are HEAD lines of `manuscript.md`; a heading line in the source
is replaced by the new heading and is not counted.

| Section | Source lines | Body lines |
|---|---|---|
| 1. Related work in full | 1384-1396 | 12 |
| 1.1 What the language model writes | 1398-1460 + 128-162 | 97 |
| 1.2 Roles and multiple agents | 1462-1481 + 164-174 | 30 |
| 1.3 Edits, transactions, safety and co-creation | 1483-1500 + 176-193 | 35 |
| 1.4 Objective evaluation | 1502-1517 + 195-200 | 21 |
| 1.5 Local models and availability | 1519-1524 + 202-205 | 9 |
| 1.6 Pre-LLM formalisms and works not compared | 1526-1544 + 207-221 | 33 |
| 1.7 Full comparison table (Table T1) | 1546-1575 | 28 |
| 2. System details at the pinned build | 1577-1579 | 1 |
| 2.1 Provenance of counts, repository gate and architecture | 1581-1605 | 23 |
| 2.2 The MGL plan language (implemented, tested-repo, tested-X1, tested-X5, tested-X8) | 1607-1626 | 18 |
| 2.3 Procedural engines (implemented, tested-X1, tested-X3) | 1628-1639 | 10 |
| 2.4 Provider layer (implemented, tested-repo, observed) | 1641-1685 | 43 |
| 2.5 Roles and tools (implemented, tested-repo, observed) | 1687-1696 | 8 |
| 2.6 Song workspace (implemented, tested-repo, tested-X4) | 1698-1710 | 11 |
| 2.7 Evaluation layer (implemented, tested-repo, tested-X6, tested-X7) | 1712-1734 | 21 |
| 2.8 Reproduction and export (implemented, tested-repo, observed, tested-X1) | 1736-1743 | 6 |
| 3. Design rationale by component | 1313-1316 | 2 |
| 3.1 Plan language | 1317-1339 (bold label C.1 to heading) | 22 |
| 3.2 Engines | 1340-1349 (bold label C.2 to heading) | 9 |
| 3.3 Provider layer | 1350-1366 (bold label C.3 to heading) | 16 |
| 3.4 Workspace | 1367-1381 (bold label C.4 to heading) | 14 |
| 4. Changes after the pinned build (Table T2) | 1256-1290 | 33 |
| 5. Method details | 1745-1747 | 1 |
| 5.1 Units and statistics | 1749-1768 | 18 |
| 5.2 Deviations (all 22 entries) | 1770-1830 | 59 |
| 5.3 Execution | 1832-1840 | 7 |
| 5.4 Analysis plan, build and briefs | 1842-1886 | 43 |
| 6. Results detail: offline audit and X8 | 1888-1890 | 1 |
| 6.1 X1: Determinism (RQ20, RQ01, RQ03) | 1892-1911 | 18 |
| 6.2 X2: Brief-constraint adherence, prose vs structured (RQ01, RQ17; offline path) | 1913-1947 | 33 |
| 6.3 X3: Parameter control (RQ16, RQ03) | 1949-1981 | 31 |
| 6.4 X4: Transactional edit safety (RQ07) | 1983-2022 | 38 |
| 6.5 X5: Roundtrip compile → decompile → compile (RQ08) | 2024-2062 | 37 |
| 6.6 X6: Metric behaviour under predeclared perturbations (RQ13) | 2064-2105 | 40 |
| 6.7 X7: Pareto vs a single score (RQ14) | 2107-2149 | 41 |
| 6.8 X8 detail | 2151-2300 | 148 |
| 6.9 Earlier negative results | 2302-2338 | 35 |
| 6.10 Claims-versus-code audit | 2340-2369 | 28 |
| 6.11 Exploratory provider observations (Table T10) | 2371-2399 + 1292-1311 | 48 |
| 7. RC1 entry detail | new (empty slot) | 1 |
| 7.1 Per-entry detail | new (empty slot) | 1 |
| 7.2 Historical grades under v2/decision-rules.md | new (empty slot) | 1 |
| 8. Blocked and deferred arms (Table T11) | 2401-2420 | 18 |
| 9. Threats, limitations and claims in full | 2422-2424 | 1 |
| 9.1 Threats to validity | 2426 (blank only) | 0 |
| 9.1.1 Construct validity | 2428-2454 | 25 |
| 9.1.2 Internal validity | 2456-2475 | 18 |
| 9.1.3 External validity | 2477-2488 | 10 |
| 9.1.4 Conclusion validity | 2490-2496 | 5 |
| 9.2 Limitations (first revision) | 2498-2538 | 39 |
| 9.3 Claims not made: first-revision list and evidence notes | 2540-2579 + 1005 (second sentence)-1038 | 72 |
| 9.4 Future work (first revision) | 2581-2602 | 20 |
| 9.5 Conclusion (first revision) | 2604-2629 | 24 |
| 10. Simulated review waves and fact audit | 833-926 | 90 |
| 11. Reproducibility and artifact detail | 1085 (from "Continuous-integration")-1099 | 14 |
| 12. Verification notes | new (rewrite of 2632-2634) | 5 |
| 12.1 Argument-node tags by passage | 2649-2679 | 29 |
| 12.2 Verification and citation notes | 2681-2706 | 24 |
| 12.3 Pass-2 placement of X8 | 2708-2709 | 1 |

Header (banner, title, status, numbering note): 20 lines. Section bodies: 1,526 lines. The rest are headings, the
blank lines around them and one `---` before each top-level section.

## 4. Every cross-reference rewritten (167 entries on 160 source lines; 4 of them are the C.1-C.4 label-to-heading changes)

Convention used: inside the technical report an unprefixed "Section N" or "Table TN" is a place in the report; a
manuscript place carries the prefix "manuscript" ("Manuscript" at a sentence start), as the map's section 5.1 asks.
The map's shorthand "TR §x" is written "Section x"; "MS §x" is written "manuscript Section x". The header states this
rule.

| HEAD line | Old text | New text |
|---|---|---|
| 203 | (Table D1) | (Table T1) |
| 203 | captured, Section 3.4) | captured, manuscript Section 3.4) |
| 218 | systems of Table 1, | systems of manuscript Table 1, |
| 846 | (Section 2.1) | (Section 1.1) |
| 850 | (Appendix C.1) | (Section 3.1) |
| 851 | (Section 9) | (manuscript Section 9) |
| 855 | (Section 5.7) | (manuscript Section 5.7) |
| 856 | (Table 8) | (manuscript Table 10) |
| 861 | (Section 5.1, limitation 10) | (manuscript Section 5.1, manuscript limitation 10) |
| 864 | (Section 3.6, limitation 11) | (manuscript Section 3.6, manuscript limitation 11) |
| 866 | (Section 3.4) | (manuscript Section 3.4) |
| 868 | (Section 3.8) | (manuscript Section 3.8) |
| 869 | (Section 3.4, Appendix C.3) | (manuscript Section 3.4, Section 3.3) |
| 871 | (Section 9) | (manuscript Section 9) |
| 871 | (limitation 9) | (manuscript limitation 9) |
| 873 | Added to Section 2. | Added to manuscript Section 2 and Section 1. |
| 902 | (Section 3.2) | (manuscript Section 3.2) |
| 903 | (Abstract, Sections 5.5 and 5.8) | (manuscript Abstract, Sections 5.5 and 5.8) |
| 906 | (Section 5.8) | (manuscript Section 5.8) |
| 908 | (limitation 13) | (manuscript limitation 13) |
| 908 | (limitation 14) | (manuscript limitation 14) |
| 911 | (reproducibility statement) | (Section 11) |
| 914 | (Sections 3.8, 9, Ethical considerations) | (manuscript Sections 3.8, 9, Ethical considerations) |
| 917 | (Sections 2, 3.6, Appendix G.3) | (manuscript Sections 2 and 3.6; Sections 1 and 6.3) |
| 1008 | system in Table 1. | system in manuscript Table 1. |
| 1257 | which Section 3 describes | which manuscript Section 3 describes |
| 1259 | (Section 5.12; item numbers refer to its list in Appendix G.10) | (manuscript Section 5.12; item numbers refer to its list in Section 6.10) |
| 1264 | **Table A1.** | **Table T2.** |
| 1268 | (Section 3.4) | (manuscript Section 3.4) |
| 1269 | (Section 3.4) | (manuscript Section 3.4) |
| 1270 | (Section 3.6) | (manuscript Section 3.6) |
| 1271 | (Section 3.2) | (manuscript Section 3.2) |
| 1272 | (Section 3.7) | (manuscript Section 3.7) |
| 1273 | (Appendix G.9) | (Section 6.9) |
| 1274 | (Section 3.3) | (manuscript Section 3.3) |
| 1275 | (Appendix I.1.1) | (Section 9.1.1) |
| 1276 | (Section 5.11) | (manuscript Section 5.11) |
| 1277 | (Section 3.9) | (manuscript Section 3.9) |
| 1278 | (Section 3.4, Appendix E.4) | (manuscript Section 3.4, Section 2.4) |
| 1279 | (Section 3.8) | (manuscript Section 3.8) |
| 1280 | (Appendix G.10) | (Section 6.10) |
| 1281 | (Appendices G.9, G.10) | (Sections 6.9, 6.10) |
| 1282 | (Sections 3.8, 5.5) | (manuscript Sections 3.8, 5.5) |
| 1283 | (Section 5.8, Appendix G.8) | (manuscript Section 5.8, Section 6.8) |
| 1284 | (Sections 3.2, 3.7, 5.3, 5.6) | (manuscript Sections 3.2, 3.7, 5.3, 5.6) |
| 1285 | (Sections 5.5, 5.8) | (manuscript Sections 5.5, 5.8) |
| 1286 | (Section 3.4) | (manuscript Section 3.4) |
| 1287 | (reproducibility statement) | (Section 11) |
| 1288 | (reproducibility statement) | (Section 11) |
| 1289 | \| (limitation 10) library | \| (manuscript limitation 10) library |
| 1289 | (Section 5.1, limitation 10) | (manuscript Section 5.1, manuscript limitation 10) |
| 1293 | **Table B1.** Counts behind the failure modes of Section 5.11. | **Table T10.** Counts behind the failure modes of manuscript Section 5.11. |
| 1314 | This appendix holds | This section holds |
| 1314 | design choice of Section 3. | design choice of manuscript Section 3. |
| 1317 | **C.1 Plan language.** | heading "### 3.1 Plan language" |
| 1319 | (Section 2.1) | (Section 1.1) |
| 1323 | (Section 2.1) | (Section 1.1) |
| 1340 | **C.2 Engines.** | heading "### 3.2 Engines" |
| 1350 | **C.3 Provider layer.** | heading "### 3.3 Provider layer" |
| 1367 | **C.4 Workspace.** | heading "### 3.4 Workspace" |
| 1384 | This appendix keeps the full closest-work comparison that Section 2 condenses. | This section keeps the full closest-work comparison that manuscript Section 2 condenses. |
| 1459 | (Section 6) | (manuscript Section 10.1) |
| 1480 | (Section 6) | (manuscript Section 10.1) |
| 1497 | (Section 8) | (manuscript Section 8) |
| 1547 | Table D1 condenses | Table T1 condenses |
| 1554 | **Table D1.** Closest-work comparison (full; Table 1 in Section 2 is condensed) | **Table T1.** Closest-work comparison (full; Table 1 in manuscript Section 2 is condensed) |
| 1578 | This appendix keeps | This section keeps |
| 1578 | ; Section 3 summarises it. | ; manuscript Section 3 summarises it. |
| 1590 | (Section 8) | (manuscript Section 8, limitation 8) |
| 1619 | (Section 5.5) | (manuscript Section 5.5) |
| 1624 | (Section 2.1) | (Section 1.1) |
| 1625 | Appendix C.1 gives | Section 3.1 gives |
| 1633 | (Section 5.3) | (manuscript Section 5.3) |
| 1637 | Appendix C.2 summarises | Section 3.2 summarises |
| 1638 | Section 5.3 shows | Manuscript Section 5.3 shows |
| 1683 | Appendix C.3 gives | Section 3.3 gives |
| 1695 | (Section 5.11) | (manuscript Section 5.11) |
| 1705 | Appendix C.4) | Section 3.4) |
| 1708 | Appendix C.4 gives | Section 3.4 gives |
| 1715 | (Appendix F.2, deviation 5) | (Section 5.2, deviation 5) |
| 1721 | (Section 5.12) | (manuscript Section 5.12) |
| 1746 | Section 4 summarises it. | manuscript Section 4 summarises it. |
| 1783 | (see 4.2) | (see manuscript Section 4.2) |
| 1798 | (Section 4.1) | (manuscript Section 4.1) |
| 1810 | (Section 5.4) | (manuscript Section 5.4) |
| 1814 | (Appendix A) | (Section 4) |
| 1816 | (Section 4.2) | (manuscript Section 4.2) |
| 1824 | (Section 3.4) | (manuscript Section 3.4) |
| 1828 | Appendix G.8; tempo | Section 6.8; tempo |
| 1829 | main text to Appendix G.8. | main text to Section 6.8. |
| 1838 | (Sections 5.2, 5.3, 5.5 and 5.7) | (manuscript Sections 5.2, 5.3, 5.5 and 5.7) |
| 1850 | (Section 4.5) | (manuscript Section 4.5) |
| 1875 | (Section 5.2) | (manuscript Section 5.2) |
| 1889 | (Sections 5.1-5.7 summarise it) | (manuscript Sections 5.1-5.7 summarise it) |
| 1910 | Section 3.4). Repetition | manuscript Section 3.4). Repetition |
| 1914 | **Table G2.** | **Table T3.** |
| 1929 | (Appendix I.1.1) | (Section 9.1.1) |
| 1944 | (Section 5.11) | (manuscript Section 5.11) |
| 1946 | (Appendix A) | (Section 4) |
| 1989 | **Table G4.** | **Table T4.** |
| 2029 | (Section 3.8) | (manuscript Section 3.8) |
| 2033 | **Table G5.** | **Table T5.** |
| 2070 | **Table G6.** | **Table T6.** |
| 2113 | (Section 5.2) | (manuscript Section 5.2) |
| 2214 | **Table G8a.** | **Table T7.** |
| 2236 | **Table G8b.** | **Table T8.** |
| 2268 | **Table G8c.** | **Table T9.** |
| 2299 | in Section 5.8. | in manuscript Section 5.8. |
| 2319 | listed in Appendix A. | listed in Section 4. |
| 2348 | ; Appendix A) | ; Section 4) |
| 2364 | (Appendix A) | (Section 4) |
| 2365 | Table A1 dates | Table T2 dates |
| 2368 | Section 3 labels | Manuscript Section 3 labels |
| 2374 | (Appendix A) | (Section 4) |
| 2376 | are in Appendix B (Table B1); | are below (Table T10); |
| 2405 | **Table H1.** | **Table T11.** |
| 2412 | (Appendix A) | (Section 4) |
| 2413 | (Appendix A) | (Section 4) |
| 2419 | (Section 5.11) | (manuscript Section 5.11) |
| 2423 | Sections 7-9 summarise it | manuscript Sections 8-9 summarise it |
| 2453 | listed in Appendix A; | listed in Section 4; |
| 2460 | (Section 5.2) | (manuscript Section 5.2) |
| 2467 | (Section 5.4) | (manuscript Section 5.4) |
| 2472 | (Section 5.6) | (manuscript Section 5.6) |
| 2482 | Section 4.3) | manuscript Section 4.3) |
| 2483 | (Section 5.8) | (manuscript Section 5.8) |
| 2541 | system in Table 1. | system in manuscript Table 1. |
| 2543 | system in Table 1 was run | system in manuscript Table 1 was run |
| 2559 | works in Section 2, | works in manuscript Section 2 and Section 1, |
| 2652 | \| Section 2; Appendix D.1 \| | \| manuscript Section 2; Section 1.1 \| |
| 2653 | \| Section 2; Appendix D.2 \| | \| manuscript Section 2; Section 1.2 \| |
| 2654 | \| Section 2; Appendix D.4 \| | \| manuscript Section 2; Section 1.4 \| |
| 2655 | \| Section 3.2; Appendix E.2 \| | \| manuscript Section 3.2; Section 2.2 \| |
| 2656 | \| Section 3.3; Appendix E.3 \| | \| manuscript Section 3.3; Section 2.3 \| |
| 2657 | \| Section 3.4; Appendix E.4 \| | \| manuscript Section 3.4; Section 2.4 \| |
| 2658 | \| Section 3.6; Appendix E.6 \| | \| manuscript Section 3.6; Section 2.6 \| |
| 2659 | \| Section 3.7; Appendix E.7 \| | \| manuscript Section 3.7; Section 2.7 \| |
| 2660 | \| Section 3.8; Appendix E.8 \| | \| manuscript Section 3.8; Section 2.8 \| |
| 2661 | \| Section 5.1; Appendix G.1 \| | \| manuscript Section 5.1; Section 6.1 \| |
| 2662 | \| Section 5.2; Appendix G.2 \| | \| manuscript Section 5.2; Section 6.2 \| |
| 2663 | \| Section 5.3; Appendix G.3 \| | \| manuscript Section 5.3; Section 6.3 \| |
| 2664 | \| Section 5.4; Appendix G.4 \| | \| manuscript Section 5.4; Section 6.4 \| |
| 2665 | \| Section 5.5; Appendix G.5 \| | \| manuscript Section 5.5; Section 6.5 \| |
| 2666 | \| Section 5.6; Appendix G.6 \| | \| manuscript Section 5.6; Section 6.6 \| |
| 2667 | \| Section 5.7; Appendix G.7 \| | \| manuscript Section 5.7; Section 6.7 \| |
| 2668 | \| Section 5.10; Appendix G.9 \| | \| manuscript Section 5.10; Section 6.9 \| |
| 2669 | \| Section 5.11; Appendix G.11 \| | \| manuscript Section 5.11; Section 6.11 \| |
| 2670 | \| Section 6; Appendix H \| | \| manuscript Section 10.1; Section 8 \| |
| 2671 | \| Section 7; Appendix I.1 \| | \| manuscript Section 8.1; Section 9.1 \| |
| 2672 | \| Section 8; Appendix I.2 \| | \| manuscript Section 8.2; Section 9.2 \| |
| 2673 | \| Section 9; Appendix I.3 \| | \| manuscript Section 9; Section 9.3 \| |
| 2674 | \| Section 10; Appendix I.5 \| | \| manuscript Section 7.1; Section 9.5 \| |
| 2675 | \| C.1 \| | \| Section 3.1 \| |
| 2676 | \| C.2 \| | \| Section 3.2 \| |
| 2677 | \| C.3 \| | \| Section 3.3 \| |
| 2678 | \| C.4 \| | \| Section 3.4 \| |
| 2685 | systems of Section 2 and Table 1, | systems of manuscript Section 2 and manuscript Table 1, |
| 2687 | Appendix G.7 for the point | Section 6.7 for the point |
| 2687 | cited in Section 2.6 as | cited in Section 1.6 as |
| 2691 | cited in Section 5.1 and Appendix G.1; | cited in manuscript Section 5.1 and Section 6.1; |
| 2693 | Section 2.2 and Appendix D.2 as | Section 1.2 as |
| 2694 | cited in Appendices C.3 and E.4; | cited in Sections 3.3 and 2.4; |
| 2695 | cited in Appendix | cited in Section |
| 2696 |   C.3. Anders |   3.3. Anders |
| 2704 | - 2.2 Roles and multiple agents: | - 2.2 Roles and multiple agents (first revision): |
| 2705 | - 5.8 Earlier negative results: | - 5.8 Earlier negative results (first revision): |
| 2709 | X8 (Section 5.8, Appendix G.8) | X8 (manuscript Section 5.8, Section 6.8) |

Unchanged on purpose, per the map's section 5.4: SeraEdit's own "§2.2" (1452), CoComposer's "its Table 2" (1465) and
"CoComposer's Table 2" (2553); deviation, audit-item, limitation-list and claim ids; the first-revision passage labels in
column 1 of Section 12.1 (old J.2).

## 5. Map items that did not apply cleanly, and the choices made

1. **Merged related-work subsections (1.1-1.6) duplicate text.** The map sends both the Appendix D subsection and the
   old manuscript 2.x subsection to each of 1.1-1.6, and its outline notes that some 2.x passages (MusicConstraintBench,
   Fernandes, C. Dai, much of M6(GPT)3, StruSpec, SeraEdit, CoComposer, Du/Huang) are already in D. A verbatim draft
   cannot merge them, so each subsection holds the D text first and then the full 2.x text, marked by an HTML comment
   naming the source lines ("overlaps the text above until the content merge"). De-duplication is a content edit for
   later. The co-creation paragraph (186-192) ends 1.3, as the map says.
2. **Heading text.** For one-to-one moves (2.1-2.8, 5.1-5.4, 6.1-6.10, 9.1.1-9.1.4, 9.4, 9.5, 12.1-12.3) the draft keeps
   the source heading text with the new number, including the status labels ("implemented, tested-repo, ...") and RQ
   ids that the map's outline abbreviates; 5.2 keeps "Deviations (all 22 entries)" rather than the outline's
   "Deviations 1-22". Merged, renamed and top-level headings use the outline's text (for example "1.3 Edits,
   transactions, safety and co-creation", "6.11 Exploratory provider observations (Table T10)", "9.2 Limitations
   (first revision)"). The outline's table tags on 6.2, 6.4-6.6 and 6.8 are not added to those headings; the captions
   carry the T numbers.
3. **"This appendix" wording.** The map renumbers references but does not mention the layout words. Four intros read
   "This appendix ..." (1314, 1384, 1578, and 2632 in the rewritten Section 12 intro); they now read "This section".
   Logged in section 4 (the 2632 line is part of the rewrite).
4. **Old Appendix B heading dropped.** Section 6.11 takes 2371-2399 and then Appendix B's body (1292-1311); the
   heading "## Appendix B. Exploratory provider-run counts" is replaced by an HTML comment, and 2376 now says the counts
   are "below (Table T10)".
5. **Bold labels C.1-C.4** became headings 3.1-3.4 ("Plan language", "Engines", "Provider layer", "Workspace"); the
   paragraph text after each label starts the subsection unchanged.
6. **1005 and 1085 split mid-line.** 9.3 starts its evidence notes at "The notes below give the evidence behind some of
   these items; they are kept from the earlier text of this section." In the report, "this section" now means 9.3,
   which still reads correctly but was written for old manuscript Section 9. Section 11 starts at
   "Continuous-integration (windows-2022, ...". Both are marked with source comments where merged.
7. **Section 12 intro (2632-2634) rewritten**, as the map asks: it now names Sections 1-3, 5, 6, 8 and 9 of the report
   (Section 3 rewritten per component) and says the first revision's draft status note (old J.1) was cut and stays in
   git. The cut J.1 is no longer listed as part of the section's contents.
8. **Map rows needing a reading.** 903: "(Abstract, Sections 5.5 and 5.8)" became "(manuscript Abstract, Sections 5.5
   and 5.8)". 917: "(Sections 2, 3.6, Appendix G.3)" became "(manuscript Sections 2 and 3.6; Sections 1 and 6.3)".
   1554: "Table 1 in Section 2" became "Table 1 in manuscript Section 2" (one prefix, not two). 1590: the map's
   "manuscript §8 (limitation 8)" was written "(manuscript Section 8, limitation 8)"; manuscript limitation 8 is the
   one about inventory counts. 1289: the first-column label "(limitation 10)" in Table T2 also got the manuscript
   prefix, beside the map's in-cell reference. 1287 and 1288 keep the first-column label "(reproducibility)"; only the
   cell reference "(reproducibility statement)" became "(Section 11)". 2695-2696: the reference "Appendix C.3" breaks
   across two lines and was rewritten on both. 1829 keeps "main text" ("moved from the main text to Section 6.8").
9. **Lines with references that the map's line list omits:** none found. Grep of the moved ranges for "Section",
   "Appendix", "Table", "§" and "limitation N" matched only the map's lines and the heading lines it replaces;
   2446 ("Sections, requested chords") and 1335 and 1703 ("Section plans", "Section locks") are not references.
10. **Section 7 (RC1 entry detail)** has no manuscript source; 7, 7.1 and 7.2 hold one-line empty-slot markers.
11. **Map section 4.3 consequence, unchanged here:** lines 1392 (`doi:10.5281/zenodo.23117392`) and 2704
    (`arxiv:2604.02460`, `arxiv:2601.12307`) are now also in the technical report; they leave the manuscript only at
    the split commit, which is when the `citations.py keys` input question applies.
12. **Inputs outside this map** (map section 6, last paragraph: `novelty-matrix.md`, `baseline.md`,
    `exp/x8-results.md`, `v2/*`, `mcp-trial.md`, `power-recheck.md` and others) were not placed; each needs its own
    placement.
