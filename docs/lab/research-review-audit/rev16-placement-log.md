# REV-16: placement log for the unplaced new-text items

Research, 2026-12-09 (EST). Follows [rev16-split-log.md](rev16-split-log.md) (section 6, open item 1) and
[rev16-finish-log.md](rev16-finish-log.md). Edited only `docs/lab/paper/manuscript.md` and this log. Nothing was
built, run or committed. Input: manuscript.md at HEAD 80cbdef5a (RC1 fill fixes; evidence-label table with seven
rows), plus another agent's banner change on line 1 ("research. Not for submission."), which was kept as found.

## 1. Where the text came from

[rev16-new-text.md](rev16-new-text.md) holds only blocks (a)-(d), all placed earlier (finish log section 1). The items
the split log lists as unplaced had no drafted text. They were written in this pass from their named sources:

| Item | Source |
|---|---|
| §4.5 summary | plan section 7 ([rev06-16-internal-paper-plan.md](rev06-16-internal-paper-plan.md)); Table 11 of the manuscript |
| Table 1 re-cut | plan 2.4 (review axes); `paper/novelty-matrix.md` sections 3a and 3b; [rev07-matrix-check.csv](rev07-matrix-check.csv) |
| Table 7 rows | plan 2.7, X8 denominator table; split map section 5.1 |
| §7.1 side by side | plan 2.9, first bullet (split log item 1 names "the plan's rewrite of 7.1") |
| §7.2 per-step paragraphs | plan 2.9, second bullet; `paper/v2/narrative-plan.md` focus claims; manuscript Sections 3 and 5 |
| §7.3 alternatives and falsifiers | plan 2.9, third bullet; [rev08-toulmin.json](rev08-toulmin.json) (counterexample and falsifier fields, contrary checks "accurate") |
| §10.3 candidate questions | plan 2.12; `paper/candidate-studies.md` sections 1, 3, 4, 5 and 10 |

Every fact in the new text is either already in the manuscript or taken from these sources. Literature is cited only
from works already in the References list (Bhandari et al. 2026; Ding 2026; Shih et al. 2023; Dai, Yu and Dannenberg
2022; Yao et al. 2023; Gou et al. 2024; Laban et al. 2026; Rajesh et al. 2026; Stechly et al. 2025; Olausson et al.
2024; Liu and Tang 2026; Yang and Lerch 2020; Lerch et al. 2025; Gao, Schulman and Hilton 2023; Trisovic et al. 2022;
Pimentel et al. 2021). No identifier strings were added.

## 2. Placements (line numbers after this pass)

| Item | Place | Lines | Label and verbs |
|---|---|---|---|
| §4.5 summary of items 26-35 | new paragraph after "Table 11 also lists items 22, 23 and 25 ..." | 443-452 | Observed record facts (was compared, ran, was seen, was declared). Ends "None of these items reports an RC1 result." |
| Table 1 re-cut | replaces Table 1 and its caption in §2 | 159-176 | Literature. Four new columns: validation and repair, persistent edit state, evaluation, code. The first four columns keep their text word for word |
| Table 7 rows | replaces rows 1 and 3 of Table 7 in §5.8 | 626-637 | Observed. Row "Accepted (0, 1 or 2 repair turns)" split into 48 / 77 / 58 rows plus a 183 "accepted and replayed" row |
| §7.1 side by side | same paragraph, split under three bold labels: principal positive finding (observed), principal negative finding (observed), scope | 854-880 | Observed; scope sentences unchanged |
| §7.2 per-step paragraphs | under the existing `### 7.2` heading, before RC1 SLOT I | 884-945 (SLOT I at 947-948) | Each paragraph split by inline labels: Literature, Product test, Observed, Exploratory association, Post-hoc explanation, Untested hypothesis |
| §7.3 | new heading `### 7.3 Alternative explanations and falsifying conditions`, after SLOT I, before `---` and §8 | 950-990 | Post-hoc explanation (is consistent with, may) and Literature; falsifiers as untested conditionals (would be falsified) |
| §10.3 | new heading `### 10.3 Candidate questions`, after 10.2 item 5, before `---` | 1133-1163 | Untested hypothesis throughout; one table of CS-1..CS-11, rejected designs, what RC1 may inform |

SLOT I keeps its empty-slot text unchanged, between §7.2's paragraphs and §7.3.

## 3. Section references fixed or checked

All references point to the current numbering: Sections 3.1, 3.2, 3.5, 3.6, 5.1, 5.2, 5.4, 5.6, 5.7, 5.8, 5.10, 5.11,
6, 7.2, 8.1, 8.2 (items 10 and 16), 9 (items 8, 9 and 20), 10.1, 10.2. Source wording changed to the manuscript's:

- Plan "Section 5.13" (RC1) became "Section 6".
- Plan "Table 2: X8 denominator flow" is Table 7 (split map section 5.1).
- Plan "30 tuning prompts" became "paired prompts at seed 2026" (Section 5.8 calls them development prompts).
- Plan "hidden-oracle constraints" (CS-5) became "independently checked constraints"; "oracle" became "checker".
- No reference to the technical report's Toulmin data was added (the report has no such section).

## 4. RC1 and verb checks

- No new sentence states or predicts an RC1 outcome. RC1 appears only as: C04's matched-cost contrast "is part of RC1
  (Section 6)"; SLOT I (unchanged); §4.5 "None of these items reports an RC1 result"; §10.3 "RC1 may inform
  feasibility, mechanics, cost per cell and variance, never which answer to expect".
- Left out on purpose: deviation item 27's "every pair was flagged" (a development observation on planted copies that
  Table 11 also leaves out), and the register's remark on E29's possible ties (CS-5), which reads as a forecast for an
  RC1 entry.
- The added lines were searched for the plan's banned words. Two were reworded ("because" in an untested sentence;
  "first sentences" in the §7.3 intro). "Confirmatory" stays only where the register rejects designs as confirmatory,
  as claim 18 of Section 9 already does.

## 5. Conflicts and decisions (current text's facts kept)

1. **Table 7 source column.** The plan's note for the 48/77/58 rows reads as plain fact. The current text says the
   split comes from the lost raw record and cannot be re-checked (Section 5.8, limitation 17). Kept: each of the three
   rows says "lost raw record only; cannot be re-checked". The plan's "not a feasibility rate" became "not a success
   rate", matching Section 9, item 4.
2. **Table 1 axes.** The plan names nine axes. Two were left out: environment pinning and song/album scope have no
   verified per-system cell in the novelty matrix or the REV-07 check, so filling them would add unchecked facts.
   "Constraint semantics" is folded into "validation and repair". The seeding column keeps its current text.
3. **Table 1, MidiGenesis code cell.** The novelty matrix says "public repository"; the current Reproducibility
   statement says the repository is internal for this report and the release tag is on hold. Kept the current text.
4. **§7.1.** No sentence was removed. Two facts already in Sections 5.2 and 5.8 were added to the negative paragraph
   (genre fallback 18 of 23; 79 of 183 unrealised constructs), as plan 1.2 lists them among the principal failures.
5. **§10.3 status of CS-1.** The register first marks CS-1 "primary"; the later staged plan (register section 10)
   makes CS-11 the working target and CS-1 a paid family added only on an outcome-blind trigger. The table follows
   the later status.
6. **Banner.** Line 1 was changed by another agent during this pass. It was re-read and left as found.

## 6. Constraint checks on manuscript.md (after this pass)

Computed offline with the `citations.py keys` DOI and arXiv regular expressions, copied into a scratch script.

| Check | Before | After |
|---|---|---|
| Lines equal to `## 5. Results` | 1 | 1 |
| `r6:` markers | 0 | 0 |
| HTML comments (`<!--`) | 0 | 0 |
| `[@key]` citations | 0 | 0 |
| Distinct DOI and arXiv identifiers | 158 | 158 |
| Line endings | CRLF, 0 bare LF | CRLF, 0 bare LF or CR |
| Lines | 1,173 | 1,334 |
| Headings | 53 | 55 (added only `### 7.3 ...` and `### 10.3 ...`; no other heading changed) |
| sha256 (CRLF working copy) | `1d6c3064...` (HEAD 80cbdef5a) | `7bf2b2c5d010ee7a4a9f39845e15169b7ab7bf163fe223f545902e58a0c59edc` |

technical-report.md was not touched.
