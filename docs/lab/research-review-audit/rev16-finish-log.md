# REV-16: finish log (placeholders, identifiers, technical-report fixes)

Research, 2026-12-09 (EST). Follows [rev16-split-log.md](rev16-split-log.md) (split commit febaab8dd). Edited only
`docs/lab/paper/manuscript.md`, `docs/lab/paper/technical-report.md` and this log. Nothing was built, run or committed.
Line numbers are of the files after this pass.

## 1. Manuscript: the four placeholders

Each `[TO WRITE: ...]` line was replaced by its block from [rev16-new-text.md](rev16-new-text.md), verbatim except
where noted.

| Placeholder (split-log line) | Block | Now at | Note |
|---|---|---|---|
| 80, §1 after "Status of results" | (a) evidence-label table, unnumbered | 80-91 | The block's closing two-line paragraph ("Registered RC1 entries keep their registered names ...") was left out: the "Status of results" paragraph directly above already says the same (registered names "primary" and "family" kept as facts about the registration; results reported as exploratory associations only; RC1 in Section 6). No fact lost. Reversible. |
| 131, §2 before Table 1 | (d) named prior-art paragraph | 142-156 | verbatim |
| 171, §3.1 end | (b) Figure 1 with caption | 196-250 | verbatim; no line inside the figure starts with `#` |
| 266, §3.9 before Table 3 | (c) Table 2, acceptance flow, with lead-in and closing line | 345-360 | verbatim; Table 2 now precedes Table 3 (status summary), so table numbers run 1-11 in order |

**Section references in the blocks, checked against the post-split headings.** All resolve; none pointed to old
numbers, so none was changed.

- Manuscript: Sections 1, 3 (status words), 3.1-3.8, 5.1-5.8, 5.11, 6; Section 1 contribution 4; Table 1; Table 10
  (design limits, X2 row: genre fallback for 18 of 23 non-default names).
- Technical report: Section 1 (full comparison), 1.1 (M6(GPT)3, StruSpec, 81.03%), 1.3 (SeraEdit fingerprint
  refusal), 1.6 (Pachet and Roy 2001, line 271), 2.1, 2.4, 2.6 (exit code 7, workspace), 3.4 (workspace rationale),
  4 (Table T2 row for TEMPO and METER replacement).
- Facts cross-checked in the kept text: 6 of 24 prose and 24 of 24 structured genre presets, 18 of 23 fallbacks
  (Section 5.2, Table 4); 183 plans and 79 of 183 unrealised constructs (Section 5.8); `ws.service.stale` and
  `ws.service.locked`, exit 7 (Table 5).

**Open content point (not changed here).** Block (a) says "Every paragraph of this report carries one of six labels,
written in the text". The manuscript's paragraphs do not carry such labels yet. Either a later pass adds the labels or
the sentence is reworded (for example "Each finding is meant to fall under one of six labels"). Left as drafted because
this pass was asked to insert the block.

## 2. Manuscript: §2 intro sentence

Line 136. Before: "SeraEdit (Gao 2026) was read from the author's R1 manuscript and code, not the version of record, so
its numbers below are the R1 manuscript's." After: "... not the version of record, so the numbers we give from it
(technical report Section 1.3) are the R1 manuscript's." The SeraEdit numbers (180 constructed invalid patches, 3 of
20 valid controls, 34 of 110 live-model tasks) are in technical report Section 1.3; the deposit and version caveat is
in the Section 1 intro. Facts unchanged.

## 3. Manuscript: the three identifiers that left with the split

Checked against `docs/lab/paper/sources.json`:

| Identifier | sources.json | Manuscript References entry | Action |
|---|---|---|---|
| `doi:10.5281/zenodo.23117392` | work_key at line 32383 ("SeraEdit ... (copy read)", deposit); the SoftwareX work's venue (line 16317) names the deposit | Gao (2026), SoftwareX 36, 103158, line 1062: lacked it | Appended to that entry: "Read as the author's R1 manuscript and code in the Zenodo deposit doi:10.5281/zenodo.23117392." |
| `arxiv:2604.02460` | Tran and Kiela (2026), "Single-Agent LLMs Outperform Multi-Agent Systems on Multi-Hop Reasoning Under Equal Thinking Token Budgets", preprint | none: the work is not cited in the text (technical report Section 12.2: C04-R1 contrary entry, not a counted link, so uncited) | See below |
| `arxiv:2601.12307` | Xu et al. (2026), "Rethinking the Value of Multi-Agent Workflow: A Strong Single Agent Baseline" (OneFlow), preprint | none, same reason | See below |

The two arXiv works have no References entry to add the identifier to. Adding full entries would list works the text
does not cite. Reversible lead decision: one sentence was appended to the References intro (line 1029), where the
pre-split manuscript carried them as a verification note: "Two works in the evidence record are recorded as contrary
entries for claim C04-R1 but are not cited in the text, so they have no entry below: Tran and Kiela (2026,
arXiv:2604.02460) and Xu et al. (2026, arXiv:2601.12307), both preprints." If full entries are preferred, the
metadata above is ready in sources.json.

Distinct DOI and arXiv identifiers in the manuscript (same regular expressions as `citations.py keys`, recomputed
offline on the file): 155 before this pass, **158** after.

## 4. Technical report

1. **Status paragraph (lines 5-13).** Rewritten: companion to `manuscript.md` after the REV-16 split; the report holds
   the moved detail and is the only copy of the moved text. "Draft pending the REV-16 split", "Until the split commit
   ... the authoritative copy" and the stale manuscript sha256 (`bc702df7...`) were removed. The provenance now names
   commits: assembled by the split map from the manuscript at 51932a979, carrying the fix-pass edits of 738e97a45; the
   split commit febaab8dd removed the moved text from the manuscript. The list of contents is unchanged.
2. **The 8 HTML source comments** (lines 101, 158, 189, 225, 239, 264, 1269, 1488). Each now reads "source:
   manuscript.md at commit 738e97a45 (before the REV-16 split), heading "..."" instead of "manuscript.md HEAD lines
   N-M". Headings verified with `git show 738e97a45:docs/lab/paper/manuscript.md`: "2.1 What the language model
   writes", "2.2 Roles and multiple agents", "2.3 Edits, transactions and safety" (with its co-creation paragraph),
   "2.4 Objective evaluation", "2.5 Local models", "2.6 Pre-LLM composition formalisms" (prose only), "Appendix B.
   Exploratory provider-run counts", "9. Claims not made" (evidence notes behind its claims list, from the second
   sentence of the paragraph after the list). The six §1 comments keep "overlaps the text above until the content
   merge". The comments stay in the technical report only; the manuscript has none.
3. **Section 9.3 opening (line 1491).** "they are kept from the earlier text of this section" became "they are kept
   from the pre-split manuscript's "9. Claims not made" (commit 738e97a45)".
4. **Duplicated text in 1.1-1.6.** Every paragraph of lines 37-279 was compared with every other, after joining wrapped
   lines: no paragraph repeats another word for word, and none is contained in another. **Nothing was removed.** Near
   repeats, left for the related-work content merge because they differ in wording or facts:
   - 1.1, line 55 vs line 113 (StruSpec and code in a music language; 0.61 similar): the second adds Decomposer, Okuda
     and Jo, and "15.98% met every hard constraint".
   - 1.1, line 66 vs line 118 (M6(GPT)3): one shared sentence ("Its engines are randomised, and no seed or replay test
     is reported."), the rest differs.
   - 1.2, line 139 vs line 160: one shared sentence (CooperBench two-agent result), the rest differs.

## 5. Final constraint checks on manuscript.md

| Check | Result |
|---|---|
| Lines equal to `## 5. Results` | 1 |
| `r6:` markers | 0 |
| HTML comments (`<!--`) | 0 |
| `[@key]` citations | 0 |
| `[TO WRITE` placeholders | 0 |
| Line endings | CRLF, 1,155 lines, 0 bare LF |
| Headings (lines starting with `#`) | 53 (unchanged) |
| Distinct DOI and arXiv identifiers | 158 |
| sha256, CRLF working copy | `db7e9ffbe4cd6a6add0ab53308b568315e3de822bcceca7ae5a912162132b536` |

technical-report.md: 1,757 lines (unchanged count), LF as before, sha256
`02238c56bb81c9b4398db3d9013b9752b395d4f3fd15adf6b85b3d53d87b69a1`.

No RC1 outcome is stated or predicted; the RC1 slots keep their empty-slot text.
