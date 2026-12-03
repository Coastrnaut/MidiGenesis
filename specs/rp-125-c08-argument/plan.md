# Implementation Plan: Argument node C08

**Branch**: `research/paper` (Spec Kit dir `rp-125-c08-argument`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-125-c08-argument/spec.md`

## Summary
After RP-066..RP-069 are implemented, write the six-field C08 node (about 250 words or fewer) to the new file
`docs/lab/paper/argument-nodes/C08.md`, drawing only on C08's final links and argument notes, the C08 entry of
`counterarguments.md` and the X5/X1 results in `experiments.md`. The lead merges it into `argument-map.md`, runs the
adversarial check and updates the manuscript.

## Technical Context
**Language/Version**: Markdown; Python 3 stdlib (`-I`) for word count and field checks
**Primary Dependencies**: `lit/C08.json` (after RP-066..069), `counterarguments.md`, `experiments.md`, `argument-map.md` (read only)
**Storage**: `docs/lab/paper/argument-nodes/C08.md` (new)
**Testing**: Python -I check: six labelled fields present, <= 275 words, every cited work is a C08 link or contrary entry, unreviewed works marked
**Target Platform**: Windows shared checkout (no git writes)
**Project Type**: research documentation (no native build, no ctest)
**Performance Goals**: n/a
**Constraints**: no lossless/deterministic-format claim; quotes < 15 words; do not edit argument-map.md
**Scale/Scope**: 1 node, 4 reasons, 2 experiments, >= 4 edges

## Constitution Check
| Principle | Status |
|---|---|
| VI Honest claims | PASS: wording narrowed to cross-tool inspection and measured roundtrip on the shared subset; X5 negatives stated |
| V Evidence-backed delivery | PASS (adapted): each statement traces to a link, counterargument entry or X result |
| II/VII | PASS: no network, no data |
| Native build gates | N/A |

Post-design re-check: PASS.

## Project Structure
```text
specs/rp-125-c08-argument/  spec.md plan.md research.md data-model.md quickstart.md contracts/ checklists/ tasks.md
docs/lab/paper/argument-nodes/C08.md   new node file (lead merges into argument-map.md)
```
**Structure Decision**: one file per node so parallel claim workers never edit the shared map.

## Complexity Tracking
None.
