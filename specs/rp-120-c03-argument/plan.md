# Implementation Plan: Argument node C03

**Branch**: `research/paper` (Spec Kit dir `rp-120-c03-argument`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-120-c03-argument/spec.md`

## Summary
After RP-046..RP-049 are implemented, write the six-field C03 node (about 250 words or fewer) to the new file
`docs/lab/paper/argument-nodes/C03.md`, drawing only on C03's final links and argument notes, the C03 entry of
`counterarguments.md` and the X1/X3 results in `experiments.md`. The lead merges it into `argument-map.md`, runs the
adversarial check and updates the manuscript.

## Technical Context
**Language/Version**: Markdown; Python 3 stdlib (`-I`) for word count and field checks
**Primary Dependencies**: `lit/C03.json` (after RP-046..049), `counterarguments.md`, `experiments.md`, `argument-map.md` (read only)
**Storage**: `docs/lab/paper/argument-nodes/C03.md` (new)
**Testing**: Python -I check: six labelled fields present, <= 275 words, every cited work is a C03 link or contrary entry, unreviewed works marked
**Target Platform**: Windows shared checkout (no git writes)
**Project Type**: research documentation (no native build, no ctest)
**Performance Goals**: n/a
**Constraints**: no quality or measured-complementarity claim; quotes < 15 words; do not edit argument-map.md
**Scale/Scope**: 1 node, 4 reasons, 2 experiments, >= 4 edges

## Constitution Check
| Principle | Status |
|---|---|
| VI Honest claims | PASS: wording narrowed to what links and X results show; counterargument conceded on quality |
| V Evidence-backed delivery | PASS (adapted): each statement traces to a link, counterargument entry or X result |
| II/VII | PASS: no network, no data |
| Native build gates | N/A |

Post-design re-check: PASS.

## Project Structure
```text
specs/rp-120-c03-argument/  spec.md plan.md research.md data-model.md quickstart.md contracts/ checklists/ tasks.md
docs/lab/paper/argument-nodes/C03.md   new node file (lead merges into argument-map.md)
```
**Structure Decision**: one file per node so parallel claim workers never edit the shared map.

## Complexity Tracking
None.
