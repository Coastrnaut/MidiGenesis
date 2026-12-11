# Feature Specification: MG-1122 Research files outside the paper (F43-D7)

**Feature Branch**: `round8/specs-wave5` (Spec Kit through analyze; implement waits for research's second map)

**Created**: 2026-12-10

**Status**: Draft (placeholder feature: pipelined specify, clarify, plan, checklist, tasks, analyze; no implement, no converge yet)

**Input**: User description: "MG-1122 (F43-D7) Research files outside the paper. Source: round8-plan.md #### MG-1122 and count-record.md section 12 id D7. Scope: placeholder for research's second map (rulings 26.6: the other docs/lab research folders); scope, readers and acceptance are taken from that map when it lands (a wording note then, no new id). Dependency MG-1099. Start after research's second map. Files: from that map. Acceptance: to be filled from research's second map; spec names the tests for each."

## Context

- Count record 1 (MG-1099, `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md`) says a second research map, for research files outside `docs/lab/paper` (the other `docs/lab` research folders), is still to come (rulings 26.6). Its rows feed count steps 3 (code- or test-read prose moved out after readers move), 5 (retire and merge rows) and 8, and leave research's final paper set of 19 unchanged.
- The plan entry fixes no file list. This spec therefore defines the **procedure and the acceptance rules** every row of the second map must meet, following the pattern of D1-D6 (MG-1115..MG-1120): each engineering reader of a moved or merged research file is repointed to a pinned source or a fixture before the file moves, and research performs the text merge.
- When the map lands, its row list, readers and per-row tests are added by a wording note (`mg_ledger wording`), with no new id (plan entry).

## Clarifications

### Session 2026-12-10

Autonomous run: the plan entry is a placeholder, so each answer is a recorded reversible default (reported in the hand-back).

- Q: Is it acceptable to write a testable spec before the map exists, given the plan entry says acceptance comes from the map? → A: Yes: the spec fixes the procedure and the acceptance rules (FR-002..FR-008) that apply to any row; the map adds rows and per-row tests by a wording note, which changes no FR or SC id.
- Q: What if a map row's reader is product code under `src/`? → A: Route it to MG-1113's resource-move procedure by a wording note; this feature only handles test, tool, script, cmake and CI readers of research prose.
- Q: How are readers found? → A: A case-sensitive path search over tests/, tools/, scripts/, cmake/, src/, .github/ and CMakeLists files for each row path and its basename, pruning `out/r6-holdout` first; every name list from the version-control tool (ls-files, grep -l, diff --name-only) is filtered with `grep -iv holdout` before use, because pathspec excludes can leak a holdout-named tracked file (lead rule 2026-12-10); every hit goes into the reader table.
- Q: Is a reader allowed to keep reading a moved file through a pinned git object forever? → A: Yes, if the pin records commit, path and sha256 and the test checks the sha256; that is the same rule D1-D6 use.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Readers move before research files move (Priority: P1)

Engineering needs every code or test reader of a research file named in the second map to read a stable source (fixture under `tests/`, or `git show <commit>:<path>` with sha256) before research moves, merges or retires the file.

**Independent Test**: for every map row, search tests, tools, scripts, cmake and CI for the row's path; after the change, no hit reads the working-tree path, and each former reader's test passes with the same result.

**Acceptance Scenarios**:

1. **Given** a map row whose file has a code or test reader, **When** the reader is repointed, **Then** the reader's test gives the same result before and after on the same content.
2. **Given** the change's commit, **When** the reader search runs over all map rows, **Then** 0 working-tree reads of a moved or retired path remain.

---

### User Story 2 - Rows without readers are research's alone (Priority: P2)

Rows whose files no code or test reads need no engineering change; they are listed so the count record can carry them.

**Independent Test**: the reader table marks each row `reader: none` or names its readers.

**Acceptance Scenarios**:

1. **Given** the map, **When** the reader table is built, **Then** every row has an entry and rows with `none` are left to research.

---

### User Story 3 - Protected and registration files untouched (Priority: P1)

Registration files, the 8 records and `deviations.md` must not change through this feature.

**Independent Test**: sha256 of the protected set before and after.

**Acceptance Scenarios**:

1. **Given** a map row naming a registration file or a record, **When** the reader table is built, **Then** the row is refused here and routed to MG-1123/MG-1124 (after X06).

### Edge Cases

- The second map never lands before X06: the feature stays a placeholder; nothing is implemented, and the lead records it as not started.
- A map row names a file under `docs/lab/engineering/` (engineering-owned): refused here; engineering's own moves are MG-1112/MG-1113.
- A row's reader is a `src/` file (product code, e.g. a research register read by `src/analysis/metric_registry.cpp`): the move is a resource move under MG-1113's procedure, not a prose merge; it is routed there by wording note.
- The sealed holdout and `out/` are never in scope.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The feature MUST start only after research's second map is committed; its row list becomes the feature's scope by a wording note.
- **FR-002**: For every map row, a reader table MUST record the path, its engineering readers (tests, tools, scripts, cmake, CI; or `none`) and the planned new source.
- **FR-003**: Every reader of a moved, merged or retired research file MUST be repointed to a fixture under `tests/` (bytes unchanged) or a pinned git object (commit, path, sha256) before the file changes.
- **FR-004**: Each repointed reader's test MUST give the same result before and after on the same content.
- **FR-005**: After the change, no working-tree read of a moved or retired path MAY remain.
- **FR-006**: The protected set MUST stay byte-unchanged; rows naming any of it are refused and routed to MG-1123/MG-1124. The protected set is: the 5 engineering registration files (`docs/lab/engineering/rounds/round6/claim-table-rules.md`, `docs/lab/engineering/contracts/order-profiles.md`, `order-profiles.frozen.json`, `seam-metrics.md`, `seam-metrics.frozen.json`), the 23 registration paths of `tools/ledger/repath.cpp`, research's 8 records as listed in count record 1 section 8 (`../round6/experiments-r6.md`, `v2/deviation-log.md`, `v2/decision-rules.md`, `v2/rp031-protocol.md`, `v2/paid-supplement-draft.md`, `v2/paid-supplement-row-draft.md`, `v2/rp031-stage1-commands.md`, `preregistration.json`) and `docs/lab/paper/deviations.md`.
- **FR-006a**: The wording note that adds the map rows and per-row tests MUST land on the feature branch before its batch gate, never in the specs/ folder after the gate (later changes go to `amendments/NNN.md`).
- **FR-007**: The feature MUST NOT edit research-owned text; research performs moves and merges.
- **FR-008**: All checks MUST run offline and never read `out/` or the sealed holdout.
- **FR-009**: The spec (after the wording note) and tasks MUST name the test for each acceptance item.

### Test map

| Acceptance item | Test |
|---|---|
| No working-tree read of a moved path (SC-001) | new `governance.r8_research_map_readers` (reader search over the map rows; planted reader fails) |
| Each repointed reader's result unchanged (SC-002) | the reader's own test, named per row in the reader table by the wording note |
| Protected set unchanged (SC-003) | `governance.r8_research_map_readers` hashes the protected set; `mg_ledger registration-unchanged` |

### Key Entities

- **Map row**: research's second-map entry (path, action: move, merge or retire, target).
- **Reader table**: per row, readers and new source.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 working-tree reads of moved or retired paths.
- **SC-002**: 0 changed results among repointed readers' tests.
- **SC-003**: 0 bytes changed in the protected set.

## Assumptions

- The map uses the same row actions as research's first map (move, merge, retire, keep).
- Count arithmetic for the rows lives in the next count record (MG-1126 or a wave record), not here.
- Ledger binding and status for Round 8 ids live on `round8/integ`; this spec edits no ledger.
