# Implementation Plan: Argument node C19 (provenance and similarity screening: overlap risk, not originality)

**Branch**: `research/paper` (Spec Kit dir `rp-136-c19-argument`; ledger RP-136) | **Date**: 2026-12-03 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-136-c19-argument/spec.md`

## Summary

After RP-110..RP-113 are implemented, write `docs/lab/paper/argument-nodes/C19.md`: a six-field node (final wording,
warrant, qualifiers, strongest counterargument with response, experiments, edges) of at most 275 words in the style of
the existing nodes, with every statement traced in `specs/rp-136-c19-argument/trace.md` to a counted matrix link, a
`counterarguments.md` entry, an X1-X7 result or the preregistration's deferred-arm record. `argument-map.md` is not
edited. Research only: no code, no builds, no git writes. Implementation waits for "proceed" and for the four evidence
features.

## Technical Context

**Language/Version**: none to build; Markdown authoring; Python 3 stdlib (`python -I`) for word counts.

**Primary Dependencies**: `claim-evidence-matrix.csv` (counted links), `lit/C19.json` (revised claim, notes, merged
links), `counterarguments.md` (C19), `experiments.md` (X1, X4), `preregistration.json` (RQ19 deferred arm),
`argument-map.md` (pillars and dependency structure), existing nodes `argument-nodes/C01.md`..`C07.md` (style).

**Storage**: new file `docs/lab/paper/argument-nodes/C19.md`; trace `specs/rp-136-c19-argument/trace.md`.

**Testing**: six fields present; word count of the six fields at most 275; every sentence has a trace row; edges each
have relation, justification and status; `ctest --preset windows-msvc-release -R "^(governance|docs)\."` unaffected.

**Target Platform**: research worktree `C:/GIT/MidiGenesis/.claude/worktrees/research-paper` (branch research/paper,
owner rule 2026-12-03).

**Project Type**: research argument node.

**Performance Goals**: none (no network calls).

**Constraints**: no edits to `argument-map.md` or any other paper file; merged-but-unreviewed links only marked
provisional and never the sole support; no legal, originality or aesthetic claim; `.specify/feature.json` persist step
skipped.

**Scale/Scope**: 1 node, about 250 words; 4 reasons; 4 edges.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | N/A: no product build |
| II Offline core / VII privacy | PASS: no network use |
| V Evidence-backed delivery | PASS (adapted): every statement traced to a counted link, register entry or X result |
| VI Honest claims | PASS: the deferred screening arm and the non-music provenance basis are stated; no originality or quality claim |
| VII License/provenance | PASS: no copied text; MIT preserved |
| Research lead boundary | PASS: no src/, CMake, presets, tests, MG IDs |

Post-design re-check (after Phase 1): PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-136-c19-argument/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/c19-node.md
├── checklists/requirements.md, checklists/argument.md
├── trace.md          (created at implement: statement trace)
└── tasks.md
```

### Research artifacts touched (repository)

```text
docs/lab/paper/argument-nodes/C19.md   new node file (created at implement)
inputs (read only): claim-evidence-matrix.csv, lit/C19.json, counterarguments.md, experiments.md,
                    preregistration.json, argument-map.md, argument-nodes/C01.md..C07.md
```

**Structure Decision**: follow the parent contract (`specs/rp-002-argument-nodes`) and the existing node format.

## Complexity Tracking

None.
