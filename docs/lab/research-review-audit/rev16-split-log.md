# REV-16: manuscript split log

Research, 2026-12-09 (EST). Log of the manuscript half of the REV-16 split. Input: `docs/lab/paper/manuscript.md` as
left by the fix pass 738e97a45 ([manuscript-fix-pass-2026-12-09.md](manuscript-fix-pass-2026-12-09.md)), unchanged
since then. Map: [rev16-split-map.md](rev16-split-map.md). The technical report was assembled earlier
([technical-report-assembly.md](technical-report-assembly.md)) and was not edited here. Nothing was built, run or
committed.

The map's line numbers are of the pre-fix-pass file (2,709 lines). Blocks were matched by heading and text; the line
numbers below are of the **pre-split file** (the 738e97a45 version, 2,739 lines) unless marked "new".

## 1. Line counts and hashes

| | Before (738e97a45) | After (split) |
|---|---|---|
| Lines | 2,739 | 1,061 |
| Headings (lines starting with `#`) | 107 | 53 |
| sha256, CRLF working copy | `a42b45b6bc0bfdee05a8a986661077fa54db80919ce1d76ded98825e0b1073a9` | `43fa504d1fca65b08d389c797eb51cdba864307d5129d7a104a48eb9b8ccdbb0` |
| sha256, LF git blob | `60a3a487ec0dc779bc3224322a276197d420d083e67181d07d7016c3b1532266` | (after commit) |
| Line endings | CRLF | CRLF (no bare LF) |

`git diff --stat`: 112 insertions, 1,790 deletions.

Drift-test and citation constraints (map section 4), checked on the result:

| Check | Result |
|---|---|
| Lines equal to `## 5. Results` | 1 (new line 355) |
| `r6:` markers | 0 |
| HTML comments | 0 |
| `[@key]` citations | 0 |
| File path | unchanged (`docs/lab/paper/manuscript.md`) |
| References list | whole: same 129 lines as before; the only changed line is the cross-reference in its intro (1142, below) |
| DOI and arXiv identifiers in the file | 158 before, 155 after (see section 6, item 3) |

## 2. Check that every removed block is in the technical report

Before removing anything, every non-blank, non-heading, non-`---` line of each block below was looked up in
`technical-report.md`. 1,408 lines were checked; 166 were not verbatim. Each of those was compared word by word with its
closest report line. Every difference is one of: a cross-reference change listed in section 4 of the assembly log, a
table caption renumbered (A1, B1, D1, G2, G4-G6, G8a-c, H1 to T1-T11), a C.1-C.4 bold label turned into a heading, a
line rewrap around a longer reference ("manuscript Section 3.4" in old G.1, now report Section 6.1), the split-line
starts at 1019 and 1100, the rewritten Appendix J intro (2662-2664), or the "(first revision)" tags on the two J.3
bullets (2734-2735). The fix-pass edits that touch moved text (G.1, G.4, G.11, I.5) are in the report. No block was
missing, so the split went ahead.

| Block | Pre-split lines checked | Not verbatim | Unexplained |
|---|---|---|---|
| 2.1-2.6 prose | 73 | 2 | 0 |
| 7.1 review waves | 83 | 19 | 0 |
| 9 evidence notes | 29 | 1 | 0 |
| Reproducibility detail | 13 | 1 | 0 (split line) |
| Appendices A-J | 1,210 | 143 | 0 |

## 3. Blocks removed and where they live in the technical report

| Pre-split lines | Block | Now in the technical report |
|---|---|---|
| 129-223 | 2.1 What the language model writes, 2.2 Roles and multiple agents, 2.3 Edits, transactions and safety (with the co-creation paragraph), 2.4 Objective evaluation, 2.5 Local models, 2.6 prose (to "No pre-LLM language was compared experimentally.") | Sections 1.1-1.6 (after the old D.x text of each) |
| 844-936 | 7.1 Objections from two simulated review waves, and a fact audit | Section 10 |
| 1019 (from "The notes below give ...") to 1049 | evidence notes behind the claims list | Section 9.3 (after the first-revision list) |
| 1100 (from "Continuous-integration ...") to 1113 | CI hash agreement, CRLF fixture hashes, artifact gaps, licence classes | Section 11 |
| 1275-1310 | Appendix A. Changes after the pinned build (Table A1) | Section 4 (Table T2) |
| 1311-1331 | Appendix B. Exploratory provider-run counts (Table B1) | Section 6.11, second part (Table T10) |
| 1332-1401 | Appendix C. Design rationale (C.1-C.4) | Section 3 (3.1-3.4) |
| 1402-1416 | Appendix D intro | Section 1 intro |
| 1417-1595 | D.1-D.7 (Table D1) | Sections 1.1-1.7 (Table T1) |
| 1596-1763 | Appendix E and E.1-E.8 | Section 2 and 2.1-2.8 |
| 1764-1906 | Appendix F and F.1-F.4 | Section 5 and 5.1-5.4 |
| 1907-2429 | Appendix G and G.1-G.11 (Tables G2, G4, G5, G6, G8a-c) | Section 6 and 6.1-6.11 (Tables T3-T9) |
| 2430-2450 | Appendix H (Table H1) | Section 8 (Table T11) |
| 2451-2659 | Appendix I, I.1 (I.1.1-I.1.4), I.2-I.5 | Section 9, 9.1 (9.1.1-9.1.4), 9.2-9.5 |
| 2660-2665 | Appendix J intro | Section 12 intro (rewritten by the assembly) |
| 2678-2739 | J.2, J.3, J.4 | Sections 12.1, 12.2, 12.3 |

**Cut** (not in the report, kept in git): 1269-1274 (`---` and `# Appendices` with its preamble) and 2666-2677 (J.1
Draft status note).

**Dropped separators and headings** (replaced by the new structure): 1050-1052 (`---` after the evidence notes),
937-940 (`---` and the old `## 8. Limitations` line, re-added under the new §8), and the old headings listed in
section 4.

## 4. Headings renumbered or added

| Pre-split | New line | New heading |
|---|---|---|
| 763 `### 5.13 RC1 exploratory runs (empty slots)` | 678 | `## 6. Results: RC1 exploratory runs` (preceded by `---`) |
| (765-769, first paragraph of 5.13) | 680 | `### 6.1 Scope and labels` (new, per map row for 5.13) |
| (771-783, slots C-H) | 688 | `### 6.2 Slots C-H` (new) |
| (785-798, disclosures) | 704 | `### 6.3 Disclosures` (new) |
| - | 723 | `## 7. What the evidence does and does not reach` (new) |
| 1053 `## 10. Conclusion` | 725 | `### 7.1 Principal findings` (text 1055-1072 unchanged) |
| (818-819, RC1 SLOT I, was in old §7) | 746 | `### 7.2 Per pipeline step` (new; holds SLOT I only) |
| 939 `## 8. Limitations` | 753 | `## 8. Limitations` (same text) |
| 814 `## 7. Threats to validity` | 755 | `### 8.1 Threats to validity` (816 and 821-842; SLOT I moved out) |
| (941-984, limitation list) | 784 | `### 8.2 Listed limitations` (new; items 1-18 keep their numbers) |
| 988 `## 9. Claims not made` | 833 | unchanged |
| - | 868 | `## 10. What the $400 study should test` (new) |
| 802 `## 6. Blocked and deferred arms` | 870 | `### 10.1 Arms that did not run` (text 804-810) |
| 1074 `### Future work` | 880 | `### 10.2 Planned reruns and deferred tests` (text 1076-1084) |

All other kept headings (title, Abstract, §1 and Contributions, §2, §3 and 3.1-3.9, §4 and 4.1-4.6, `## 5. Results`
and 5.1-5.12, and the four end-matter headings) are unchanged. New order: front, 1-10, Reproducibility statement,
Ethical considerations, Statement on AI assistance, References.

## 5. Cross-references rewritten (55, on 53 pre-split lines)

"Old line" is the pre-split line. Tables are renumbered by order of appearance as the map gives: old 2, 3, 4, 5, 5a, 6,
7, 8 become 3, 4, 5, 6, 7, 8, 9, 10; Table 1 is unchanged; Table 2 (acceptance flow) is a placeholder; Table 11 is the
RC1 disclosure table.

| Old line | Old text | New text |
|---|---|---|
| 22 | held in Section 5.13 | held in Section 6 |
| 42 | empty slots (Section 5.13) | empty slots (Section 6) |
| 69 | is held in Section 5.13 | is held in Section 6 |
| 78 | empty slots (Section 5.13) | empty slots (Section 6) |
| 96 | (Sections 6 and 9) | (Sections 9 and 10) |
| 124 | Appendix D gives the full comparison | Technical report Section 1 gives the full comparison |
| 125 | full Table 1. | full comparison table (technical report Table T1). |
| 225 | models: Table D1). | models: technical report Table T1). |
| 249 | listed in Appendix A | listed in technical report Section 4 |
| 251 | them; Appendix E gives | them; technical report Section 2 gives |
| 278 | (Appendix C.1) | (technical report Section 3.1) |
| 287 | Appendix C.2) | technical report Section 3.2) |
| 301 | (Appendices C.3 and E.4) | (technical report Sections 3.3 and 2.4) |
| 319 | Appendix C.4) | technical report Section 3.4) |
| 322 | Appendix C.4) | technical report Section 3.4) |
| 355 | **Table 2.** | **Table 3.** |
| 362 | Appendix B) | technical report Section 6.11, Table T10) |
| 373 | (Appendix A) | (technical report Section 4) |
| 418 | Appendix F.1 gives | Technical report Section 5.1 gives |
| 427 | Appendix F.2 lists all | Technical report Section 5.2 lists all |
| 431 | Section 5.13 | Section 6 |
| 445 | (Appendix G) | (technical report Section 6) |
| 474 | **Table 3.** X2 constraint satisfaction (full table: Appendix G.2). | **Table 4.** X2 constraint satisfaction (full table: technical report Section 6.2, Table T3). |
| 501 | (Appendix G.3) | (technical report Section 6.3) |
| 510 | **Table 4.** | **Table 5.** |
| 537 | (Appendix G.5) | (technical report Section 6.5) |
| 538 | (Appendix G.5) | (technical report Section 6.5) |
| 546 | **Table 5.** X6 results (full table: Appendix G.6). | **Table 6.** X6 results (full table: technical report Section 6.6, Table T6). |
| 564 | (Section 7) | (Section 8.1) |
| 606 | **Table 5a.** | **Table 7.** |
| 625 | (Appendix G.8) | (technical report Section 6.8) |
| 633 | deviation 22 and Appendix G.8 | deviation 22 and technical report Section 6.8 |
| 643 | **Table 6.** | **Table 8.** |
| 671 | **Table 7.** X8 stated attributes, seed 2026 (seed 7 in Appendix G.8). | **Table 9.** X8 stated attributes, seed 2026 (seed 7 in technical report Section 6.8). |
| 691 | (exploratory tests in Appendix G.8) | (exploratory tests in technical report Section 6.8) |
| 698 | (Appendix G.8, Table G8c) | (technical report Section 6.8, Table T9) |
| 710 | Sections 7 and 8 refer to this scope. | Section 8 (threats in 8.1, limitations in 8.2) refers to this scope. |
| 714 | Table 8 gives | Table 10 gives |
| 716 | **Table 8.** | **Table 10.** |
| 738 | (Appendix G.9) | (technical report Section 6.9) |
| 743 | (counts in Appendix B; | (counts in technical report Section 6.11, Table T10; |
| 760 | (Appendix A) | (technical report Section 4) |
| 761 | (Appendix G.10) | (technical report Section 6.10) |
| 785 | **Disclosures to report beside the RC1 slots** (short summaries; | **Table 11.** Disclosures to report beside the RC1 slots (short summaries; |
| 804 | (Appendix H, Table H1) | (technical report Section 8, Table T11) |
| 816 | Appendix I.1 gives the full earlier list | Technical report Section 9.1 gives the full earlier list |
| 941 | in Appendix I.2): | in technical report Section 9.2): |
| 950 | (Appendix I.2) | (technical report Section 9.2) |
| 954 | (Appendix E.1) | (technical report Section 2.1) |
| 954 | (Appendix C) | (technical report Section 3) |
| 1000 | (Section 5.13) | (Section 6) |
| 1078 | reruns of Table 8 | reruns of Table 10 |
| 1133 | simulated review panel of Section | simulated review panel of technical report |
| 1134 | 7.1 were agent work | Section 10 were agent work |
| 1142 | in Appendix J.3. | in technical report Section 12.2. |

Not in the map's list, rewritten by the same rules: 22, 69 and 1000 (Section 5.13 references added by the fix pass) and
the 625/633 pair, where the map's single "618, 626" entry now sits two lines apart. Map rows whose text went with a
moved block (205, 220, 1022) were not rewritten here; the report already carries them.

Unchanged on purpose (map section 5): references to Sections 1, 2, 3.x, 4.x, 5.1-5.12 and 9; limitation numbers 1-18;
deviation items; audit items; claim ids; RC1 slot letters; "Section 8" in Ethical considerations (limitation 9 is in
8.2). No reference in the kept text points to SeraEdit's "§2.2" or CoComposer's Table 2; those stay in the report.

**Pointer sentences added** (cross-references to moved text, reversible):

- §8.1, new line 782: "**Simulated reviews.** Every review of this report was a simulated, AI-assisted pass, not peer
  review; the record of the two simulated review waves and the fact audit is in technical report Section 10." This is
  the one limitation sentence the map's row for old 7.1 asks the manuscript to keep.
- §9, new line 864: the kept first sentence of old 1019 is followed by "Technical report Section 9.3 gives the evidence
  notes behind some of these items." (replaces "The notes below give the evidence ...", which moved).
- Reproducibility statement, new line 906: after "same-machine repeatability." (kept start of old 1100): "Technical
  report Section 11 gives the continuous-integration hash agreement, the fixture line-ending hashes, the artifact gaps
  and the licence classes."

## 6. Placeholders and open items

Placeholders (plain text, one line each, no HTML comments; nothing written for them):

| New line | Placeholder |
|---|---|
| 80 (§1, after "Status of results") | `[TO WRITE: evidence-label table (plan 2.1): ...]` |
| 131 (§2, before Table 1) | `[TO WRITE: short named-prior-art paragraph (M6(GPT)3, SeraEdit, ComposerX, MuseCoco, StruSpec), ...]` |
| 171 (§3.1, end) | `[TO WRITE: Figure 1, architecture figure (plan section 4).]` |
| 266 (§3.9, before Table 3) | `[TO WRITE: Table 2, acceptance flow table (plan section 5).]` |

Open items for later edits (not done here):

1. **New text the map lists but this pass did not ask for:** §7.2 per-step paragraphs and §7.3 alternative
   explanations (plan 2.9), §10.3 candidate questions (plan 2.12), the §4.5 summary of the disclosure items (plan
   section 7), the re-cut of Table 1 along the review axes, the plan's X8 denominator rows for Table 7, and the
   plan's rewrite of 7.1 as positive and negative findings side by side. No placeholders or headings were added for
   them; §7.2 now holds only RC1 SLOT I.
2. **§2 intro wording.** "so its numbers below are the R1 manuscript's" (new line 124) referred to SeraEdit numbers in
   old 2.1 and 2.3, which moved to the report; only Table 1 follows it now. A content edit should point it at the
   report or drop "below".
3. **Identifiers leaving the manuscript** (map section 4.3): `doi:10.5281/zenodo.23117392` (old 1412, SeraEdit
   deposit) and `arxiv:2604.02460`, `arxiv:2601.12307` (old 2734, C04-R1 contrary entries) are now only in the report,
   so `citations.py keys` counts 155 identifiers instead of 158. Either engineering (Round 8) adds
   `technical-report.md` to the `keys` input, or a later edit quotes them in matching reference entries.

## 7. Fixes the technical report needs (not made; that file was not edited)

1. **Status paragraph (lines 5-13)** says "Draft pending the REV-16 split" and "Until the split commit, the same text
   also stands in `manuscript.md`, which is the authoritative copy." After this split the report is the only copy of
   the moved text. It also gives the pre-fix-pass manuscript sha256 (`bc702df7...`); the report text already contains
   the fix-pass edits, so the hash should be restated with the commit (51932a97 for the assembly input, 738e97a45 for
   the fix pass).
2. **Source comments** (8 HTML comments, lines 101, 158, 189, 225, 239, 264, 1269, 1488) cite "manuscript.md HEAD
   lines" of the old 2,709-line file. Those lines no longer exist in the manuscript; name the commit (51932a97) or
   remove the comments when the related-work merge is done.
3. **Section 9.3 start** reads "they are kept from the earlier text of this section"; "this section" now means report
   9.3, not manuscript Section 9 (already noted in the assembly log, item 6).
4. **Numbering note (line 16)** is correct for the split as made: every "manuscript Section/Table/limitation N" in the
   report was checked against the new headings and table numbers (10.1, 7.1, 8, 8.1, 8.2, 9, Tables 1 and 10,
   limitations 9-14 all resolve). Manuscript §6 subsections 6.1-6.3 and §7.2 are new; nothing in the report points to
   them yet.

No RC1 outcome is stated or predicted. The RC1 slots A-J keep their empty-slot text unchanged.
