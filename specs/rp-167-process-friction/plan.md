# Implementation Plan: RP-167 Process friction - where engineering time goes

**Branch**: `research/paper` (research feature RP-167) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-167-process-friction/spec.md`

## Summary

Mine the local record (origin/main commit history, the ledger history stored in git, checkpoints, CLAUDE.md lessons) with one deterministic helper, `docs/lab/eng-support/tools/rp167_mine.py`, that writes `docs/lab/eng-support/rp167-data.json`. Write the report `docs/lab/eng-support/process-friction.md` from that JSON: attempts, second gates by cause, start-to-pass times, reopens, conflicting files, rework commit classes, top 5 sinks and at least 5 proposals. A second helper, `rp167_check.py`, verifies that every numeric line of the report carries a reference and that the cause totals add up.

## Technical Context

**Language/Version**: Python 3 standard library, run with `python -I`
**Primary Dependencies**: local `git` (2.38+ for `merge-tree --write-tree`); no third-party packages
**Storage**: JSON output file next to the report
**Testing**: `rp167_check.py` self-check; re-run reproducibility (same revision gives byte-identical JSON); `ctest --preset windows-msvc-release -R "^(governance|docs)\."` is not required because no build-tree exists in this worktree and no governed file changes (documented in status.md)
**Target Platform**: Windows, Git Bash or PowerShell
**Project Type**: research analysis (doc-only)
**Performance Goals**: full run under 5 minutes (about 65 ledger snapshots and about 340 merge replays)
**Constraints**: no network, no provider calls, no product, test, CMake, scripts/ or ledger change; read the ledger only through `git show <rev>:.autonomy/ledger.json`
**Scale/Scope**: about 1924 commits, 643 ledger features, 65 ledger-history commits, 341 merge commits

## Constitution Check

- I Native Windows toolchain: not affected (no product build).
- II Local-first, offline: PASS, the helper reads only local git objects.
- V Test-first, evidence-backed: PASS, the check script is written with the miner and the report cites commit hashes and ledger IDs.
- VI Honest, measurable quality: PASS, every count is reproducible; lower bounds (usage-limit interruptions) are labelled as such.
- VII Provenance and privacy: PASS, no personal data beyond commit hashes and subjects; no credentials files read.
- Research boundary (CLAUDE.md research lead section): PASS, outputs only under docs/lab/eng-support and specs/rp-167-process-friction.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-167-process-friction/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/rp167-data.schema.md
├── checklists/
├── tasks.md
└── status.md
```

### Outputs

```text
docs/lab/eng-support/
├── process-friction.md          # the report
├── rp167-data.json              # miner output (pinned revision)
└── tools/
    ├── rp167_mine.py            # miner
    └── rp167_check.py           # report self-check
```

**Structure Decision**: two scripts, one JSON, one report; nothing outside these paths.

## Complexity Tracking

None.
