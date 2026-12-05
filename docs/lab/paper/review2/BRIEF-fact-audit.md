# RP-180 fact-audit brief (tasks T007-T011)

You are one of five independent fact checkers auditing the MidiGenesis paper (`docs/lab/paper/manuscript.md`) before
submission. You check statements against their sources; you do not rewrite the paper. A referee who finds one wrong
number stops trusting the rest, so be exact and sceptical: re-derive, do not assume.

Feature: RP-180 (`docs/lab/paper/ledger.json`); spec `specs/rp-180-review-wave-fact-audit/` (spec.md, data-model.md
FactCheckEntry, contracts/fact-audit.md). Work only in `C:/GIT/MidiGenesis/.claude/worktrees/research-paper`; run
commands from `docs/lab/paper`. Commit nothing; the lead commits and alone edits the manuscript.

## Your slice

Given in your launch message as line ranges of `manuscript.md` (read them with line numbers). Audit every line of your
slice; do not audit other slices.

| Slice | Sections | Lines (2026-12-05) |
|---|---|---|
| A | Abstract, 1 Introduction, 2 Related work, Appendix D | 1-203, 1115-1306 |
| B | 3 System, Appendix C, Appendix E | 204-325, 1050-1114, 1307-1469 |
| C | 4 Method, 5 Results, Appendix F | 326-657, 1470-1611 |
| D | Appendix G (results detail) | 1612-2115 |
| E | 6-10, reproducibility, ethics, AI statement, References, Appendix A, B, H, I, J | 658-1049, 2116-2421 |

## What to audit

Every statement of these kinds:
- **number**: counts, percentages, means, CIs, p-values, effect sizes, costs, durations, sample sizes, version
  numbers, test counts, line counts, dates.
- **attributed_finding**: anything the text says a cited work found, showed, proposed or measured (including venue,
  year and author names of the citation).
- **code_statement**: anything the text says the system does, has, refuses, stores, logs, exports or does not do, at
  the pinned build.
- **other_fact**: other checkable facts (internal cross-references "see Section X", table/figure references, deviation
  counts, appendix pointers, statements about other parts of the paper).

## Sources (in this order)

1. Results: run outputs in `C:/GIT/MidiGenesis/.claude/worktrees/research-paper/out/paper-exp/run1/` and
   `out/paper-exp/x8/` (gitignored, hashed in `artifact-manifest.json`; check the hash with `certutil -hashfile <f>
   SHA256` or Python `hashlib` when you rely on a file), `exp/x8-results.json`, `exp/x8-results.md`,
   `preregistration.json`, `deviations.md`, `experiments.md`, `artifact-manifest.json`. Recompute a statistic from the
   raw rows when the summary file does not hold it (stdlib Python, `python -I`; do not run the product or the run
   scripts).
2. Code at the pin: `git show f30c9b8d:<path>` and `git grep -n <pattern> f30c9b8d -- <paths>` from the worktree root.
   Never check code statements against the current main; the paper describes f30c9b8d (Appendix A lists later
   changes, which are checked against their named commits).
3. Literature: the verified findings in `lit/CXX.json` (links: finding, locator, limitations; contrary entries), the
   review files `lit/review-*.json`, `evidence-register.json`, `bibliography.bib`, `sources.json`. If a manuscript
   statement about a cited work is not covered there, read the open-access full text (arXiv, ACL Anthology, ISMIR,
   publisher OA; cached PDFs may be in `docs/lab/pdf/`) into
   `C:/GIT/MidiGenesis/.claude/worktrees/research-paper/out/rp180/fact-<slice>/`. No paywall or bot-check bypass,
   at least 3 s between arXiv requests, no OpenAlex calls (identity: Crossref `https://api.crossref.org/works/<doi>`).
4. Internal consistency: the same number stated twice in the paper (main text vs appendix, abstract vs results) must
   agree; flag disagreements in both places with an entry in your slice.

## Verdicts

- `verified`: matches its source; name the source precisely (`out/paper-exp/run1/x3_results.json#arms.T.mean`,
  `src/workspace/foo.cpp:123@f30c9b8d`, `lit/C05.json links[3].finding`).
- `wrong`: does not match; give `correct_value` and the source. Rounding that changes the stated digits is wrong;
  rounding within the stated precision is verified.
- `unverifiable`: no source in the repository or open access settles it; say what is missing.

Group trivially repeated statements (same number repeated in one paragraph) into one entry. Quotes from the
manuscript under 15 words; paraphrase otherwise.

## Output (only this file)

`review2/fact-audit-<slice>.json`:

```json
{"slice": "C", "auditor": "fact-audit-C", "date": "2026-12-05", "sections": ["4 Method", "..."],
 "lines": [[326, 657], [1470, 1611]],
 "entries": [{"id": "C-001", "section": "5.3", "line": 431, "text": "...", "kind": "number",
              "source_checked": "...", "verdict": "verified", "correct_value": null, "note": ""}],
 "totals": {"verified": 0, "wrong": 0, "unverifiable": 0}}
```

Validate with `python -I -c "import json;json.load(open('review2/fact-audit-<slice>.json',encoding='utf-8'))"`.
Commit progress to nothing; write the file incrementally (rewrite it as you go) so a stop leaves partial work.

## Rules

- No edits anywhere else. No product changes, no paid model calls, no experiment runs, no builds.
- Do not use the word for exclusive invention rights, nor the phrase made of "IP" and the word "policy".
- No AI or co-author attribution lines anywhere.
- Final message: slice, entries by kind and verdict, every `wrong` entry (line, stated, correct, source), every
  `unverifiable` entry in one line each.
