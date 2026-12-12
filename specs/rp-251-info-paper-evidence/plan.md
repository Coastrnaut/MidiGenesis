# Implementation Plan: RP-251 information-only findings (paper and evidence)

**Branch**: `research/rp-251` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Re-read each of the 46 information-only rows of `docs/lab/paper/findings/RP-251.tsv` against its cited lines, the
recorded experiment results and the current code at main, give each one outcome, distil a short rules file, and
write a status file. No product change, no build, no binary run.

## Technical Context

**Language/Version**: none (document analysis); read-only `git show`, `git grep`, `git ls-tree` and plain text reads
**Primary Dependencies**: git; the paper records (argument nodes, experiments.md, adversarial-review.md,
paper-code-mismatches.md, artifact-manifest.json); the main ledger for MG pass states
**Storage**: three text outputs: outcomes TSV, rules markdown, status markdown
**Testing**: row-key parity check (46 keys in, 46 keys out, same order), size check on the rules file
**Target Platform**: research/paper branch (outcomes and spec stay off main; the rules file goes to main)
**Project Type**: research record
**Performance Goals**: n/a
**Constraints**: holdout never touched; no builds, tests or product binaries; no paid calls; no push; no sub-agents;
edit only the spec folder, `docs/lab/paper/findings/RP-251-outcomes.tsv` and `docs/lab/paper/rules/RP-251-info-paper-evidence.md`
**Scale/Scope**: 46 rows in three groups: 18 evidence-register idea rows, 17 argument-node rows, 11 review-cycle blobs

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

1. Group A (rows 1-18, evidence-register ideas): for each, read the inventory evidence
   (`docs/lab/idea-inventory/parts/dr-s16/ideas.tsv`), check each cited file and line at main, and check the MG
   pass state in main's ledger. Moved lines or files count as present.
2. Group B (rows 19-35, argument nodes): read the node line at research/paper HEAD, compare its number with the
   recorded check (experiments.md, adversarial-review.md, manifest), and compare any code statement with main and
   with `docs/lab/round6/paper-code-mismatches.md`.
3. Group C (rows 36-46, review-cycle blobs): `git show` each blob; confirm it is an immutable record and that no
   later record contradicts the reading; check the reopen condition for a live request.
4. Write outcomes, commit at row 25 and at row 46; distil rules; write status.md.

## Complexity Tracking

None.
