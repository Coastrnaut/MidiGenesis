# Feature Specification: Goldens, re-pin cause and lab binaries drop

**Feature Branch**: `feat/mg-859-goldens-repin-labbin`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-859 (R6-284) Goldens, re-pin cause and lab binaries drop. Why: theme T34 (Portable
C++ tooling); informs paper reasons C20-R3 (inventory.md; moves no claim reason). Who: people and agents using the
MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: goldens are updated and checked by C++ with the same
results. Acceptance: every listed CTest name still exists and passes on main, each negative test still fails on its
planted defect, the parity record shows identical verdicts for all 3 ported scripts, `git ls-files` no longer lists
them or their harnesses, and governance.r6_repo_check_batch_parity passes; tests named here pass. Failure that must be
detectable: a golden or report differs."

## Context

The owner asked (2026-12-04) that repository tooling be portable C++ with CMake and CTest; Python stays only for
experiments. MG-836 (R6-260) created the `mg_repo_check` program that hosts repository checks as subcommands; MG-651
(R6-249, passed) introduced the one golden front end, the pin manifest and the re-pin cause rule. This batch moves the
three remaining tools of that area, plus the golden tests under `tests/r6/goldens/`, out of Python:

| Old tool | New command (product-facing) | CTest names (unchanged) |
|---|---|---|
| golden front end (MG-651; MCP, regression, journeys, pins classes; pin manifest check) | `mg_repo_check goldens update` and `mg_repo_check goldens check-pins`, driven by the front end `cmake -P cmake/goldens_update.cmake` | `governance.r6_update_goldens_report`, `governance.r6_pin_manifest`, `governance.r6_mcp_interop_structural` |
| re-pin cause check (MG-651, RP-170 P4) | `mg_repo_check repin-cause`, driven by `cmake -P cmake/repin_cause.cmake` | `governance.r6_repin_cause` |
| research binary drop (build proposal B5) | `mg_repo_check lab-bin`, driven by `cmake -P cmake/lab_bin_drop.cmake` | `governance.lab_bin_drop` |
| model-reference single-source test (MG-651 User Story 2) | `mg_repo_check model-ref-single-source` | `governance.r6_model_ref_single_source` |

The Python harnesses (the five `tests/r6/goldens/test_*.py` files with their shared helper and planted MCP server, and
`tests/scripts/test_lab_bin_drop.py`) become CMake script drivers and fixture files; the forwarder
`tests/scripts/mcp_refresh_goldens.py` goes too. Each new command starts no program itself: the CMake front ends run
git, the MCP stdio script, the test tools, windeployqt and the captured commands, with CMake timeouts, and hand the
results to `mg_repo_check`.

## Clarifications

### Session 2026-12-04

- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Goldens are regenerated and checked by C++ with the same results (Priority: P1)

A developer or agent regenerates golden files with a stated reason, or checks the pin manifest, and gets byte-identical
goldens, the same JSON diff report and the same refusals as the Python front end gave.

**Why this priority**: it is the purpose of the feature; a differing golden or report would silently change what the
tests guard.

**Independent Test**: `ctest --preset windows-msvc-release -R "^governance\.r6_(update_goldens_report|pin_manifest|mcp_interop_structural)$"`
passes, and the parity record shows equal before/after sha256 of every golden the update writes.

**Acceptance Scenarios**:

1. **Given** a planted git repository and build folder, **When** the golden update runs without `--reason`, with an
   empty or blank reason, or with an unknown class, **Then** it exits 2 with `update_goldens: REFUSED ...` naming the
   missing reason or listing the known classes (mcp, regression, journeys, pins) and writes nothing.
2. **Given** a planted repository with an untracked file, **When** the update runs, **Then** it exits 2 naming that
   path and writes nothing.
3. **Given** a planted build binary older than a tracked `src/` file, **When** the MCP class runs, **Then** it exits 2
   with a stale-build refusal naming `midigenesis_mcp` and writes nothing.
4. **Given** a clean planted repository and a fresh build, **When** the MCP class runs with a reason, **Then** it exits
   0, writes the session goldens and the tool catalogue, and the report (schema `mg.goldens.report/1`) carries the
   reason, the revision, the classes and per file the old and new sha256, the changed-line count and the added,
   removed and changed tools; a rerun reports 0 changed files; one added tool reports exactly one changed catalogue
   line with `tools_added` = that tool.
5. **Given** the checked-in tree, **When** `mg_repo_check goldens check-pins` runs, **Then** it prints
   `pins: OK <files> files <literals> literals` and exits 0; the paper-critical pins are classified `determinism`.
6. **Given** a planted tree with one defect each (a determinism value changed in place, in a copy of the real
   regression library and in a planted library; an unlisted literal; a behaviour entry without a property check or
   with an unregistered test; an input count drift), **When** check-pins runs, **Then** it exits 1 with the defect line
   naming the file (and the value for determinism); a behaviour count change passes.
7. **Given** a committed planted tree with a new library version and a corpus-style pin that keeps its previous value,
   **When** the pins class runs with a reason, **Then** the manifest is regenerated (rule applied, values recorded),
   check-pins passes and the report lists only the manifest; **Given** an in-place change, **When** the pins class
   runs, **Then** it exits 1 with `changed in place` and the manifest is not rewritten.
8. **Given** the real checked-in goldens and a fresh Release build, **When** `goldens update --class mcp,pins` runs on a
   clean tree, **Then** every golden it writes is byte-identical to the checked-in file (recorded before/after sha256 in
   the parity record).

---

### User Story 2 - The MCP golden structure is still guarded (Priority: P1)

A developer changing the MCP tool registry sees the structural golden rules hold: one added tool or one edited
description changes exactly one golden line, protocol-shape faults are caught, and header hashes are stored as tokens.

**Why this priority**: it is what keeps MCP golden maintenance cheap without weakening the protocol checks.

**Independent Test**: `ctest --preset windows-msvc-release -R "^governance\.r6_(mcp_interop_structural|model_ref_single_source)$"` passes.

**Acceptance Scenarios**:

1. **Given** a planted registry served by the planted MCP server, **When** goldens are written for it and for a copy
   with one added tool, one edited description, and a changed model reference (header and served hash together),
   **Then** the changed-line counts are 1, 1 and 0.
2. **Given** goldens of the planted registry, **When** the comparison runs against an added, a removed and a changed
   tool and against a missing `jsonrpc`, a reply with both result and error and an extra reply line, **Then** each
   fails with its message (`added [planted.delta]`, `removed [planted.beta]`, `changed [planted.gamma]`,
   `lacks jsonrpc`, `exactly one of result/error`, `expected 4 responses`); matching output passes for both sessions;
   a served hash unlike the header constant fails.
3. **Given** the real tree, **When** `mg_repo_check model-ref-single-source` runs, **Then** the model reference and
   schema hashes each occur in exactly their header under tests/, include/ and src/, the MCP goldens carry the hash
   tokens, the songwriter prompt pins use the masked composition; **Given** a planted copy with a fixture that copies
   the literal, **When** it runs, **Then** it exits 1 naming the copying file.

---

### User Story 3 - Every fixture re-pin still needs a cause (Priority: P1)

A reviewer runs the re-pin cause check over a commit range and every modified fixture without a product change, a
well-formed `Re-pin-cause:` trailer or an added reason entry is reported, exactly as before.

**Why this priority**: it protects determinism pins against silent re-pinning.

**Independent Test**: `ctest --preset windows-msvc-release -R "^governance\.r6_repin_cause$"` passes.

**Acceptance Scenarios**:

1. **Given** a planted commit modifying only a fixture, **When** the check runs on it, **Then** it exits 1 with
   `repin: <sha12> <path>: no cause`.
2. **Given** a fixture change together with a product source change, a `Re-pin-cause: MG-651` or `Re-pin-cause: <sha>`
   trailer, or an added reason entry, **When** the check runs, **Then** it exits 0.
3. **Given** an empty trailer value, a value with extra words, a cause mentioned mid-line or prose containing the word
   reason, **When** the check runs, **Then** it exits 1 (the empty value marked `(malformed Re-pin-cause value)`).
4. **Given** an added or deleted fixture or a merge commit, **When** the check runs, **Then** they are not events
   (`0 re-pin event(s)`, `"violations": 0` with `--json`); a test source whose change is only a hex literal is an event.
5. **Given** a range that git cannot resolve, **When** the check runs, **Then** it exits 2 with `repin: usage error`.

---

### User Story 4 - The research binary drop works without Python (Priority: P2)

The lead publishes the research-facing executables to `out/lab-bin/<short-sha>/` with the same manifest, refusals,
dry run and pruning as before.

**Why this priority**: research sessions depend on a known, hashed build, but the drop is a per-merge lead step, not a
gate.

**Independent Test**: `ctest --preset windows-msvc-release -R "^governance\.lab_bin_drop$"` passes.

**Acceptance Scenarios**:

1. **Given** a temporary git repository and fake executables, **When** the drop runs, **Then** the manifest records
   the commit, short sha, dirty flag, preset, UTC time with microseconds, the executables, the sha256 of every copied
   executable and non-Qt build DLL (matching the copied files), the announced env-script Qt fallback naming the Qt bin
   folder, and every capture as unavailable because a fake executable is never started; LATEST.txt names the drop;
   the build files stay in place; no staging folder is left.
2. **Given** changes only under docs/lab/, **When** the drop runs, **Then** it is not dirty; **Given** a changed
   README, **Then** it is dirty with that path listed.
3. **Given** older drops, **When** the drop runs with `--keep 3` and `--keep 0`, **Then** the newest are kept, the
   current drop is never pruned and non-drop folders stay.
4. **Given** an executable older than HEAD's commit time, **When** the drop runs, **Then** it exits 2 (refused) and
   writes nothing; with `--allow-stale` it publishes and lists the stale executable; a missing executable exits 2 and writes nothing.
5. **Given** `--dry-run`, **When** the drop runs, **Then** it prints the plan (short sha, DLLs, `LATEST.txt -> <short>`)
   and writes nothing; a rerun on the same commit replaces the drop.
6. **Given** a real Windows executable, **When** its imports are read, **Then** DLL names are listed; a non-PE file
   gives none.

---

### User Story 5 - Parity is proven before the Python files go (Priority: P1)

The lead merging the batch sees, for each ported tool, identical verdicts old and new on the current tree and on every
planted negative case, that the old files are gone and that no CTest name was lost.

**Independent Test**: `governance.r6_repo_check_batch_parity` passes; `git ls-files` lists none of the three scripts
nor their harnesses; the before/after `ctest -N` name lists are identical.

**Acceptance Scenarios**:

1. **Given** the batch parity record, **When** `governance.r6_repo_check_batch_parity` runs, **Then** every
   registration of this batch has a record with equal old and new verdicts and every replaced file is absent.
2. **Given** the old and new `ctest --preset windows-msvc-release -N` name lists, **When** compared, **Then** the diff
   is empty and recorded in `.autonomy/evidence/MG-859/ctest-names.diff`.
3. **Given** a ported tool, **When** its replacement lands, **Then** the old file and its harness are deleted in the
   same commit that switches the CTest registration, and every caller (guides, CMake comments, fixtures text) names
   the new command.

### Edge Cases

- No git on the machine: the front ends cannot run and the tests that need git fail, as the harnesses did.
- A reason or argument the platform cannot pass to a child program: the front end refuses instead of passing a changed
  value.
- The pins class runs on a tree without the manifest: `update_goldens: FAIL` (exit 1), as before.
- A captured command that hangs: stopped by the per-capture timeout and recorded as unavailable.
- windeployqt fails: the failure text is recorded and the env-script fallback is announced.
- An MCP session, the regression tool or the journeys tool fails: `update_goldens: FAIL` with the tool output, exit
  1; files written by classes that ran before stay written (as before) and no report is written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_repo_check goldens update` (through `cmake -P cmake/goldens_update.cmake`) MUST keep the options,
  refusals (exit 2, nothing written), class order, written files and report schema `mg.goldens.report/1` of the Python
  front end, with byte-identical golden output.
- **FR-002**: `mg_repo_check goldens check-pins` MUST give the same `pins:` lines and exit codes (0 OK, 1 problems) as
  `--check-pins`.
- **FR-003**: `mg_repo_check repin-cause` (through `cmake -P cmake/repin_cause.cmake`) MUST give the same events,
  causes, violation lines, `--json` output fields and exit codes (0, 1, 2) as the Python check.
- **FR-004**: `mg_repo_check lab-bin` (through `cmake -P cmake/lab_bin_drop.cmake`) MUST keep the options, manifest
  schema `mg-lab-bin-drop/1` and fields, refusals (exit 2), dry run, pruning, staging and LATEST.txt of the Python drop.
- **FR-005**: `mg_repo_check model-ref-single-source` MUST check the single-source rule of the former test on the real
  tree and planted copies.
- **FR-006**: The six CTest names (`governance.r6_mcp_interop_structural`, `governance.r6_update_goldens_report`,
  `governance.r6_pin_manifest`, `governance.r6_repin_cause`, `governance.r6_model_ref_single_source`,
  `governance.lab_bin_drop`) MUST keep existing and pass, each still failing its planted defects; the planted MCP
  server becomes a fixture served without Python.
- **FR-007**: The three scripts, the six Python harnesses, the shared helper, the planted Python server and the
  forwarder MUST be deleted in the commit that switches the registrations; `git ls-files` lists none of them.
- **FR-008**: The parity record `tests/repo_check/parity/r6-284.json` and `.autonomy/evidence/MG-859/parity.md` MUST
  record old and new verdicts (exit code and defect lines) on the current tree and every planted case, plus the
  before/after sha256 of the goldens the update writes; the `ctest -N` name list diff MUST be empty and recorded in
  `.autonomy/evidence/MG-859/ctest-names.diff`; each named test run MUST be logged under `.autonomy/evidence/MG-859/`
  with command, exit code, log sha256 and revision.
- **FR-009**: The new code and its CMake MUST be standard C++20, CMake and CTest only (no Windows-only headers or calls,
  no cmd or powershell), Qt-free, offline, with no download; programs, timeouts and logs run through CMake. No src/ or
  include/ file changes. Evidence holds no home path and no credential (temporary roots redacted).
- **FR-010**: Every caller (docs/guides/build.md, docs/mcp/protocol.md, tests/cmake/mcp_stdio_test.cmake comments and
  the pin manifest's regeneration notes) MUST name the new commands.

### Key Entities

- **Golden report**: JSON `mg.goldens.report/1` with reason, revision, dirty, classes, files (path, old/new sha256,
  changed lines, tools added/removed/changed) and changed_files.
- **Pin manifest**: `tests/fixtures/pins-manifest.json` (`mg.pins.manifest/1`), unchanged in format.
- **Lab drop manifest**: `manifest.json` (`mg-lab-bin-drop/1`) in each drop.
- **Parity record**: `tests/repo_check/parity/r6-284.json`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 CTest names exist before and after and pass in Release; the `ctest -N` name list diff is empty.
- **SC-002**: 100% of parity cases (current tree plus every planted case of the three tools) show equal old and new
  exit codes and defect lines; every golden written by the update has equal before/after sha256.
- **SC-003**: 0 of the replaced Python files remain tracked; `governance.r6_repo_check_batch_parity` passes.
- **SC-004**: 0 outbound connections and 0 USD; the new code contains no Windows-only header, cmd or powershell use.

## Assumptions

- A cmake front end is the documented entry point because the owner rule puts program starts in CMake; the C++
  subcommand holds every decision and file write.
- The front ends find `mg_repo_check` in the Release build folder unless told otherwise.
- Python's microsecond timestamp and `str(TimeoutExpired)` texts are reproduced in shape, not byte for byte, where a
  clock or a process timeout is involved (not part of any test verdict).
- Research-owned docs/lab files naming the deleted scripts are listed for the research session, not edited.
