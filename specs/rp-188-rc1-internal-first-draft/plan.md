# Implementation Plan: RC1 internal first draft and review (RP-188)

**Branch**: `research/paper` (worktree; no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-188-rc1-internal-first-draft/spec.md`

## Summary

Write one disposition register that maps the 17 b139 findings, the 15 b133 items and the 4 RP-C items to their status,
current location and commit, and one non-writer re-check record that verifies every changed place against its source,
lists every RC1 slot and screens both paper files for outcome sentences. Fix any defect found (doc-only) and log it.
No new evidence, no run output read.

## Technical Context

**Language/Version**: Markdown documents; read-only `git show`, `git log`, `grep` for locating lines
**Primary Dependencies**: review records in `docs/lab/research-review-audit/agents-1210b/` (b115, b118, b123, b133,
b137, b138, b139, b142, b29, b70, b76); `docs/lab/paper/manuscript.md` (CRLF), `docs/lab/paper/technical-report.md`
(LF); sources they cite (repository files at the named commits, `paper/deviations.md`, `paper/evidence/literature/*`)
**Storage**: two new Markdown notes in `docs/lab/research-review-audit/agents-1210b/`
**Testing**: row counts (17, 15, 4); `git cat-file -t <commit>` for every cited commit; slot list count; outcome screen
result; CR/LF counts before and after any paper edit; `grep -c "\- \[ \]"` = 0 on the checklists
**Target Platform**: Windows 11 worktree (Git Bash)
**Project Type**: research documentation review
**Performance Goals**: finish before 23:59 EST 2026-12-10
**Constraints**: outcome-blind (no run outputs, cells file, MidiGenesis-out, rulings outcome sections, holdout path);
no frozen or registered file edited; no builds, tokens, ctest or paid calls; no commit (lead commits); no AI attribution
**Scale/Scope**: 36 register rows; about 32 re-checked places; 2 files screened (about 4,000 lines)

## Constitution Check

- I-IV (toolchains, offline core, engines, MIDI): not touched (no src/, CMake, tests). PASS
- V (evidence-backed delivery): every disposition cites a commit; every verdict cites a file:line. PASS
- VI (honest quality, no unsupported claims): the feature's purpose; outcome sentences screened to 0. PASS
- VII (provenance, privacy, licence): no personal data; quotations short; MIT untouched. PASS
- Workflow: all eight Spec Kit skills; checklists ticked before implement. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-188-rc1-internal-first-draft/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── tasks.md
├── status.md
└── checklists/
    ├── requirements.md
    └── review.md
```

### Deliverables

```text
docs/lab/research-review-audit/agents-1210b/
├── rp188-disposition-register.md   # FR-001..FR-004
└── rp188-recheck.md                # FR-005..FR-009
docs/lab/paper/manuscript.md        # only if the re-check finds a defect (CRLF kept)
docs/lab/paper/technical-report.md  # only if the re-check finds a defect (LF kept)
```

**Structure Decision**: two working notes in the existing review folder, named by feature id; no new top-level doc.

## Phases

- Phase 0 (research.md): sources and decisions (re-check scope, slot markers, outcome screen method).
- Phase 1 (data-model.md, quickstart.md): register and re-check row shapes; validation steps. No contracts: the
  feature exposes no interface.

## Complexity Tracking

None.
