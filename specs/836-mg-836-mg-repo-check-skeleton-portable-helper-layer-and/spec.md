# Feature Specification: mg_repo_check skeleton, portable helper layer and the first three checks

**Feature Branch**: `feat/mg-836-repo-check-skeleton`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-836 (R6-260) mg_repo_check skeleton, portable helper layer and the first three checks.
Why: theme T34 (Portable C++ tooling); informs paper reasons C20-R3 (inventory.md; moves no claim reason). Who: people
and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: one C++ program hosts the
repository checks with shared, tested helpers. Failure that must be detectable: a ported check gives a different
verdict, or a test name is lost."

## Context

The owner asked (2026-12-04) that the repository stay primarily C++: Python is reserved for experiments and for build
steps that cannot be done otherwise, and the tooling must be portable so the build can later move to Linux. Today
every repository check is its own Python file. This feature creates the single C++ program that will host all of them
(`mg_repo_check`, one subcommand per check), the shared helpers every later batch uses, and ports the first three
checks: the active-scope check (CTest `governance.active_scope`, with its negative test
`governance.active_scope_negative`), the edit-path inventory check (`governance.edit_paths`, with
`governance.edit_paths_negative`) and the artwork check (`docs.artwork`). Later batches (R6-268..R6-280) add
subcommands; they must be able to do so in parallel with few merge conflicts.

## Clarifications

### Session 2026-12-04

- Q: Does mg_repo_check link Qt? → A: No: it links only mg_core (for JSON) and the standard library.
- Q: Where does the file list come from? → A: From `git ls-files` run by the CTest driver with execute_process and
  passed as a file, so the C++ code starts no process.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One portable program runs the repository checks (Priority: P1)

A developer or agent runs `ctest --preset windows-msvc-release` and the three ported checks run as subcommands of
`mg_repo_check` under their old CTest names, with the same verdicts the Python checks gave.

**Why this priority**: it is the point of the feature: the checks move to C++ without losing a test or changing a
verdict.

**Independent Test**: `ctest --preset windows-msvc-release -R "^(governance\.active_scope|governance\.edit_paths|docs\.artwork)$"`
passes, and the parity record shows equal verdicts for the old and the new check on the current tree and on every
planted negative case.

**Acceptance Scenarios**:

1. **Given** the Release preset is configured, **When** the Release build runs, **Then** `mg_repo_check` is built and
   the core preset still configures and builds (it compiles the Qt-free `mg_repo_check` too, nothing else changes)
   and its filtered test list is unchanged (the new tests are all `governance.*` or `docs.*`, which the core test
   presets exclude).
2. **Given** the current tree, **When** `governance.active_scope`, `governance.edit_paths` and `docs.artwork` run,
   **Then** each passes with the same exit code and the same defect lines as the Python check it replaces, recorded in
   the parity record.
3. **Given** a planted tree with a removed neural-model term in a source file, a header, a JSON data file or a user
   guide, **When** the active-scope check runs on it, **Then** it exits 1 and prints one `SCOPE <path>:<line> <term>`
   line naming the file and the term; **Given** the same term only in an excluded or allowlisted path, or a generic
   `tokenize(` identifier, **Then** it exits 0.
4. **Given** a planted edit-path inventory with a missing entry file, a missing entry symbol, an unknown service
   operation or a service change kind without an inventory row, **When** the edit-path check runs, **Then** it exits 1
   with one `ERROR ...` line naming the problem; a clean planted tree exits 0 with
   `edit_paths_check: OK (2 paths, 2 change kinds)`.
5. **Given** a planted tree with an image file under `src/`, an icon not named in the design tokens, a token icon that
   is missing, or an icon with a foreign paint, a wrong view box, a missing title or a link, **When** the artwork check
   runs, **Then** it exits 1 with one `ERROR <rule>: ...` line per defect; a clean planted tree exits 0.
6. **Given** a ported Python check, **When** its replacement lands, **Then** the Python file (and its Python negative
   harness) is deleted in the same commit that switches the CTest registration, and `ctest -N` lists exactly the same
   test names before and after (the list diff is recorded and empty).

---

### User Story 2 - Shared, tested helpers for every later check (Priority: P1)

A feature agent porting the next batch of checks uses tested helpers instead of re-implementing root discovery, file
listing, Markdown parsing, JSON reading and defect reporting.

**Why this priority**: every later batch (R6-268..R6-280) depends on these helpers; an untested helper would spread
defects into each port.

**Independent Test**: `ctest -R "^governance\.r6_repo_check_helpers$"` runs the helper self-tests and every
registered check's planted cases.

**Acceptance Scenarios**:

1. **Given** a temporary tree with the root marker at its top and a nested folder three levels down, **When** root
   discovery starts in the nested folder, **Then** it returns the top; **Given** a tree without the marker, **Then**
   discovery reports that no root was found.
2. **Given** a fixture Markdown page with inline links, a link inside a code span or fence, headings (including
   duplicates and punctuation) and a table, **When** the page is parsed, **Then** the links (target and line), the
   heading anchors and the table rows are returned as expected; links in code are not returned.
3. **Given** a fixture page with a link to a missing file and a link to a missing anchor on its line N, **When** the
   link helper checks the page, **Then** it reports `DEFECT <file>:<N> ...` for each broken link and no defect for the
   valid links.
4. **Given** a file list written by the CTest driver, **When** the file-list helper loads it, **Then** only listed
   files that exist are returned, in sorted order; **Given** no file list, **Then** the helper walks the tree and
   prunes `.git`, tool caches and the top-level `build`, `out` and `.claude` folders.
5. **Given** a defect reporter with two defects, **When** the check finishes, **Then** one `DEFECT <file>:<line> <text>`
   line is printed per defect and the exit code is 1; with no defects the exit code is 0.
6. **Given** a JSON fixture, **When** the JSON helper reads it, **Then** values are returned; malformed JSON is a
   reported error (exit 2), not a crash.

---

### User Story 3 - Batch parity is checked against the registrations (Priority: P2)

The lead merging later batches can rely on a test that refuses a registration without a parity record and a parity
record whose test is no longer registered.

**Why this priority**: it turns "keep every test name and verdict" into a standing check for all later batches.

**Independent Test**: `ctest -R "^governance\.r6_repo_check_batch_parity$"`.

**Acceptance Scenarios**:

1. **Given** the committed parity records of every batch and the registrations written at configure time, **When**
   `governance.r6_repo_check_batch_parity` runs, **Then** it passes when every registered `mg_repo_check` test appears
   in exactly one parity record with equal recorded verdicts, every test name in a parity record is registered, and
   every Python file a record says was replaced no longer exists.
2. **Given** a planted registration list with a test missing from the parity records, **When** the batch-parity check
   runs on it, **Then** it exits 1 naming the test.
3. **Given** a planted parity record whose test name is not registered (a lost test name), **Then** it exits 1 naming
   the test.
4. **Given** a planted parity record with unequal verdicts, or a replaced Python file that still exists, **Then** it
   exits 1 naming the check.

### Edge Cases

- A file in the file list that no longer exists on disk is skipped (a tracked file deleted in the work tree).
- The file list cannot be produced (not a git work tree): the check walks the tree instead and still passes or fails
  on the same files a filesystem walk finds.
- An unreadable file: the check exits 2 with a message naming the file (never a silent pass).
- An unknown subcommand or a missing argument: exit 2 with the list of subcommands.
- Non-ASCII text and CRLF line endings: lines are counted exactly as the Python checks counted them (Python
  `str.splitlines()` boundaries: LF, CR, CRLF and the other Unicode line separators), so defect line numbers match.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repository MUST provide one Qt-free, portable C++20 development program, `mg_repo_check`, built by
  the normal CMake presets and never installed, that hosts repository checks as subcommands
  (`mg_repo_check <subcommand> [--root DIR] [--files FILE] [--self-test]`).
- **FR-002**: The program MUST use only the C++20 standard library and the Qt-free core JSON reader; it MUST NOT use
  Windows-only headers or calls (`windows.h`, COM, .NET, Win32), start other programs, open network connections, or
  read or write credentials; its CMake MUST NOT call `cmd` or `powershell`. Running programs (for example
  `git ls-files`), timeouts, logs and hashes are done by CMake and CTest.
- **FR-003**: A shared helper layer MUST provide repository-root discovery (walk up to the folder holding
  `CMakePresets.json`), the repository file list (from a list file the CTest driver writes with
  `git ls-files --cached --others --exclude-standard` through CMake `execute_process` and passes with `--files`; a
  pruned filesystem walk only when no list is given, as in planted temporary trees), Markdown link, heading-anchor and table parsing, a broken-link finder, JSON reading and a
  defect reporter (one `DEFECT <file>:<line> <text>` line per defect, exit 1).
- **FR-004**: The helper layer MUST have a self-test (`mg_repo_check self-test`) covering every helper of FR-003 and
  running the planted cases of every registered check; it is registered as `governance.r6_repo_check_helpers`.
- **FR-005**: The active-scope check (`mg_repo_check active-scope`) MUST give the verdicts of `scripts/scope_check.py`:
  the same term list, folders, file names, suffixes, exclusions and allowlist, applied to the repository file list
  of FR-003 (clarification Q2: git-ignored files are not read), the same
  `SCOPE <path>:<line> <term>` defect lines, exit 0/1/2 and a summary line starting `active scope clean` on success.
  The removed-model term list MUST live in one data file read by this check and by the docs check (no second copy).
- **FR-006**: The edit-path check (`mg_repo_check edit-paths`) MUST give the verdicts of
  `scripts/edit_paths_check.py`, including the `ERROR ...` lines and the success line
  `edit_paths_check: OK (<rows> paths, <kinds> change kinds)`.
- **FR-007**: The artwork check (`mg_repo_check artwork`) MUST give the verdicts of `scripts/artwork_check.py`,
  including the `ERROR <rule>: ...` lines and the summary
  `artwork check: <n> source files scanned, <m> original icons, <k> defects`.
- **FR-008**: Each ported check MUST keep its CTest names (`governance.active_scope`,
  `governance.active_scope_negative`, `governance.edit_paths`, `governance.edit_paths_negative`, `docs.artwork`) and
  its pass expression; the negative tests run the check's planted cases (`<subcommand> --self-test`).
- **FR-009**: Checks MUST be registered through one CMake function,
  `mg_add_repo_check(NAME <ctest name> CHECK <subcommand> [ARGS ...] [WILL_FAIL] [FIXTURE <dir>]
  [PASS_REGULAR_EXPRESSION <rx>])` (the last option keeps a ported test's pass expression); each check is one
  source file that registers its subcommand itself, and each batch adds its own CTest list file and parity record, so
  parallel batches edit no shared list.
- **FR-010**: Before a Python file is deleted, its replacement MUST be run beside it on the current tree and on every
  planted negative case of its tests, and both verdicts (exit code and defect lines) recorded in
  `.autonomy/evidence/MG-836/parity.md` and in a committed machine-readable parity record for the batch; the Python
  file and its Python harness are deleted in the same commit that switches the CTest registration.
- **FR-011**: `governance.r6_repo_check_batch_parity` MUST compare the committed parity records of every batch with
  the registrations written at configure time and fail (exit 1, one `DEFECT` line each) on a registered test without
  a record, a recorded test that is not registered, unequal recorded verdicts, or a replaced Python file that still
  exists; it MUST have planted negative cases in its self-test.
- **FR-012**: `ctest --preset windows-msvc-release -N` MUST list exactly the same test names before and after this
  feature apart from the two new tests `governance.r6_repo_check_helpers` and
  `governance.r6_repo_check_batch_parity`; the diff is recorded in `.autonomy/evidence/MG-836/ctest-names.diff`.
- **FR-013**: Guides and checks that name the deleted Python files or read test registrations MUST be updated in the
  same change (the guides name `mg_repo_check <subcommand>`; static test-name readers also recognise
  `mg_add_repo_check(NAME ...)`), so the governance and docs suites stay green.
- **FR-014**: From this merge on, a new repository check is an `mg_repo_check` subcommand, never a new
  `scripts/*.py`; `scripts/r6/**` (the Round 6 experiment and paper-evidence pipeline) stays Python under the owner's
  experiments exception.

### Exit codes

| Exit | Meaning |
|---|---|
| 0 | check passed (no defects) |
| 1 | defects found (one line each) |
| 2 | usage error, unknown subcommand, duplicate subcommand registration, unreadable input or malformed JSON |

Through CTest, the registered driver reports any non-zero exit of the program as a failed test (exit 1); a test with
a pass expression passes only when its success line is printed.

### Key Entities

- **Subcommand registration**: name, one-line summary, run function, planted-case function.
- **File list**: sorted repository-relative paths of existing files.
- **Defect**: file, line, text; printed in the check's own line format.
- **Parity record** (one per batch): batch id, MG id, and per check: subcommand, CTest names, replaced files, and the
  old and new verdicts (exit code, defect lines) on the current tree and on each planted case.
- **Registration list**: CTest name and subcommand of every `mg_add_repo_check` call, written at configure time.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The five named tests (`governance.active_scope`, `governance.edit_paths`, `docs.artwork`,
  `governance.r6_repo_check_helpers`, `governance.r6_repo_check_batch_parity`) are listed (count check 5/5) and pass
  in the Release preset.
- **SC-002**: The parity record shows equal verdicts (exit code and defect lines) for 3 of 3 ported checks on the
  current tree and on 100% of the planted negative cases of their tests.
- **SC-003**: 0 test names are lost: the before/after `ctest -N` name diff contains only the two added test names.
- **SC-004**: The full Release suite has no new failure compared with main.
- **SC-005**: The new program's sources and CMake contain 0 Windows-only includes or calls and start 0 processes.

## Assumptions

- `mg_repo_check` links only the Qt-free core (for JSON) and the standard library (clarification Q1).
- `scripts/repo_files.py` stays until its last Python importer is ported; its walk rules are reproduced by the C++
  file-list helper.
- The current tree passes all three checks; parity on the current tree is therefore a pass/pass comparison, and the
  planted cases carry the failing comparisons.
- Offline only, zero outbound connections, 0 USD.
