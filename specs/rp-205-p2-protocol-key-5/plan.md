# Implementation Plan: P2 protocol check and key-5 release facts (RP-205, CR-25)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

One research file, `docs/lab/research-review-audit/lanes/p2-check-key5-release.md`, with two parts: (A) the check of
the lead's committed P2 protocol (`docs/lab/engineering/runs/p2-protocol.md`, main c58e70a8d) against CR-25 and the
alloc row; (B) the key-5 release record with four fact rows F1..F4 (b109 §4 wording), left "not released" until the
lead reports each fact after O, P5 and P2 reconcile. Lead asks go to `handoff.md`.

## Technical Context

**Language/Version**: none (Markdown; `git`, `sha256sum`, `grep` for receipts)
**Primary Dependencies**: lead's P2 protocol and order file on main; lead's driver/test files in `C:/GIT/MidiGenesis-tmp/`
(hashed, summary lines only); b109 §4; steer.md 844e3741f §2; RP-204's `lanes/p5-check.md`
**Storage**: Markdown in the repository
**Testing**: quickstart receipts reproduce hashes and counts
**Target Platform**: Windows, Git Bash
**Project Type**: research documentation
**Constraints**: outcome-blind (no run folder, index, cells file, run-log result field, rulings-2026-12-10.md); holdout
pruned; no build, binary, token, ctest, send, key or ledger action; no lead-owned or frozen file edited; no commit
**Scale/Scope**: one record file, one handoff note

## Constitution Check

| Principle | Check |
|---|---|
| I, II | No build, binary or provider call. Pass |
| V | Each verdict and fact cites a path, commit, sha256 or the lead's report. Pass |
| VI | P2 labelled exploratory, not evidence; "not released" until 4 of 4. Pass |
| VII | Owner words only as the lead's committed protocol quotes them. Pass |
| Workflow | Eight skills; research implements nothing in product or lane code. Pass |

Re-check after design: pass.

## Project Structure

```text
specs/rp-205-p2-protocol-key-5/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, handoff.md, status.md
└── checklists/
docs/lab/research-review-audit/lanes/p2-check-key5-release.md   # deliverable
```

**Structure Decision**: beside RP-204's `lanes/p5-check.md`; lead protocols stay in their single home.

## Complexity Tracking

None.
