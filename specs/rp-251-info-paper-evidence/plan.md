# Implementation Plan: RP-251 information-only findings (paper and evidence)

**Branch**: `research/rp-251` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

For each of the six child items RP-495..RP-500 (the ledger split of RP-251), check that the paper records cite the
measured result with its denominator and limit as the child acceptance says, give each one outcome, distil a short rules file, and
write a status file. No product change, no build, no binary run.

## Technical Context

**Language/Version**: none (document analysis); read-only `git show`, `git grep`, `git ls-tree` and plain text reads
**Primary Dependencies**: git; the paper records (argument nodes, experiments.md, adversarial-review.md,
paper-code-mismatches.md, artifact-manifest.json); the main ledger for MG pass states
**Storage**: three text outputs: outcomes TSV, rules markdown, status markdown
**Testing**: one outcome line per child (6 lines), size check on the rules file
**Target Platform**: research/paper branch (outcomes and spec stay off main; the rules file goes to main)
**Project Type**: research record
**Performance Goals**: n/a
**Constraints**: holdout never touched; no builds, tests or product binaries; no paid calls; no push; no sub-agents;
edit only the spec folder, `docs/lab/paper/findings/RP-251-outcomes.tsv` and `docs/lab/paper/rules/RP-251-info-paper-evidence.md`
**Scale/Scope**: 6 child items (X1, X3, X4, X5/X8, X6, X7); the other 40 parent rows were dropped by the owner split

## Constitution Check

- I-IV (toolchains, offline core, engines, MIDI correctness): not touched; no code changes. PASS.
- V (evidence-backed delivery): every outcome carries a file:line or recorded result. PASS.
- VI (honest, no unsupported claims): rows whose cited feature is only partly present are named, not passed over. PASS.
- VII (provenance): sources are cited by path and line or blob id; no copied source text beyond short phrases. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

```text
specs/rp-251-info-paper-evidence/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, status.md
├── contracts/outcomes-format.md
└── checklists/
docs/lab/paper/findings/RP-251-outcomes.tsv     (research/paper only)
docs/lab/paper/rules/RP-251-info-paper-evidence.md   (goes to main)
```

**Structure Decision**: single research record; no source tree.

## Method

1. For each child, read its experiment section in `docs/lab/paper/experiments.md` (X1 289, X3 323, X4 345, X5 377,
   X6 396, X7 428) and `docs/lab/paper/exp/x8-results.md` for X8.
2. Read the argument node line the child's finding keys point to, and the manuscript or technical report wording.
3. Read the adversarial review match rows (`docs/lab/paper/adversarial-review.md`) against the hashed result files.
4. Compare each number and limit with the child acceptance; outcome closed if all are cited, reopened if a recorded
   result contradicts the text, a paper wording gap (number cited without denominator or limit) keeps the child open with the gap
   named; paper edits are research's own, so it is never an MG ask.
5. Write the outcomes table, the rules file and status.md with the proposed ledger status per child.

## Complexity Tracking

None.
