# Implementation Plan: Argument node C16 (RP-133)

**Branch**: `research/paper` (Spec Kit dir `rp-133-c16-argument`; no git branch, shared checkout) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-133-c16-argument/spec.md`

## Summary

After RP-098..RP-101 are implemented and the lead says "proceed", write the C16 node to
`docs/lab/paper/argument-nodes/C16.md`: final wording (no stronger than the revised claim), warrant ("C16, because
R1..R4"), qualifiers (learned models; R2 audio-only alignment; style-relative ranges; no quality or listening claim for
MidiGenesis), the strongest counterargument (deterministic renderer makes adherence trivial; over-regularisation;
coupling overshoot) with concession and scoped rebuttal, bearing experiments (X3 for and limit; X1 for the
counterargument only; others named as not bearing), and edges (C01, C03, C13; relates to C17, C18; C19 none; dated note 2026-12-03, T052: "siblings C15/C18" replaced
by the RP-002 non-inferential label, C15 dropped). Pending
merged items go to an Open items block. Trace every statement in a table inside this feature directory. Research only.

## Technical Context

**Language/Version**: Markdown; Python 3 stdlib (`python -I`) for word counts
**Primary Dependencies**: `docs/lab/paper/claim-evidence-matrix.csv` (counted links), `lit/C16.json` (revised claim,
argument notes), `counterarguments.md` (C16 entry), `experiments.md` (X1-X7), `argument-map.md` (provisional edges),
`lit/C01.json`, `lit/C03.json`, `lit/C13.json`, `lit/C15.json`, `lit/C18.json`, `lit/C19.json`, the C01 node format
(`argument-nodes/C01.md`), `specs/rp-002-argument-nodes/contracts/argument-node.md`
**Storage**: `docs/lab/paper/argument-nodes/C16.md` (only file written outside this directory); trace table here
**Testing**: 6 fields present; field bodies <= 250 words (hard 275); trace table has 0 untraced statements; every
provisional edge has a decision
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (Windows)
**Project Type**: research documentation (argument node)
**Performance Goals**: n/a
**Constraints**: no edits to `argument-map.md`; no git writes; `.specify/feature.json` untouched; only counted links
as support; written only after "proceed" and after the four evidence tasks
**Scale/Scope**: 1 node, 4 reasons, 11 counted links, 7 experiments screened

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| Offline core / privacy | PASS: no product change; no network use |
| Evidence-backed delivery | PASS: node statements traced to counted links, the register or X results |
| Honest claims | PASS: no better-music, groove or listening claim; repository experiments not presented as literature |
| License / provenance | PASS: no quotes beyond < 15 words; no copied music |
| No co-author attribution / no git writes | PASS: lead commits |
| Native build gates | N/A: research/doc-only feature |

Post-design re-check: PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-133-c16-argument/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/c16-node.md
├── checklists/requirements.md
└── tasks.md            (speckit-tasks)
```

### Research artifacts touched (Phase B only)

```text
docs/lab/paper/argument-nodes/C16.md     new node file (six fields + Open items + Check line)
```

**Structure Decision**: Reuse `specs/rp-002-argument-nodes` (node data model and contract); add a C16-specific node
contract and keep the trace table in `research.md`.

## Complexity Tracking

None.
