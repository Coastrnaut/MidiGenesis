# Implementation Plan: Argument node C10 (offline and remote boundaries and network disclosure)

**Branch**: `research/paper` (Spec Kit dir `rp-127-c10-argument`; ledger RP-127) | **Date**: 2026-12-03 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-127-c10-argument/spec.md`

## Summary

After RP-074..RP-077 are implemented, write the C10 argument node as a new file,
`docs/lab/paper/argument-nodes/C10.md`. It has a `## C10` heading and six bold-labelled fields: final wording,
warrant, qualifiers, counterargument, experiments and edges. The fields total at most 275 words, followed by a source
note. Every factual statement traces to a counted matrix link, a counterarguments.md entry or an X1-X7 result. The
strongest counterargument is "disclosure is driven mainly by what is sent to an accepted provider"; it is conceded for
the accepted provider (and the weaker local models) and answered for non-provider parties, declined or offline runs and
minimized payloads. The experiments field says no X experiment measures disclosure (RQ10 traffic capture deferred) and
cites the offline completion of X1-X7 only as feasibility. No privacy guarantee is claimed. `argument-map.md` is not
edited (the lead merges). Research only.

## Technical Context

**Language/Version**: Markdown only; a Python 3 stdlib word count and trace check run from the scratch directory.

**Primary Dependencies** (all read only):

- `lit/C10.json` (after RP-074..077);
- `claim-evidence-matrix.csv`;
- `counterarguments.md`;
- `experiments.md`;
- `argument-map.md` (pillars and provisional dependencies);
- `preregistration.json` (deferred RQ10 arm).

**Storage**: `docs/lab/paper/argument-nodes/C10.md` (new directory and file).

**Testing**:

- 6 fields present;
- 275 words or fewer;
- each sentence mapped to a source in a trace table kept in the scratch directory;
- no link that is uncounted and not marked provisional;
- edges with a relation and a justification.

**Target Platform**: research worktree `C:/GIT/MidiGenesis/.claude/worktrees/research-paper` (branch
research/paper; the shared checkout was used before the owner's 2026-12-03 worktree rule).

**Project Type**: research argument record.

**Performance Goals**: n/a.

**Constraints**:

- no git writes;
- no edits to `argument-map.md`, the manuscript or `adversarial-review.md`;
- no claim of better music and no privacy guarantee;
- X results are not disclosure, quality or listening evidence.

**Scale/Scope**: 1 node, about 250 words.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | N/A: no build |
| II Offline / VII privacy | PASS: no network use; local files only |
| V Evidence-backed delivery | PASS (adapted): every statement traced; adversarial check left to the lead (parent FR-007) |
| VI Honest claims | PASS: qualifiers and concessions required; "no X measures disclosure" stated; no guarantee claimed |
| VII License/provenance | PASS: own wording; no quotes needed |
| Research lead boundary | PASS: docs/lab only |

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-127-c10-argument/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/c10-node.md
├── checklists/requirements.md, checklists/argument.md
└── tasks.md
```

### Research artifacts touched (repository)

```text
docs/lab/paper/argument-nodes/C10.md      new: the node (written in Phase B after RP-074..077)
docs/lab/paper/evidence/literature/C10.json               read only here
docs/lab/paper/{claim-evidence-matrix.csv,counterarguments.md,experiments.md,argument-map.md}   read only
```

**Structure Decision**: one file per node in `argument-nodes/`; the lead merges nodes into `argument-map.md`
(rp brief).

## Complexity Tracking

None.
