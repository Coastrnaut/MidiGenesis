# Integration log 1: review proposals applied to manuscript.md

Date: 2026-12-09 (EST). Target: `docs/lab/paper/manuscript.md` on research/paper (working copy, uncommitted).
Method: each proposal's old text was matched exactly (CRLF normalised to LF for matching, written back as CRLF) and
replaced only when it occurred exactly once. Line numbers in the proposals were not used. Nothing was built, run or
committed.

## Applied

| Item | Source | Where | Note |
|---|---|---|---|
| M1 | rev04-manuscript-proposals.md | Section 5.8, Table 7 | Full arm-column version (not the shorter three-column alternative); footnotes (a), (b) added under the table. |
| M2 | rev04-manuscript-proposals.md | Section 5.8, failure sentences | New wording used ("engine, parameter and instrument names"). No committed file names a theme, so the proposal's fallback (keep "theme" with "(by the lost error strings)") was not taken. |
| M3 | rev04-manuscript-proposals.md | Section 7.2, Plan (C01), Observed | Counts now add to 46 (37 + 9). |
| M4 | rev04-manuscript-proposals.md | Section 8.2, Limitations item 17 | Defines "the 125 (48 + 77)" and adds the reasons for the 37. |
| M5 (optional) | rev04-manuscript-proposals.md | Abstract | Applied as instructed: the 58 marked as a lost-record count. |
| P1 | rev09-manuscript-proposals.md | Limitations item 15 | Counting rule, 196 indirect, 240 target / 120-300 bounds, 317 works, 239 capped, 10 unreviewed links. Figure "10" taken as proposed (not re-read from validation-report.md). |
| P2 (optional) | rev09-manuscript-proposals.md | Introduction, after the analogy sentence | Applied with P1, as the proposal requires. |
| Figure 2 | rev16-pipeline-diagram.md section 5 | Section 4.4, after "Technical report Section 5.1 gives the full rules." and before "### 4.5 Deviations" | Inserted as the plain-text block with its bold title and caption paragraph; the `---` delimiters of the proposal were not inserted. No line inside the figure starts with `#`. |
| P019 wording (2 places) | coordinator instruction (rev16 section 4 item 1 not applied) | Section 3.2 ("fail at compile after validation") and Table 2 row 3 | "(diagnostic P019)" changed to "(one X8 cell, prompt P019)" only. The rest of the rev16 P019 proposal (confirm the cell, else drop the parenthesis; engine-failure code) was not applied: it waits until the code is confirmed. |
| W1 | rev17-tonight-recheck.md | Abstract | "test briefs" -> "development briefs". |
| W2 | rev17-tonight-recheck.md | Section 10.3 | Brief authoring now in future tense. The paragraph's previous sentence already ends "the direction of any effect is unknown", so the new sentence repeats the idea ("the direction of that bias is unknown"); applied verbatim, flagged for a later wording pass. |
| W3 | rev17-tonight-recheck.md | Section 10.3 | Overlap check now a pre-freeze step ("Before the freeze the briefs will be checked..."). |
| W4 | rev17-tonight-recheck.md | Section 10.3 | "releases the paid family" -> the sealed rule gives "Release": no paid family runs and its held money is released. |
| W5 | rev17-tonight-recheck.md | Section 10.3 table, CS-1 question | "(H2, primary)" / "(H1, tested secondary)" -> "(H2, the headline estimate)" / "(H1, a secondary estimate)". |
| Item 41 (optional) | rev17-tonight-recheck.md section 2 | Section 4.5, "Summary of items 26-40" | Sentence added after "...reports an RC1 result."; heading changed to "Summary of items 26-41". No other "items 26-40" text remained. |
| P1 | tr-x2-hashscope-proposals.md | Section 5.2, X2 | Registration note sentence appended to the line ending "...LLM-written plans." |
| P2 | tr-x2-hashscope-proposals.md | Reproducibility statement | Pointer to technical report Table T12 and the hash-scope sentence appended. |

## Skipped

None. Every old text was found exactly once.

## Not applied (by instruction)

- rev16 section 4 item 1: the P019 correction beyond the "(one X8 cell, prompt P019)" wording.
- rev16 section 2 Mermaid diagram and section 3 flow table: audit-file content, not proposed for the manuscript.

## Constraint checks after editing

| Check | Result |
|---|---|
| Line endings | CRLF kept: 1487 CRLF, 1487 LF, 0 lone CR (was 1424 / 1424) |
| `## 5. Results` | exactly 1 |
| `r6:` / `<!--` / `[@` | 0 / 0 / 0 |
| `doi:` | 73 (unchanged; no proposal adds a cited identifier) |
| `arXiv:` | 85 (unchanged) |
| Tables | Table 1 to Table 11, each once, in order (no table added) |
| Figures | Figure 1 (Section 3.1), Figure 2 (Section 4.4), in order; text references only to Figures 1 and 2 |
| "diagnostic P019" | 0 left; "P019" occurs twice, both "(one X8 cell, prompt P019)" |
