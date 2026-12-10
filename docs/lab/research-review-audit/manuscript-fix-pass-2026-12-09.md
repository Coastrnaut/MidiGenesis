# Manuscript fix pass, 2026-12-09

Research, 2026-12-09 (EST). This pass applied three committed fix queues to `docs/lab/paper/manuscript.md`, and to the
copy of each passage in `docs/lab/paper/technical-report.md`:

- Queue 1: [rev17-delta-check.md](rev17-delta-check.md), fixes 1-11.
- Queue 2: [c05-c20-manuscript-edits.md](c05-c20-manuscript-edits.md), text edits 1-8 and edit 9 (references).
- X4: [experiments-discrepancies.md](experiments-discrepancies.md), item 1 (manuscript line ~1985).

Each edit was matched on its old text, never on a line number. An edit is applied only when its old text occurs exactly
once in the file. Where to look in the technical report came from
[technical-report-assembly.md](technical-report-assembly.md), and every old text was also searched for in that file.
Nothing was built, run or committed.

## Result

- **Applied: 29.** 25 in `manuscript.md` (11 from Queue 1, 8 from Queue 2, 5 references, 1 X4) and 4 in
  `technical-report.md` (Queue 2 edits 5, 6 and 8, and X4).
- **Skipped: 0.** No old text was found more than once. No old text was missing from the file whose section it
  names.
- **Not present in the technical report: 16.** Queue 1 fixes 1-11 and Queue 2 edits 1-4 and 7 sit in manuscript
  sections the split map leaves in the manuscript (abstract, Sections 1, 4, 5, 8, 9 items 1-20, 10 and the
  reproducibility statement). The search found no copy, so nothing was needed. The technical report has no References
  list, so edit 9 applies only to the manuscript.

Drift-test constraints ([rev16-split-map.md](rev16-split-map.md) section 4.1), checked before and after the pass:

| Check | Before | After |
|---|---|---|
| Lines equal to `## 5. Results` in `manuscript.md` | 1 | 1 |
| `r6:` markers in `manuscript.md` / `technical-report.md` | 0 / 0 | 0 / 0 |
| HTML comments in `manuscript.md` | 0 | 0 |
| `[@key]` citations in `manuscript.md` / `technical-report.md` | 0 / 0 | 0 / 0 |

The technical report's 8 HTML comments are from the assembly; this pass left them unchanged. Line endings were kept:
CRLF in the `manuscript.md` working copy and LF in `technical-report.md`.

## Log

MS = `manuscript.md`; TR = `technical-report.md`. Anchors are short quotes of the old text.

| # | Source | File | Anchor (old text) | Result | Note |
|---|---|---|---|---|---|
| 1 | Q1 fix 1 | MS | "This report does not answer it: no arm compared plans with direct note writing, roles with one" (abstract) | applied | The queue gives the old text as a table cell. It was matched with the file's line break after "roles with one", the only whitespace difference. New text as queued |
| 2 | Q1 fix 2 | MS | "No arm compares plans with direct note writing, roles with one generalist, or models" (Introduction) | applied | Matched with the file's line break after "or models", as in row 1. New text as queued |
| 3 | Q1 fix 3 | MS | "5. That roles, tools, critics or several agents help. Those comparisons did not run at matched budget." (Section 9) | applied | New text as queued, with a list continuation indent |
| 4 | Q1 fix 4 | MS | "Items 26-31 (2026-12-08) and 32-34 (2026-12-09, on the main branch)" (Section 4.5) | applied | 32-34 changed to 32-35 |
| 5 | Q1 fix 5 | MS | "Arms A+B, D and C as run under items 32-34;" (SLOT G) | applied | 32-34 changed to 32-35 |
| 6 | Q1 fix 6 | MS | disclosure row "\| 34 \| Arm C admitted on measured cost" (Section 5.13) | applied, row added after item 34 | The wording comes from deviation item 35 in `git show main:docs/lab/paper/deviations.md` (line 236), not from the queue. Item 35 has these facts: RP-031 and the paid supplement; pinned id `claude-opus-5-5`, "the newest Opus in the official model list on 2026-12-09"; the step-0 preflight and `--model` on every bench and aisong line; "a per-line check that every requested and served model id equals the pin"; "without a live `connect` selection"; "the results are exploratory". The queued row matched these facts. It was reworded closer to the item and given the item's "RP-031 and the paid supplement" subject |
| 7 | Q1 fix 7 | MS | "The RC1 runs used a different build: the frozen release-candidate build, not `f30c9b8d`." (Section 4.2, SLOT B) | applied, rule changed from the queue | See "Fix 7: the rule" below. New text: "The RC1 runs use a different build from `f30c9b8d`: the frozen release-candidate build. By the operator contract, a run whose environment check against the freeze record fails before it starts is recorded as not run (environment mismatch)." |
| 8 | Q1 fix 8 | MS | "The RC1 exploratory runs (the 42 Round 6 entries, the paid supplement and RP-031, on the frozen release-candidate" (abstract, before SLOT A) | applied | Matched with the file's line break before "build)". New text as queued |
| 9 | Q1 fix 9 | MS | "4 on syntax" / "(all after truncated earlier turns), 3 on unknown names" (Section 5.8) | applied | As queued |
| 10 | Q1 fix 10 | MS | "A standard MIDI file does not keep the chord map, motif records, ..." (Section 8, limitation 16) | applied | Matched with the file's line break and indent after "chord". The new text keeps that layout |
| 11 | Q1 fix 11 | MS | "were read from the raw MG-286 cell file on 2026-12-03." (Section 5.8) | applied | As queued |
| 12 | Q2 edit 1 | MS | "so LLM outputs are recorded, not reproducible. Repetition on one" (Section 5.1) | applied | As queued |
| 13 | Q2 edit 2 | MS | "10. Determinism beyond one machine and build, or for the LLM step." (Section 9) | applied | As queued |
| 14 | Q2 edit 3 | MS | "and LLM results remain recorded, not reproducible. The registered primary question" (Section 10) | applied | As queued |
| 15 | Q2 edit 4 | MS | "the model step is not reproducible." (reproducibility statement, mid-line) | applied | Only the quoted sentence was replaced. The queued new text has a line break inside it; it was left out so that the mid-line sentence stays on one line. The words are as queued |
| 16 | Q2 edit 5 | MS | "so LLM results are recorded, not" (Appendix G.1) | applied | As queued. It keeps the Khatchadourian and Franco sentence, so the optional fifth reference was added (row 25) |
| 17 | Q2 edit 5 | TR | same passage (Section 6.1) | applied | The copy in the technical report reads "manuscript Section 3.4" (assembly cross-reference change), so the old and new texts were matched and written with that prefix. The words are otherwise as queued |
| 18 | Q2 edit 6 | MS | "LLM results remain" / "recorded, not reproducible." (Appendix I.5) | applied | As queued |
| 19 | Q2 edit 6 | TR | same passage (Section 9.5) | applied | As queued |
| 20 | Q2 edit 7 | MS | "interpreters, not note inspection. None of this tests" (Section 5.11) | applied | As queued |
| 21 | Q2 edit 8 | MS | "al. 2023). Musical diagnoses are untested, and validators err in both directions." (Appendix G.11) | applied | As queued |
| 22 | Q2 edit 8 | TR | same passage (Section 6.11) | applied | As queued |
| 23 | Q2 edit 9, Gond | MS | inserted before "- Zhibin Gou," (after Glatard) | applied | Checked against `sources.json` `doi:10.1145/3830418.3843901`: the four authors, 2026, the title, SOSP 2026 pp. 916-931, the DOI and arXiv 2601.17768 (v2 read) all match |
| 24 | Q2 edit 9, Laban | MS | inserted before "- Alexander Lerch," (after Kung) | applied | Checked against `arxiv:2604.15597`: the three authors, 2026, the title, arXiv preprint and the id all match |
| 25 | Q2 edit 9, Khatchadourian (optional) | MS | inserted before "- Arpandeep Khatua," (after Keller) | applied, placed differently from the queue | Checked against `arxiv:2511.07585`: the two authors, 2025, the title, arXiv preprint with the AI4F at ACM ICAIF 2025 comment, abstract only, and the id all match. The queue put it after Karystinaios and before Keller, which breaks alphabetical order (Keller < Khatchadourian). It went after Keller and before Khatua instead (Khatc < Khatu) |
| 26 | Q2 edit 9, Rajesh | MS | inserted before "- Inioluwa Deborah Raji," | applied | Checked against `arxiv:2610.29060`: 2026, the title, arXiv preprint and the id match. The first six authors match; `sources.json` has a seventh (Derek Hoiem), which the entry covers with "et al.", the list's style after six names (as for Gou). Rajesh sorts before Raji (e < i) |
| 27 | Q2 edit 9, Rover | MS | inserted before "- Dimitri von Rütte," (after Raji) | applied | Checked against `doi:10.21203/rs.3.rs-9096283/v1`: the five authors, 2026, the title, Research Square preprint not peer reviewed, abstract only, and the DOI all match. Rover < Rütte |
| 28 | X4 (discrepancies item 1) | MS | "Every edit in every class was the same velocity change to one note," / "so the classes differ only in their fault." (Appendix G.4) | applied | New text: control, stale and locked edits each change one note's velocity by a random nonzero amount (-20 to +20, drawn per case and kept within 1-127); invalid edits make no velocity change and inject one of 10 field or id faults instead; so the stale and locked classes differ from the controls only in their fault. Source: `exp/x4_run.py` lines 123-129 and 132-165, as cited in the discrepancies file. This agrees with manuscript Section 5.4 |
| 29 | X4 | TR | same passage (Section 6.4) | applied | As row 28 |

## Fix 7: the rule

The queue proposed "the frozen release-candidate build, unless a run's own record names another". It cited the
"Round 8 plan section 2.1", which allows a minimal isolated change during RC1 if the version and affected runs are
recorded. That wording is in the older plan text (`main:docs/lab/engineering/rounds/round8/round8-master-plan.md`
line 51, last changed at 47f7c4d66, 12:10 EST). The owner-approved Round 8 baseline on `round8/refactor` (73926b254,
16:53 EST), which CLAUDE.md names as the active plan, no longer has it. Its section 2.1 says "current execution
restrictions are not relaxed mid-run", "no runtime/toolchain changes" and "no changes to frozen candidate or live run
instructions from this plan", and records a failed per-run environment check as not_run/environment_mismatch. That
plan also says not to derive execution rules from it. The rule that governs the runs is in the operator contract
(`main:docs/lab/engineering/rounds/round6/operator/operator-contract.md` item 9, lines 125-147). Before each run of
record it reruns `mg_evidence freeze-env` and compares it with the committed freeze-env.json; a mismatch is recorded
`not_run` with the reason `environment_mismatch`. Deviation 35 names the frozen build 3190b5597 as the build the
paid runs used. The manuscript sentence now gives that rule with the contract as its source, uses the present tense
(fix 7's tense finding), and drops the "unless a run's own record names another" exception, which no current text
supports. SLOT B still asks for the build "as recorded per run".

## Notes

- `docs/lab/research-review-audit/goldens-second-pass.md` shows as modified in the working tree. Another session
  changed it; this pass did not touch it.
- Optional items not taken: the J.3 contrary-entry list (Queue 2, "C20 places checked") and the I.3 tool sentence
  (Queue 2, "C05 places checked"). The songwriter-guide addition is outside the files this pass may edit.
- No RC1 outcome is stated or predicted. The added text describes registered arms, rules and the pinned model id only.
