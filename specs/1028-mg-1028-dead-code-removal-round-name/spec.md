# Feature Specification: Dead-code removal and round-name renames of the repository checks (MG-1028)

**Feature Branch**: `round8/mg-1028-1030-split` (group G7; spec folder
`specs/1028-mg-1028-dead-code-removal-round-name`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1028 (Round 8 F09-a, group G7, wave 2). Round 8 plan entry in
`docs/lab/engineering/rounds/round8/round8-plan.md`; acceptance R8F09-AC02 (dead-code proof) and R8F09-AC04 (round
names) in round8-master-plan.md section 6 ("F09 acceptance references"). Files: `tools/repo_check/checks/r6_*`,
`round*` and the repository checker helpers that the shared-utility features left as forwards. Shared file S1
(`tools/repo_check/CMakeLists.txt`, `tests/governance/r8/`) is append-only. Predecessors: MG-1006 (census tools, on the
base) and MG-1023..MG-1026 (group G6: error convention and text helpers, JSON precision, durable writer and path
helpers, hash helpers; their contracts are fixed in `specs/1023..1026-*/contracts/` on
`round8/mg-1023-1027-errors-helpers`). Planning note F09-capability-layout.md (round8/plan-g2-f02) sections 2-4.

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: Should the round-named subcommands (for example `round3-guides`) also get capability-named aliases now? → A: No.
  The subcommand names stay as the only registered names; a capability alias, if wanted, belongs to the test layout
  feature MG-1033 (F24) and its name map, so this feature changes no public identifier.
- Q: Where do the name map and the caller map live? → A: In this feature's evidence folder
  (`specs/1028-mg-1028-dead-code-removal-round-name/evidence/name-map.tsv` and `caller-map.tsv`, tab-separated with a
  header row), never in a permanent document; the search commands and their outputs are saved beside them.
- Q: What counts as an external use in the caller map? → A: Any mention of a subcommand name in tracked files outside
  `tools/repo_check` (documentation, CI workflows, CMake, scripts, tests), found by a search of the whole tracked tree
  with `out/` excluded; C++ helper names inside the checker are internal and have no external use.
- Q: Does the namespace rename reach checker files that are not round-named but use those namespaces (for example
  `goldens.cpp` using `r284::`)? → A: Yes. Every use in `tools/repo_check` is updated in one mechanical commit, with no
  namespace alias left behind, so SC-002 holds for the whole checker.
- Q: How is the "list before the change" recorded for the subcommand list check? → A: As a committed sorted text file
  under `tests/governance/r8/` captured from the checker built at the base revision (`mg_repo_check list`); changing
  that file later is an explicit, reviewed edit.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Checker files named by what they check (R8F09-AC04) (Priority: P1)

A maintainer opens the repository checker to fix a check. Today 14 of its files are named after the round or porting
batch that produced them (for example `round3_guides.cpp`, `r6_284_util.h`), so the name says when the file was
written, not what it does. After this feature every one of those files, and the round-labelled C++ names inside them,
carries a capability name (for example "user guides", "golden files"), and a name map lists each old path, its new
path and the public identifier that stays the same.

**Why this priority**: AC04 is the round-name acceptance item; the later layout features (MG-1029, MG-1030, MG-1033)
follow the same rule, so the checker is the first and smallest place to prove it.

**Independent Test**: list the checker's source files and search them for round labels; none remains in a file name or
in a C++ namespace or registration identifier; the name map has one row for each of the 14 files; every subcommand
listed by the checker before the change is still listed after it with the same name.

**Acceptance Scenarios**:

1. **Given** the checker sources after the change, **When** the name inventory check runs, **Then** no file under
   `tools/repo_check` has a name matching a round label (`r6_`, `r7_`, `roundN_`), and the check reports the number of
   files scanned.
2. **Given** a planted copy of the checker folder with one file named `round9_example.cpp`, **When** the name
   inventory check runs on it, **Then** it fails and names that file.
3. **Given** the checker built after the change, **When** its subcommand list is compared with the list recorded
   before the change, **Then** the two lists are identical (the round-named subcommand names such as `round3-guides`
   are stable public identifiers and stay).
4. **Given** the existing tests of the renamed checks, **When** they run, **Then** they pass with the same CTest names,
   the same printed result lines and the same parity records as before.

---

### User Story 2 - Dead code removed only with a caller proof (R8F09-AC02) (Priority: P1)

A reviewer must be able to see, for every piece of checker code that this feature deletes, why nothing still needs
it. The shared-utility features (MG-1023..MG-1026) replaced private copies of hashing, float spelling, repository
root search and text helpers with shared ones, and left the old names as thin forwards. Each forward or duplicate
becomes a candidate. A candidate is deleted only when a caller map shows no remaining required caller (static
references, dynamic registration by name, external use in CI or documentation) or every remaining caller is moved to
the shared successor in the same change. A candidate with an unresolved caller stays, with the reason recorded.

**Why this priority**: AC02 is the dead-code acceptance item; removing code without a proof risks deleting a check
that is reached only by name.

**Independent Test**: the caller map (one row per candidate: candidate, kind, static callers, dynamic registration,
external use, successor, decision, reason) is complete; the checker builds; every deleted candidate has decision
"deleted" with zero remaining callers; every kept candidate names its caller; a planted subcommand reached only by
registration is reported missing when absent from the build.

**Acceptance Scenarios**:

1. **Given** the caller map, **When** a reviewer reads a "deleted" row, **Then** it shows the search scope and zero
   remaining callers, or the callers moved to the named successor.
2. **Given** a candidate that is still called (statically or by name), **When** the audit is done, **Then** the
   candidate is kept and its row names the caller ("unresolved caller blocks").
3. **Given** the subcommand list check with a planted extra expected subcommand that no source registers, **When** it
   runs, **Then** it fails and names the missing subcommand (a check reached only through registration cannot vanish
   unnoticed).
4. **Given** the self-tests of every checker subcommand, **When** they run after the removals, **Then** they pass with
   the same case counts as before.

---

### User Story 3 - History stays readable (R8F09-AC04 negative) (Priority: P2)

An auditor reading the ledger, the old specs or the evidence logs must still find what they cite. Old evidence paths
in Git, ledger records, historical spec folders and dated documents are not edited; the name map in this feature's
evidence connects an old path to its new path.

**Independent Test**: the change touches no file under `.autonomy/`, `specs/` other than this feature's folder,
`docs/lab/` history, or `tests/repo_check/` batch and parity files; every old path in the name map resolves in the
base revision and every new path in the head revision.

**Acceptance Scenarios**:

1. **Given** the change set, **When** its file list is compared with the excluded areas, **Then** no excluded file is
   modified.
2. **Given** the name map, **When** each old path is looked up at the base revision and each new path at the head
   revision, **Then** all exist.

### Edge Cases

- A round label inside a stable public identifier (a subcommand name, a CTest name, a printed result line such as
  "round3 research MG-304: OK") is kept, because tests, parity records and historical evidence match it; the name map
  records it as "kept: stable id".
- A round label that names a historical artefact the check reads (for example the path
  `docs/lab/engineering/rounds/round4/accessibility-gate.md`) is data, not a name, and stays.
- A comment that cites history (which feature ported the check) is shortened to what the check does; the MG id may
  stay once as provenance.
- A forward whose successor behaves differently (for example on empty input or on error) is not a duplicate; it stays
  unless the difference is proven unreachable by its callers.
- A file rename that another open branch also edits: the rename is a pure move (content changes in a separate commit)
  so Git's rename detection carries the other branch's edits.
- A deleted helper that a test source includes directly: the test is a caller; the helper stays or the test moves to
  the successor in the same change.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each of the 14 round-named files in `tools/repo_check/checks` (`r6_274_text.h`, `r6_277_jobs.h`,
  `r6_278_util.h`, `r6_280_py.h`, `r6_283_util.h`, `r6_284_util.h`, `round3_guides.cpp`, `round3_research.cpp`,
  `round4_accessibility_gate.cpp`, `round4_journeys.cpp`, `round4_research.cpp`, `round5_handoff.cpp`,
  `round5_research.cpp`, `round6_migration.cpp`) MUST be renamed to a capability name (new names in data-model.md),
  with the rename recorded as a pure move before any content edit.
- **FR-002**: Round-labelled C++ namespaces and registration identifiers inside the renamed files (for example
  `r274`, `r6_280`, `round3_guides`) and namespace aliases that point at them (for example `namespace r277 = ...`)
  MUST be renamed by capability, and every user of them anywhere in `tools/repo_check` updated, with no namespace
  alias for the old name.
- **FR-003**: Header comments of the renamed files MUST say what the file checks or provides; round and batch history
  is reduced to at most one provenance reference.
- **FR-004**: Stable public identifiers MUST NOT change: subcommand names, CTest names, printed result and defect
  lines, exit codes, parity records, `tests/repo_check` batch files and the paths of historical documents the checks
  read.
- **FR-005**: A name map (feature evidence `name-map.tsv`) MUST list, for each renamed file and identifier, the old name, the new name and the stable
  identifier kept (if any).
- **FR-006**: A dead-code candidate list MUST cover every forward or duplicate helper in `tools/repo_check` that
  MG-1023..MG-1026 left behind, and every function in the renamed files that has no caller.
- **FR-007**: Each candidate MUST have a caller map row (feature evidence `caller-map.tsv`) covering static references (source, CMake, CI and script
  folders), dynamic registration (registered subcommand names, CTest registrations) and external use (documentation
  and CI naming the subcommand), plus the successor and the decision.
- **FR-008**: A candidate MUST be deleted only if it has no remaining required caller after its callers are moved to
  the successor in the same change; a candidate with an unresolved caller MUST be kept with its reason.
- **FR-009**: A name inventory check (CTest `governance.r8_repo_check_round_names`, self-test
  `governance.r8_repo_check_round_names_selftest`) MUST fail when a file under `tools/repo_check` has a round-labelled
  name, when a namespace or namespace alias is named `rN`, `rN_N` or `roundN`, or when a registration identifier starts
  with `rN` or `roundN` (a round label is `r` or `round` followed by digits, then `_` or the end of the name), and MUST
  be proven by planted cases for each rule.
- **FR-010**: A subcommand list check (CTest `governance.r8_repo_check_subcommands`, self-test
  `governance.r8_repo_check_subcommands_selftest`) MUST compare the checker's registered subcommands with a recorded list (a
  committed sorted file under `tests/governance/r8/`, captured at the base revision) and fail
  on any missing or extra name, proven by a planted missing name.
- **FR-011**: The new checks MUST be registered through the group's own batch file
  (`tests/repo_check/batches/r8-g7.cmake`), editing no shared registration list, and MUST run with the governance
  tests. They register no checker subcommand, so no parity record is added (the batch parity check covers only
  checker subcommand registrations).
- **FR-012**: Behaviour of every renamed or cleaned check MUST be unchanged: the existing tests of those checks and the
  checker self-tests pass with the same names, outputs and case counts.
- **FR-013**: The change MUST NOT edit `.autonomy/`, historical `specs/` folders, `docs/lab/` history, `tools/ledger`,
  product sources or `tests/repo_check` batch and parity files of earlier batches.

### Key Entities

- **Name map row**: old path or identifier, new path or identifier, kind (file, namespace, registration identifier),
  stable identifier kept.
- **Caller map row**: candidate, kind (forward, duplicate, unused function), static callers, dynamic registration,
  external use, successor, decision (deleted, kept), reason.
- **Recorded subcommand list**: the sorted subcommand names the checker registered before the change.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 files under `tools/repo_check` carry a round label in their name after the change (14 before).
- **SC-002**: 0 round-labelled namespaces or registration identifiers remain in `tools/repo_check`.
- **SC-003**: The subcommand list after the change equals the recorded list (same count, same names).
- **SC-004**: 100% of candidates have a caller map row; 100% of deleted candidates show zero remaining callers.
- **SC-005**: The planted round-named file and the planted missing subcommand are each detected (2 of 2 negatives).
- **SC-006**: Every existing test of a touched check passes unchanged (same CTest names and pass patterns).
- **SC-007**: 0 files changed in the excluded areas of FR-013.

## Assumptions

- G6 (MG-1023..MG-1026) is merged into this branch before implementation; until then the candidate list is drawn from
  G6's contracts and its branch head, and is re-checked after the merge.
- Subcommand names stay because historical evidence, parity records and CTest registrations name them (Clarification
  1); a capability alias for them is left to the test layout feature (MG-1033, F24) and its name map.
- No timing measurement is needed (AC02/AC04 have no timing part).
- The build and the targeted tests run only through the machine's build and test tokens at below-normal priority.
