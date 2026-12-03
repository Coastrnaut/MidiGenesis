# Implementation Plan: Argument node C06 (RP-123)

**Branch**: `research/paper` (Spec Kit dir `rp-123-c06-argument`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-123-c06-argument/spec.md`

## Summary
After RP-058..RP-061 are implemented, write the six-field C06 node to `docs/lab/paper/argument-nodes/C06.md` using the
block format of `specs/rp-002-argument-nodes/contracts/argument-node.md`: one-sentence final wording with the
aesthetics half stated as untested, a warrant joining R1-R4, qualifiers, the C06 register counterargument with partial
concession, X4 and X6 as substrate evidence only (no X tests revision), and edges to C05, C09 and C13.

## Technical Context
**Language/Version**: Markdown; Python 3 stdlib for a word count
**Primary Dependencies**: `lit/C06.json` (after RP-058..RP-061), `claim-evidence-matrix.csv`, `counterarguments.md`,
`experiments.md`, `argument-map.md` (read only)
**Storage**: new file `docs/lab/paper/argument-nodes/C06.md`
**Testing**: contract [contracts/node.md](contracts/node.md); [quickstart.md](quickstart.md) trace audit and word count
**Target Platform**: research worktree `.claude/worktrees/research-paper` (branch research/paper; the shared
checkout `C:/GIT/MidiGenesis` was used before the owner moved research there on 2026-12-03); PDFs stay in the shared
gitignored `docs/pdf/` cache
**Project Type**: research documentation feature
**Performance Goals**: n/a
**Constraints**: <= ~250 words (hard 275); no music-quality claim; no edit of `argument-map.md`; no git writes; no
`.specify/feature.json`; written last in Phase B
**Scale/Scope**: 1 node, 6 fields, 3 proposed edges

## Constitution Check
| Principle | Status |
|---|---|
| VI Honest claims | PASS: aesthetics untested; X results labelled substrate evidence; counterargument conceded in part |
| V Evidence-backed | PASS (adapted): every statement traced to a link, register entry or X result |
| II/VII | PASS: no network, no product change |
| Native build gates | N/A |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-123-c06-argument/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/node.md
├── checklists/requirements.md
└── tasks.md
```
### Research artifacts touched (repository)
```text
docs/lab/paper/argument-nodes/C06.md   new (the lead merges it into argument-map.md)
```
**Structure Decision**: one file per node under `argument-nodes/` so parallel node agents never share a file.

## Complexity Tracking
None.
