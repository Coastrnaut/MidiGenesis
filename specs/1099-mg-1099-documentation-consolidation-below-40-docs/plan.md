# Implementation Plan: MG-1099 Documentation consolidation below 40 docs (zero-deletion pilot)

**Branch**: `round8/mg-1099-docs-pilot` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1099-mg-1099-documentation-consolidation-below-40-docs/spec.md`

## Summary

A zero-deletion pilot (steer 11.10 Q8/Q10, PM steer 2026-12-10). The design output is (1) the honest current
documentation count on `origin/round8/integ` at 597bcf91886d61584134c2e1132257e5e3b81704 under the owner rule of
2026-12-09 (FR-001), with the spec-inclusive master-plan union and the Q7 prose measure beside it, and (2) a per-path
disposition list (keep, keep untouched (protected), merge into a target, retire, generated, out of count; reason by
rule id; owner) applied to nothing. Both are produced by one read-only, offline procedure over the tracked file list
of the recorded commit ([quickstart.md](quickstart.md)); the rules are in [contracts/counting-rule.md](contracts/counting-rule.md),
the figures in [count-record.md](count-record.md), the rows in [disposition-list.tsv](disposition-list.tsv) and
[spec-folders.tsv](spec-folders.tsv).

**Headline**: 2,898 documents count under the owner rule (spec-inclusive union 13,536; 545 tracked in-scope files
are out of count). The owner answered the five open decisions on 2026-12-10 at 09:26 EST (PM session): protected
files "Count them"; the paper by "researches merge plan, but dont lose the assertion outline"; generated files,
code-read prose and test READMEs "Count after fixing (Recommended)". Under those answers the projection
([count-record.md](count-record.md) section 9) goes 2,898 -> 30 standalone files (research 19, governance 4, legal 2,
engineering registration 5) + 9 manual volumes = **39**: the cap is reachable exactly, with 0 headroom, and only if
MG-1100 writes at most 9 manual files, the two generated ledger views leave `docs/` (owner amendment), the licence
texts and `dependencies.json` leave `docs/licenses/`, and no protected or cited path is left unresolved. Section 10
gives the post-X06 steps for the protected set, section 11 the amendment text needing the owner's words, section 12
the recommended split into ids. Record 1's figures and TSVs are unchanged (research.md R10).

**Nothing is applied.** No document is deleted, moved, renamed, retired or edited by MG-1099's pilot. Any later
deletion, move or retirement happens only after X06, after reader migration, in small waves, and only with the
owner's approval for each path; spec folders additionally need the Q6 amendment and signed waves.

## Technical Context

**Language/Version**: none added. The procedure uses `git` (ls-tree, grep, show) and POSIX `sh`/`awk`/`sed`/`sort`
from Git for Windows, run once by hand; no repository tooling, script, CMake target or test is added (CLAUDE.md:
tooling is C++/CMake; this pilot adds none, see research.md R5).

**Primary Dependencies**: the tracked tree of the recorded commit; `.autonomy/ledger.json` at that commit (spec folder
states, cited paths); `tools/ledger/repath.cpp` registration list; tracked `*frozen.json` files.

**Storage**: two TSV files and Markdown in the feature folder only.

**Testing**: no code, so no CTest. Verification is by re-running the recorded procedure (SC-001) and by structural
checks on the TSVs (SC-002, SC-003) and on the branch diff (SC-004), described in [quickstart.md](quickstart.md).
At the end of the pilot, the `^(governance|docs)\.` subset runs through the test token to show the folder breaks no
governed doc check.

**Target Platform**: the Windows host of record (Git for Windows shell); the procedure is platform-neutral.

**Project Type**: documentation governance (design-only pilot).

**Performance Goals**: the procedure completes in well under a minute on the base commit (about 14,100 in-scope paths).

**Constraints**: reads only git objects of the recorded commit (no working-tree walk); never lists or reads `out/` or
the sealed holdout; offline; no build; touches no file outside the feature folder; no ledger edit (binding and status
are the lead's, on `round8/integ`).

**Scale/Scope**: 14,081 in-scope tracked paths: 2,845 under `docs/`, 10,638 under `specs/` (1,143 folders), 598 other
prose-like files (root, `.specify`, `.claude`, `.github`, `tests`, `scripts`, `examples`, `tools`).

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle / rule | Check | Status |
|---|---|---|
| I Native toolchains | No product code, build or preset change. | Pass |
| II Offline, deterministic | Procedure is offline and deterministic over one commit's objects; same input gives the same TSVs. | Pass |
| III Optional integrations | None touched. | Pass |
| IV MIDI correctness | Not affected. | Pass |
| V Test-first, evidence | No capability is claimed. Evidence is the re-runnable count (SC-001) and the structural checks; the pilot claims no pass for a retirement it does not perform. Ledger status is left to the lead. | Pass |
| VI Honest, measurable | The count is computed, not quoted; the projection states that the cap is missed and why; research's earlier figures are cited with their branch and commit, not reused as current. | Pass |
| VII Provenance, licence | `LICENSE` and `docs/licenses/**` are keep untouched; MIT preserved. | Pass |
| Workflow: Spec Kit | Six skills per the PM steer (specify, clarify, plan, checklist, tasks, analyze); implement and converge are not run. Recorded as a scope note, not a violation: the feature is not gated by this pilot. | Pass (noted) |
| CLAUDE.md registration rule | Registration paths (repath.cpp list, `*frozen.json`, names they carry) are keep untouched; none is edited. | Pass |
| CLAUDE.md holdout rule | Only `git ls-tree`/`git grep` on the commit; `out/` is untracked and never walked. | Pass |
| CLAUDE.md docs Python exception | Not used; no Python added. | Pass |
| Owner answers 2026-12-10 | Recorded verbatim with time; amendment text given only, CLAUDE.md not edited; registration and frozen files untouched; AssertionOutline condition in the paper-merge acceptance. | Pass |
| steer 11.10 Q6/Q8/Q10 | Zero deletions; spec folders only proposed for Q6 waves; deletion only after X06 with per-path approval. | Pass |

Post-design re-check (after Phase 1): unchanged, all pass. No complexity tracking entry is needed.

## Project Structure

### Documentation (this feature)

```text
specs/1099-mg-1099-documentation-consolidation-below-40-docs/
├── spec.md                 # specify + clarify
├── plan.md                 # this file
├── research.md             # Phase 0: decisions R1-R9
├── data-model.md           # Phase 1: entities, row fields, validation
├── contracts/
│   └── counting-rule.md    # Phase 1: the ordered rule table R01-R27 and R99, scope and protections
├── quickstart.md           # Phase 1: how to re-run the count and check the lists
├── count-record.md         # Phase 1: the recorded figures, projections, duplicate groups, owner decisions
├── disposition-list.tsv    # Phase 1: one row per in-scope path outside specs/ (3,443 rows)
├── spec-folders.tsv        # Phase 1: one row per spec folder (1,143 rows, 10,638 files)
├── checklists/             # requirements.md (specify) and the checklist step's lists
└── tasks.md                # tasks step (not created by plan)
```

### Source Code (repository root)

None. The pilot changes no file outside its feature folder.

**Structure Decision**: design artifacts only, in the feature folder.

## Phases after this pilot (for the record; not authorized by MG-1099's pilot)

The owner's answers of 2026-12-10 turn these phases into the recommended ids A-G (D split into D0-D7) of count-record.md section 12
(generated moves, reader and resource moves, README fold, paper merge engineering side, protected fold after X06,
retire and merge waves, final count check). Execution waits until the experiments end and Round 8 merges into main;
deletions and folds wait for X06. The lead allocates ids and edits the ledger.

1. Review: research reconciles the research-owned rows with its MAP and decision packet (`research/paper`); the PM
   and owner review the protected set and the cap question (count-record.md sections 9-12; section 5 is superseded).
2. Reader migration (MG-1018 F02 resources, MG-1053, MG-1086, MG-1087): readers of `docs/` paths move to resource
   paths before any affected file can retire.
3. Retirement waves after X06: small batches tied to feature delivery, each path approved by the owner, each wave
   re-counted on its own commit (a new count record, never an edit of this one).
4. MG-1100 writes the final documents that the "merge into" rows name.

## Complexity Tracking

No violations.
