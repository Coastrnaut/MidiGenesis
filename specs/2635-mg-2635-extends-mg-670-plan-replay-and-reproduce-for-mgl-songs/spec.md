# Feature Specification: Reproduce names the decision that saved the plan (MG-2635)

**Feature Branch**: `feat/g-mgl-extends` (group branch: MG-2589, MG-2591, MG-2635, MG-2639, MG-2394)
**Created**: 2026-12-20
**Status**: Draft
**Input**: MG-2635 extends passed MG-670 (rule-8, source R8-362). Lead brief scope: AC-1 "show which decision regenerate
saved plan @ take-history", test backlog.r8_362.ac01. ACs 2-8 stay open (residual after MG-670).

## Clarifications

### Session 2026-12-20

- Q: What makes two versions hold the "same plan"? → A: Both have an attached plan with the same plan hash; a version
  with no plan, a stale plan or a different hash ends the run. (FR-001.)
- Q: Does the MCP tool plan.replay also report the saving decision? → A: No, it replays plan text only (no workspace);
  this part changes `studio reproduce` only. (Assumptions.)
- Q: Does the reason text appear verbatim? → A: Yes, the reason recorded with the version (at most 2000 bytes, already
  stored without transcripts or credentials). (FR-001.)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See which decision saved the plan being replayed (Priority: P1)

A person or agent reproduces the stored plan of a song (`midigenesis_ws studio reproduce --project DIR`, optionally
`--revision R`). Today the report names the replayed version only. The person cannot tell whether that version is the
one that saved the plan (an import with a plan, a `studio plan apply`) or a later version that carried it forward, nor
who saved it and why. The report now names the saving decision.

**Why this priority**: the take history must say which decision produced the plan that regenerate replays; otherwise a
reproduced song cannot be traced to the choice that made it.

**Independent Test**: backlog.r8_362.ac01 imports a song with a plan and seed, applies a second plan, and reproduces the
head and the first version.

**Acceptance Scenarios**:

1. **Given** a song imported from a plan with a seed (one version), **When** its plan is reproduced, **Then** the report
   holds `plan_saved_by` naming that version (revision id, sequence, author, reason, operation, plan hash) and
   `carried_forward` false.
2. **Given** a second plan applied with `studio plan apply` on top, **When** the head is reproduced, **Then**
   `plan_saved_by` names the apply version (operation of the apply, its reason) and its plan hash differs from the first.
3. **Given** the same song, **When** the first version is reproduced with `--revision`, **Then** `plan_saved_by` names
   the import version, not the head.
4. **Given** a plan file (`--mgl`), **When** it is reproduced, **Then** the report has no `plan_saved_by` (file-source
   output unchanged).
5. **Given** the same song and version reproduced twice, **Then** `plan_saved_by` is identical.

### Edge Cases

- A later version that keeps the same attached plan (same plan hash) carries it forward: `plan_saved_by` names the
  earliest version of the unbroken first-parent run with that plan, and `carried_forward` is true.
- A first-parent ancestor that cannot be read stops the walk: the earliest readable version of the run is named and
  `complete` is false.
- The walk is bounded (at most 10,000 versions); reaching the bound also gives `complete` false.
- A merge version follows its first parent only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For workspace sources, the reproduce report MUST include `plan_saved_by`: `{revision, sequence, author,
  reason, operation, plan_hash, carried_forward, complete}` for the earliest version of the unbroken first-parent run,
  ending at the replayed version, whose attached plan has the replayed version's plan hash (a version with no plan, a stale plan or another hash ends the run). The reason is the text recorded with the version.
- **FR-002**: `operation` MUST be the recorded operation of that version ("create" or the change kind) when its
  attribution can be read, else "unknown".
- **FR-003**: File-source reports MUST NOT change.
- **FR-004**: Existing report fields and outcomes MUST NOT change; the command stays offline and read-only.
- **FR-005**: The command's output schema MUST describe `plan_saved_by`.

### Key Entities

- **Plan saving decision**: the version that put the replayed plan into the song, with its attribution.

## Success Criteria *(mandatory)*

- **SC-001**: In the test, 100% of reproduced versions (head after apply, first version, single-version song) name the
  correct saving version.
- **SC-002**: The existing MG-670 reproduce test passes unchanged.

## Assumptions

- "Regenerate" is the replay of the stored plan (`studio reproduce`); "take history" is the song's version history.
- The author and reason are the ones already recorded with the version (no transcripts, prompts or credentials).
- The MCP tool plan.replay is unchanged (it has no workspace source).
- ACs 2-8 of the ledger entry are not in this part and stay open.
