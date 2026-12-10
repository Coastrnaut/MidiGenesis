# Feature Specification: Moves of generators, orchestration, cli and mcp, and the beginner walkthrough (MG-1030)

**Feature Branch**: `round8/mg-1028-1030-split` (group G7; spec folder
`specs/1030-mg-1030-moves-generators-orchestration-cli-mcp`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1030 (Round 8 F09-c, group G7). Round 8 plan entry in `docs/lab/engineering/rounds/round8/round8-plan.md`;
acceptance R8F09-AC05 (beginner walkthrough) in round8-master-plan.md section 6, with AC01 (mechanical move) and AC06
(external compatibility) applied as in MG-1029. Files: `src/{generators,orchestration,cli,mcp}`, `src/CMakeLists.txt`
targets, `src/cli/studio_sources.cmake`, `src/mcp` target lists. Shared files: S6 (`src/CMakeLists.txt` targets:
MG-1013, then MG-1029/MG-1030, then MG-1081), S13 (`src/generators/edit.cpp`: MG-1030 move first, then MG-1059..1061),
S14 (`src/orchestration/variant_jobs.cpp`: MG-1030 move first), S20 (`src/cli/main.cpp` option table: MG-1030 first).
Predecessor MG-1029, whose contracts (`specs/1029-*/contracts/checks.md`, data-model.md) are fixed for this feature.

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: Which scoped error does the walkthrough trace? → A: A scoped regeneration request (regenerate a selection) whose
  scope touches a locked track or locked notes, refused at the lock check; the reviewer also follows the success path
  of the same request through candidate creation and commit.
- Q: Who counts as a reviewer with no part in the change? → A: A fresh agent started only for the walkthrough, given
  the written prompt and the repository at the post-move commit, with no access to this feature's conversation,
  spec folder or notes; a person may replace it. The prompt names no file or function.
- Q: May walkthrough fixes change program bytes? → A: No. Fixes in this feature are limited to comments and
  documentation (program bytes stay equal, so FR-002 still holds after them); any rename, extraction or behaviour
  change found is recorded as a follow-up with its owning feature.
- Q: Where are the walkthrough prompt and notes kept? → A: In `evidence/walkthrough-prompt.md` and
  `evidence/walkthrough-notes.md` of this feature folder; the ledger record's evidence names both files.
- Q: When is a cluster moved rather than left flat? → A: A cluster of 2 or more files sharing one responsibility
  (one name family or one call path) moves when no file in it has a blocker; single files and mixed files stay at the
  subsystem root (so `edit.cpp`, a single regeneration file, stays at `src/generators/`, and S13's "move first" is met
  by leaving it in place without content change, FR-009). MG-1029's clusters all have 3 or more files, so its map
  is unaffected.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Generators and orchestration as named units, product unchanged (Priority: P1)

A maintainer sees generators and orchestration as named build units inside the core library, the same way MG-1029
made analysis, midi, export and ai units, and the programs built from the tree stay byte-equal.

**Why this priority**: F14/F15 edit `edit.cpp` and `variant_jobs.cpp` next; the units and moves must land first so
those edits apply to the final paths.

**Independent Test**: build before and after; compare the compiled programs, the core member list and the compile
commands as in MG-1029.

**Acceptance Scenarios**:

1. **Given** the tree after MG-1029, **When** generators and orchestration become units, **Then** the program
   comparison reports every program equal and the core member list is unchanged.
2. **Given** the recorded edge table, **When** the new units build, **Then** the dependency check reports no new edge.

### User Story 2 - Capability folders for the four subsystems (Priority: P1)

A newcomer finds a capability by folder: generator engines and textures; orchestration specialists,
autonomy, candidates, critique, tasks, roles and variants; studio commands in one folder of the cli; MCP tools and
protocol pieces in their own folders.

**Why this priority**: the four folders hold about 250 files flat today (generators 46, orchestration 105, cli 67,
mcp 32 plus `mcp/studio`), the main obstacle named in R8F09.

**Independent Test**: the stale-path check (extended to the four subsystems) passes; every frozen-record check passes
unchanged; the CLI, MCP and studio suites pass; the programs are byte-equal.

**Acceptance Scenarios**:

1. **Given** the move map, **When** the moves land, **Then** every moved file is in its capability folder, files
   named by a blocker stay in place, and no public header moves.
2. **Given** a test or tool that names a moved path, **When** the stale-path check runs, **Then** it passes only
   because the reference was updated in the same change.
3. **Given** the cli targets (midigenesis, mg_studio_cli, midigenesis_studio_core) and the mcp targets (mg_mcp,
   midigenesis_mcp), **When** the studio and tool sources move, **Then** each target builds the same source set as
   before and the existing link and architecture rules still pass.

### User Story 3 - Beginner walkthrough of a scoped regeneration error (Priority: P2)

A reviewer who did not write the change traces a scoped regeneration error (for example a regeneration request on a
locked track) through validation, lock check, candidate and commit using only the repository, and explains the units
and the failure.

**Why this priority**: AC05 is the human-readable test of the new layout.

**Independent Test**: the walkthrough notes name the file and function for each of the four stages and the error
path; each finding has a disposition.

**Acceptance Scenarios**:

1. **Given** the written walkthrough prompt, **When** the reviewer follows it, **Then** the notes locate validation,
   lock check, candidate creation and commit, and the error returned for the scoped failure.
2. **Given** hidden state or over-abstracted code found by the reviewer, **When** the notes are reviewed, **Then**
   each finding is fixed with a comment or documentation change or recorded as a follow-up with an owner
   feature; behaviour changes to `edit.cpp` are recorded for MG-1059, not made here.

### Edge Cases

- A file in a planned cluster turns out to be named by a frozen record, a ledger registration path or product text:
  it stays in place and the blocker is recorded.
- A file owned by a concurrently running group that is not sequenced after MG-1030 (for example S13b `song.cpp`,
  `rhythm_arrangement.cpp`): it stays in place.
- `src/mcp/studio` already is a subfolder outside the mg_mcp glob: it stays where it is, and the mg_mcp source list
  must not start including it when its glob becomes recursive.
- The studio source glob collects `studio_*.cpp`; after the move it must collect the same files and still exclude
  the host main.
- Another branch edits a moved file before merge: the move commit is a pure rename, so git follows the rename.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: generators and orchestration MUST each become a named build unit inside the core library, with the same
  rules as MG-1029 (same flags, includes and definitions; core member order unchanged).
- **FR-002**: The programs built from `src/` MUST be byte-equal before and after the unit split and the moves, with
  the comparison method of MG-1029 (programs, member list, normalised compile commands); as in MG-1029, a program that differs only in
  MSVC anonymous-namespace path tokens and the /Brepro hash fields that follow them, with 0 other differing bytes, counts
  as equal, and each such difference is listed by cause in evidence/repro-compare-moves.txt.
- **FR-003**: The cli targets (midigenesis, mg_studio_cli, midigenesis_studio_core) and mcp targets (mg_mcp,
  midigenesis_mcp) MUST keep their names, link libraries and source sets; only source paths change.
- **FR-004**: The source clusters (2 or more files with one responsibility and no blocker) named in the move map MUST move into capability folders: generators `engines/`,
  `textures/`; orchestration `specialists/`, `autonomy/`, `candidates/`, `critique/`, `tasks/`,
  `roles/`, `variants/`; cli `studio/` (all `studio_*` sources and headers and `studio_sources.cmake`); mcp `tools/`
  and `protocol/`. Legacy CLI sources (`main.cpp`, `mgl_cli.cpp`, `judge_cli.cpp`, `listen_cli.cpp`,
  `adherence_cli.cpp`, `version_cli.cpp`, `param_parse.*`, `option_table.h`) and `src/mcp/studio` stay where they are.
- **FR-005**: A file MUST stay in place when it is named by a frozen or pinned record, a ledger registration path,
  product text (for example `src/evolution/lab.cpp` names `src/generators/catalog.cpp`), or is owned by a
  concurrently running group not sequenced after MG-1030; each such file is listed with its blocker. Pinned records include
  research-owned reference documents whose source paths a CTest verifies (blocker kind `checked-doc`, MG-1029 FR-006)
  and experiment inputs under `scripts/experiments/` (kind `experiment-input`). Follow-up applied 2026-12-10 (research
  rulings section 21, a7 item 4): with the ruled guide cells updated path-only in the same commit, the
  `orchestration/roles` and `orchestration/tasks` clusters moved; `cli/studio` (59 files and `studio_sources.cmake`) moved to `src/cli/studio` with the path-only
  `parity-map.json` diff and the regenerated `parity-report.md` in its own move commit; `src/cli` stays on the
  `mg_studio_cli` include path for the legacy `option_table.h`.
- **FR-006**: Public headers under `include/midigenesis/` MUST NOT move.
- **FR-007**: Every active test, tool, CMake and CI reference to a moved path (literal path, glob or folder scan)
  MUST be updated in the same change.
- **FR-008**: The MG-1029 stale-path check MUST cover `src/generators`, `src/orchestration`, `src/cli` and `src/mcp`,
  and the MG-1029 edge table MUST still pass (no new edge).
- **FR-009**: `edit.cpp` (S13), `variant_jobs.cpp` (S14) and the `src/cli/main.cpp` option table (S20) MUST be moved
  or left in place without content change in this feature, so the later features edit them at their final paths.
- **FR-010**: A beginner walkthrough MUST be performed by a reviewer with no part in the change, from a written prompt
  kept in the feature evidence, tracing a scoped regeneration request that touches a locked track or notes (refused at the lock check) and its
  success path through validation, lock check, candidate and commit; the notes MUST name the file and function for
  each stage and the error returned.
- **FR-011**: Each walkthrough finding MUST get a disposition: fixed with a comment or documentation change only (no program byte change),
  or recorded as a follow-up naming the owning feature (MG-1059 for `edit.cpp` behaviour).
- **FR-012**: Compatibility tests of legacy projects, MGL, CLI and MCP public identifiers MUST pass unchanged; no CLI
  command, MCP tool name or exit code changes.
- **FR-013**: The musical outputs of the MG-1009 baseline MUST be identical before and after.

### Key Entities

- **Move map**: old path, new path, folder, blocker (as MG-1029 data-model).
- **Walkthrough prompt and notes**: the written prompt; the reviewer's notes with stage, file, function, finding,
  disposition.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of programs built from `src/` compare equal before and after the moves (equal as defined in FR-002: 0 differing bytes other than listed path-token and /Brepro causes).
- **SC-002**: 0 stale references and 0 new dependency edges reported by the MG-1029 checks over the eight subsystems.
- **SC-003**: Every source of the four subsystems is either in a capability folder or listed with a reason to stay
  (cluster not moved, legacy CLI, blocker).
- **SC-004**: The walkthrough notes locate all 4 stages plus the error path, and 100% of findings carry a disposition.
- **SC-005**: The baseline's musical outputs are identical (0 differing song hashes).
- **SC-006**: The CLI, MCP, studio and compatibility test suites pass with no new failure.

## Assumptions

- MG-1029 is implemented first on this branch; its checks and move-map format are reused, not redefined.
- The reviewer for the walkthrough is a fresh agent started for that purpose (no access to this feature's
  conversation), given only the written prompt and the repository; a person may replace it.
- The move map is re-verified at implement time against the tree then, since other Round 8 groups may add files.
- Timing measurements follow MG-1029: none before the paid window closes (Sat Dec 12 23:59 EST).
