# Feature Specification: MG-1118 X1 census input (F43-D4)

**Feature Branch**: `round8/specs-wave5` (Spec Kit through analyze; implement waits for the start condition)

**Created**: 2026-12-10

**Status**: Draft (pipelined: specify, clarify, plan, checklist, tasks, analyze; no implement, no converge yet)

**Input**: User description: "MG-1118 (F43-D4) X1 census input. Source: round8-plan.md #### MG-1118 and count-record.md section 12 id D4. Scope: tests/cmake/x1_census.cmake (regression.x1_census) reads exp/briefs.json (sha256-pinned) and cites exp/x12_run.py; move the input to tests/fixtures/ unchanged or read it by pinned commit. Dependencies MG-1099, MG-1113. Start after the experiments end. Acceptance: census identical; briefs.json sha256 equals the artifact-manifest.json pin; the spec names the tests for each."

## Context

- `regression.x1_census` (`tests/regression/CMakeLists.txt`, driver `tests/cmake/x1_census.cmake`) runs the paper's X1 determinism census: 20 lab MGL fixtures and the 24 held-out briefs of `docs/lab/paper/exp/briefs.json`, each at seeds 1-3, 132 outputs. It compares each input hash and SMF hash with `tests/fixtures/x1_census/hashes_v2.tsv` and passes on `x1_census: OK 132 outputs`. `regression.x1_census_negative` plants two defects in a table copy.
- For brief rows the table's input column is the brief id and the input hash is the sha256 of the prose string, so the table does not name the briefs file path.
- `docs/lab/paper/artifact-manifest.json` pins `docs/lab/paper/exp/briefs.json` at sha256 `3b1a61af473c1be0c3090b3daa37a0fc33b7ee4049acc3cdb88ad2ff5a124c72`.
- The driver's header comment cites `docs/lab/paper/exp/x12_run.py` (the historical X1 runner).
- Research's merge (MG-1121) removes `docs/lab/paper/exp/` from the working tree after X06.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended option, a reversible agent decision reported in the hand-back.

- Q: Should the input be copied into tests/fixtures or read from a pinned commit at run time? → A: Copied byte-unchanged to `tests/fixtures/x1_census/briefs.json` (the plan's first option): no git process in a CMake script, works in shallow CI clones, and the driver's sha256 guard proves equality with the paper pin.
- Q: Is the original `docs/lab/paper/exp/briefs.json` moved (git mv) or left for research? → A: Left in place: `docs/lab/paper/` is research-owned and research's merge (MG-1121) retires it with a locator row; this feature only copies it.
- Q: Where does the driver get the expected sha256 from? → A: A constant in `tests/cmake/x1_census.cmake` (`BRIEFS_SHA256`), equal to the manifest value at the base commit; the driver does not read `artifact-manifest.json`, which would itself be a paper reader.
- Q: How is the "no working-tree read" item tested? → A: `regression.x1_census_negative` gains a case that runs the driver against a copy root holding only `docs/lab/ep-pilot`, `docs/lab/songs`, `docs/lab/songs2` and `tests/fixtures/x1_census/briefs.json` (so `docs/lab/paper/exp/` is absent), and a case with a one-byte-changed briefs copy in that root that must be refused before any command runs.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Same census after the paper experiment folder goes (Priority: P1)

**Independent Test**: run `regression.x1_census` before and after the change on the same build.

**Acceptance Scenarios**:

1. **Given** the change, **When** `regression.x1_census` runs, **Then** it prints `x1_census: OK 132 outputs` against the unchanged `hashes_v2.tsv`.
2. **Given** a root without `docs/lab/paper/exp/`, **When** the census runs, **Then** the result is the same.

---

### User Story 2 - Briefs bytes provably equal the paper's pin (Priority: P1)

**Independent Test**: hash the moved input and compare with the manifest pin.

**Acceptance Scenarios**:

1. **Given** the moved input, **When** its sha256 is computed, **Then** it equals `3b1a61af...4c72`, the `artifact-manifest.json` pin.
2. **Given** a briefs copy with one changed byte, **When** the driver runs, **Then** it fails before running any command, naming the expected and actual sha256.

---

### User Story 3 - The provenance citation survives (Priority: P2)

**Acceptance Scenarios**:

1. **Given** the driver header, **When** a reader looks for where X1 came from, **Then** it names the runner and the briefs by commit and path, not by a working-tree path.

### Edge Cases

- MG-1113 relocates the 20 lab MGL fixtures: the table's path column then changes in MG-1113's change (a new `hashes_v3.tsv` with a reason, per the driver's pin rule); this feature changes only the briefs input and keeps `hashes_v2.tsv` byte-unchanged.
- The pin manifest (`tests/fixtures/pins-manifest.json`) covers `tests/fixtures/x1_census/hashes_v*.tsv` only; the new fixture is guarded by the driver's sha256 check instead (Clarifications).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The briefs input MUST be a byte-unchanged copy at `tests/fixtures/x1_census/briefs.json`.
- **FR-002**: The driver MUST read the briefs only from that copy and MUST NOT open `docs/lab/paper/exp/`.
- **FR-003**: The driver MUST verify the copy's sha256 equals a recorded constant equal to the `artifact-manifest.json` pin and fail before running commands on a mismatch.
- **FR-004**: `hashes_v2.tsv` MUST stay byte-unchanged and the census MUST pass with 132 outputs.
- **FR-005**: The header comment MUST cite `x12_run.py` and the briefs source as `<commit>:<path>`.
- **FR-006**: `regression.x1_census_negative` MUST gain a planted briefs-byte case that the driver refuses.
- **FR-007**: The feature MUST NOT edit `artifact-manifest.json` or any file under `docs/lab/paper/` (research-owned).
- **FR-008**: The spec and tasks MUST name the test for each acceptance item.
- **FR-009**: The added copy-root case costs one more full census run (132 commands); `regression.x1_census_negative`'s TIMEOUT MUST rise from 900 s to 1800 s. The planted-byte case fails before any command and adds no run time.
- **FR-010**: The fixture MUST be byte-exact on every checkout: add `tests/fixtures/x1_census/briefs.json -text` to `.gitattributes` (the repository uses `core.autocrlf`), so the sha256 guard passes on Windows, Linux and macOS alike.

### Test map

| Acceptance item | Test |
|---|---|
| Census identical (SC-001) | `regression.x1_census` |
| sha256 equals the manifest pin (SC-002) | driver sha256 guard inside `regression.x1_census`; planted case in `regression.x1_census_negative` |
| No working-tree read (SC-003) | `regression.x1_census_negative` run on a copy root without `docs/lab/paper/exp/` |

### Key Entities

- **Briefs fixture**: `tests/fixtures/x1_census/briefs.json`, 24 briefs, sha256 equal to the manifest pin.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 132 of 132 outputs match `hashes_v2.tsv`.
- **SC-002**: the fixture's sha256 equals the manifest pin; 1 of 1 planted byte change refused.
- **SC-003**: 0 reads under `docs/lab/paper/exp/`.

## Assumptions

- MG-1113 (reader migration) is recorded first; this feature follows its relocations for other inputs.
- Ledger binding and status for Round 8 ids live on `round8/integ`; this spec edits no ledger.
