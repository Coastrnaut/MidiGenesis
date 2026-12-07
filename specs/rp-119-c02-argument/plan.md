# Implementation Plan: Argument node C02 (hierarchical plans and long-form structural control)

**Branch**: `research/paper` (Spec Kit dir `rp-119-c02-argument`; ledger RP-119) | **Date**: 2026-12-03 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-119-c02-argument/spec.md`

## Summary

After RP-042..RP-045 are implemented, write the C02 argument node as a new file,
`docs/lab/paper/argument-nodes/C02.md`. It has the parent contract heading (`### C02 (RP-119) - <title>`; the earlier
`## C02` form is superseded, see spec checklist review) and six bold-labelled fields: final wording,
warrant, qualifiers, counterargument, experiments and edges. The fields total at most 275 words, followed by a source
note. Every factual statement traces to a counted matrix link, a counterarguments.md entry or an X1-X7 result. The
strongest counterargument is "structure can be learned implicitly" (after RP-139, the red-team objection that absorbs
it; see spec FR-005); it is answered by the explicit-control qualifier,
and the "copied hierarchies, trained models only" point is conceded. `argument-map.md` is not edited (the lead merges).
Research only.

## Technical Context

**Language/Version**: Markdown only; a Python 3 stdlib word count and trace check run from the scratch directory.

**Primary Dependencies** (all read only):

- `lit/C02.json` (after RP-042..045);
- `claim-evidence-matrix.csv`;
- `counterarguments.md`;
- `experiments.md`;
- `argument-map.md` (pillars and provisional dependencies).

**Storage**: `docs/lab/paper/argument-nodes/C02.md` (new directory and file).

**Testing**:

- 6 fields present;
- 275 words or fewer;
- each sentence mapped to a source in a trace table kept in the scratch directory;
- no link that is uncounted and not marked provisional;
- edges with a relation and a justification.

**Target Platform**: shared checkout `C:/GIT/MidiGenesis`.

**Project Type**: research argument record.

**Performance Goals**: n/a.

**Constraints**:

- no git writes;
- no edits to `argument-map.md`, the manuscript or `adversarial-review.md`;
- no claim of better music;
- X results are not quality or listening evidence.

**Scale/Scope**: 1 node, about 250 words.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | N/A: no build |
| II Offline / VII privacy | PASS: no network use; local files only |
| V Evidence-backed delivery | PASS (adapted): every statement traced; adversarial check left to the lead (parent FR-007) |
| VI Honest claims | PASS: qualifiers and concessions required; null X results stated; no quality claim |
| VII License/provenance | PASS: own wording; no quotes needed |
| Research lead boundary | PASS: docs/lab only |

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-119-c02-argument/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/c02-node.md
├── checklists/requirements.md, checklists/argument.md
└── tasks.md
```

### Research artifacts touched (repository)

```text
docs/lab/paper/argument-nodes/C02.md      new: the node (written in Phase B after RP-042..045)
docs/lab/paper/evidence/literature/C02.json               read only here
docs/lab/paper/{claim-evidence-matrix.csv,counterarguments.md,experiments.md,argument-map.md}   read only
```

**Structure Decision**: one file per node in `argument-nodes/`; the lead merges nodes into `argument-map.md`
(rp brief).

## Complexity Tracking

None.
