# Implementation Plan: Research review of the 12 F0 sub-check receipts (RP-200)

**Branch**: `research/paper` (worktree, no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-200-12-f0-sub-check/spec.md`

## Summary

Write one research-owned review table for the 12 F0 sub-checks (plus MG-1096 as a separate row 13) with rule text,
expected value, source cite, predecessor ids, reported state (b103 §4.3), receipt columns, reviewer role and verdict.
All verdicts start OPEN because no receipt exists. Write an engineering handoff note naming the receipt each
predecessor id must deliver. Later, as receipts land, a non-writer reviewer fills receipt and verdict cells (blocked
tasks). No code, no builds, no binaries, no sends.

## Technical Context

**Language/Version**: Markdown text only (no scripts written)
**Primary Dependencies**: git read-only queries (`git log`, `git show <commit>:<path>`) and `sha256sum` for receipt hashes
**Storage**: tracked Markdown under `docs/lab/research-review-audit/rp-200/` and this spec folder
**Testing**: manual recount of rows and verdicts (quickstart.md); `grep -c` checks named there
**Target Platform**: Windows 11 research worktree (Git Bash)
**Project Type**: research review document
**Performance Goals**: none
**Constraints**: outcome-blind (no cells file, MidiGenesis-out, rulings outcome sections, RC1 results); holdout pruned in
every search; no edits to frozen/registration-listed files or to src/, tests/, tools/, scripts/, CMake, MG specs/;
writer never records a verdict
**Scale/Scope**: 12 rows + 1 separate row; about 12 predecessor ids

## Constitution Check

- I/II/III/IV (toolchain, offline core, integrations, MIDI correctness): not touched (no product change). PASS
- V (evidence-backed): every closure requires a committed receipt with sha256; prose closes nothing. PASS
- VI (no unsupported claims): verdicts start OPEN; reported FAIL/BLOCKED kept verbatim and apart. PASS
- VII (provenance, privacy, licence): sources cited by path and commit; no secrets, no run output. PASS
- Workflow: full Spec Kit flow; research lead commits. PASS

Post-design re-check (after data-model.md, contracts/): unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-200-12-f0-sub-check/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/review-table.md   # column contract of the review table
├── handoff-engineering.md      # receipts owed per predecessor id
├── checklists/
└── tasks.md
```

### Research deliverables

```text
docs/lab/research-review-audit/rp-200/
└── f0-receipt-review.md        # the 12 + 1 row table, counts line, review log
```

**Structure Decision**: one table file in its own research folder; the handoff note stays in the spec folder (FR-008).

## Complexity Tracking

No violations.
