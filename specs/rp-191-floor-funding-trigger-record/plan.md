# Implementation Plan: RP-191 floor and funding-trigger record

**Branch**: `research/paper` (worktree, no new branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-191-floor-funding-trigger-record/spec.md`

## Summary

Write one dated research record, `docs/lab/research-review-audit/study400-floor-trigger-record.md`, that (1) quotes
the owner's study floor (decision 1, 14:58 EST) word for word from steer.md 844e3741f §5; (2) quotes every H1 owner
literal of b136 word for word with its EST time and first-appearance commit, the superseded 17:50 X exposure line
labelled; (3) lists the sealed trigger rule T1-T6, amendments 001-004 and the 003 draft with sealing commit, blob id
at sealing, blob id now and sha256, all checked equal; (4) gives amendment 003 one disposition (owner-approved, per
the clarification) with source, and states research's reading of the rule set against decision 1; (5) records the
F0b-4 receipt search. Read-only git queries supply all values; nothing sealed is edited.

## Technical Context

**Language/Version**: Markdown; read-only `git` queries (`git show`, `git rev-parse <commit>:<path>`, `git hash-object`,
`git log`); `sha256sum`
**Primary Dependencies**: steer.md at 844e3741f (and 93335f23b for the legacy-design lines), b136-h1-literals.md
history, the six trigger files
**Storage**: one tracked Markdown file under docs/lab/research-review-audit/ plus this spec folder
**Testing**: quickstart.md checks (literal byte comparison, blob comparison, receipt search)
**Target Platform**: Windows 11 worktree (Git Bash)
**Project Type**: research documentation record
**Performance Goals**: none
**Constraints**: outcome-blind; holdout pruned and never opened; no edits to sealed/frozen/registered files; no new
owner literal; no commit by this agent; no rulings-2026-12-10.md read
**Scale/Scope**: 16 literal lines + 1 confirmation + 1 superseded line; 6 trigger files

## Constitution Check

- I/II/III/IV (toolchain, offline core, engines, MIDI): not touched (no src/, CMake, tests). PASS
- V (evidence-backed): every value comes from a named commit and is re-checkable (quickstart). PASS
- VI (no unsupported claims): owner words quoted, not paraphrased; research's reading is labelled as research's, not
  an owner literal. PASS
- VII (provenance, privacy, licence): commits and blob ids cited; no personal data; MIT untouched. PASS
- Workflow: all eight Spec Kit skills; research lead commits. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-191-floor-funding-trigger-record/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── tasks.md
├── status.md            (written at implement)
└── checklists/
    ├── requirements.md
    └── record.md
```

### Deliverable

```text
docs/lab/research-review-audit/study400-floor-trigger-record.md   (new)
```

No contracts/ folder: the feature exposes no interface; the record's section layout in data-model.md is its only
shape.

## Complexity Tracking

None.
