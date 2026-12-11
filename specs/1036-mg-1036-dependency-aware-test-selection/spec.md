# Feature Specification: Dependency-aware test selection with full fallback (MG-1036)

**Feature Branch**: `round8/mg-1036-1052-select-release`

**Created**: 2026-12-09

**Status**: Draft

**Input**: User description: "MG-1036 (Round 8 F27-E, handle F26): dependency-aware test selection. Acceptance
R8F26-AC01 known leaf change, R8F26-AC02 unknown resource (shared with R8F03-AC03), R8F26-AC03 rename/delete (shared
with R8F03-AC04), R8F26-AC04 batch (shared with R8F24-AC02). Leaf change, unknown resource, rename/delete, batch;
unknown or omitted dependency falls back to the full run, no cached selection. A path-to-label map under cmake/ and a
selection script; S4 (CMakePresets.json) after MG-1014. Predecessors MG-1014 (tiers), MG-1006 (dependency graph),
MG-1004 (disposition table). Planted fixtures only."

## Context

Agents today pick hand-written test name patterns for their targeted runs (cycle-time rule 2). A pattern that misses
a test which depends on the changed file gives a green run that proves nothing. Round 8 (planning note F27 §4 P5, §6
tier T0, §9) asks for a selection that is derived from the changed paths on every run, that is conservative (anything
it cannot place runs the full gate tier), and that never reuses an earlier selection or an earlier pass.

The selection has two sources of dependency knowledge:

1. A reviewed **path map** (one tracked machine-readable table under cmake/) from path patterns to the tests that
   cover them (by test name pattern or label), or to `full` for paths whose effect is wide (shared headers, build
   files, the map itself).
2. The **tests' own declared inputs**: each registered test's command arguments, environment values and working
   directory as listed by the test runner. A test that names a changed file, or a folder that holds it, is selected
   even when the map forgot it.

Anything else is an unknown dependency and gives the full gate tier (MG-1014 `tier_gate`, which equals the full
default run). The selection only adds tests to the gate's set; it never removes a test from the gate, the batch gate
stays the only full run of record, and no test registration changes (owner rule, steer.md 11.10).

## Clarifications

### Session 2026-12-09

- Q: When a map row names a test pattern or label that matches no registered test, is that a narrow selection or an
  error? → A: It is an uncertain mapping: the selection falls back to the full gate tier and names the stale row
  (never an empty green run; reversible lead default).
- Q: Does the selection consult the C++ unit/include graph of MG-1006? → A: Not in this feature. Wide C++ paths
  (headers under include/, src/, tools/ shared code) are mapped to `full` in the map, so a C++ change outside a mapped
  leaf area runs the full gate; graph-based narrowing of C++ changes is a later improvement (reversible default; the
  graph's own full-gate verdict is equally conservative).
- Q: Which changed paths are evaluated? → A: The union of committed changes against a base revision (default: the
  merge base with `round8/integ` if that ref exists, else `HEAD~1`), staged and unstaged changes and untracked files,
  each time the script runs. A rename contributes the old and the new path; a delete contributes the old path
  (reversible default).
- Q: Is a skipped test a pass in the batch result? → A: No. A selected test that was skipped, disabled or not run is
  flagged `not-run` and the aggregate verdict is `incomplete` (non-zero exit), separate from `fail` (reversible
  default).
- Q: Is the always-on smoke set (tier T0 `tier_fast`) added to every selection? → A: Yes by default (governance, docs
  and build script checks, as cycle-time rule 2(b) already asks); the operator can turn it off (reversible default).
- Q: MG-1004's disposition table is not on this branch's base. → A: Divergence note: the selection does not read
  dispositions; a later relabel (MG-1087) uses them. Disjoint files, no wait.
- Q: Does the selection replace the agents' targeted test rule (cycle-time rule 2) now? → A: No. It is an
  opt-in tool that agents may use beside rule 2; changing the rule is an owner amendment for the daily window, and the
  batch gate stays the only full run (reversible default).
- Q: Which paths count as a test's declared inputs? → A: Only values that resolve to a file or folder strictly below
  the source root (after `/` normalisation); build-tree paths, the source root itself and paths outside the tree are
  ignored, so a test that names only its work folder adds nothing and its paths rely on the map (reversible default).
- Q: Are path comparisons case-sensitive? → A: No: map patterns, changed paths and declared inputs are compared ASCII
  case-insensitively on every host, which can only select more tests, never fewer (reversible default).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A leaf change runs the tests that cover it (Priority: P1)

An agent changes one file in a leaf area (for example a test fixture or one check source that only its own tests
use) and runs the selection. The run lists which tests were selected and why, runs exactly those tests plus the
smoke set, and its failures are the same failures the full suite shows for that change.

**Why this priority**: This is the speed gain (planning note P5). Without it agents keep guessing patterns.

**Independent Test**: In a planted repository with two areas and a test per area, change a file of area A so that the
area-A test fails (a relevant mutant). The selection picks the area-A test, the run fails on it, and a full run of
the same tree fails on the same test and no other (R8F26-AC01).

**Acceptance Scenarios**:

1. **Given** a planted repository whose map places `area_a/**` on the area-A test, **When** only `area_a/data.txt`
   changes, **Then** the selection is `selected` with the area-A test (reason: map row) and not the area-B test, and
   the selected and executed names are written to the selection record.
2. **Given** the same change made into a failing mutant, **When** the selection runs and then the full suite runs,
   **Then** every test that fails in the full run is in the selection, and the selection run fails.
3. **Given** a changed file that no map row covers but that a test names in its own command line, **When** the
   selection runs, **Then** that test is selected (reason: declared input) and the verdict is still `selected`.

---

### User Story 2 - Unknown or uncertain changes run the full gate (Priority: P1)

An agent changes a file no map row and no test input covers (a new resource, a header, a build file), or the map
itself, or a map row is stale. The selection never runs an empty or narrowed set: it runs the full gate tier and says
why, or refuses when it cannot run.

**Why this priority**: A green targeted run after an unmapped change is the failure the feature exists to prevent
(R8F26-AC02, R8F03-AC03).

**Independent Test**: Plant an unmapped resource that a test reads without naming it, change it into a failing
mutant, and check that the selection verdict is `full-gate` with reason `unknown path`, that the full gate runs, and
that the failure is found; compare the executed list with the full list (equal).

**Acceptance Scenarios**:

1. **Given** a change to an unmapped path, **When** the selection runs, **Then** the verdict is `full-gate`, the
   reason names the path, and the executed list equals the full gate list.
2. **Given** a change to a path mapped to `full` (build file, shared header, the map, the selection script),
   **When** the selection runs, **Then** the verdict is `full-gate` with reason `mapped full`.
3. **Given** a map row whose test pattern matches no registered test, **When** a path under that row changes,
   **Then** the verdict is `full-gate` with reason `stale map row`.
4. **Given** no changed paths at all, **When** the selection runs, **Then** it runs the smoke set only and reports
   `no changes` (no claim beyond that); with the smoke set off it refuses with a non-zero exit rather than report an
   empty green run.
5. **Given** the changed paths cannot be computed (no repository, unknown base), **When** the selection runs,
   **Then** it refuses with a non-zero exit and runs nothing.

---

### User Story 3 - Renames, deletes and every new run are evaluated fresh (Priority: P2)

An agent renames or deletes files, or runs the selection again after more edits. Each run recomputes the changed
paths, the test listing and the mapping; nothing from an earlier run (selection or pass) is reused.

**Why this priority**: R8F26-AC03 and R8F03-AC04 forbid stale selections and cached passes.

**Independent Test**: In the planted repository rename an area-A file into area B and delete another, run the
selection twice with an edit in between, and plant an earlier selection record that claims a pass; the second run's
record reflects only the current changes, and the planted record has no effect.

**Acceptance Scenarios**:

1. **Given** a rename from `area_a/x.txt` to `area_b/x.txt`, **When** the selection runs, **Then** both the old and
   new paths are evaluated and both areas' tests are selected; a rename whose new path is unmapped gives
   `full-gate` (reason `unknown path`).
2. **Given** a deleted file in a mapped area, **When** the selection runs, **Then** the old path is evaluated and the
   area's tests are selected; a deleted unmapped file gives `full-gate`.
3. **Given** a selection record left by an earlier run (including one claiming a pass), **When** the selection runs
   again, **Then** the record is rewritten from the current changes and the earlier pass is not reported.
4. **Given** an omitted dependency (a test reads a file in another area that neither the map nor its declared inputs
   name, and that file is unmapped), **When** that file changes, **Then** the selection falls back to the full gate
   and the failure is found.

---

### User Story 4 - Batch result is per case with an honest aggregate (Priority: P2)

After the selected tests run, the agent gets one status line per selected case and one aggregate verdict. A failed
case fails the aggregate; a case that was skipped or never ran is flagged and the aggregate is not a pass.

**Why this priority**: R8F26-AC04 and R8F24-AC02: an early stop or skip must not read as success.

**Independent Test**: Feed the verifier planted per-case result files: all pass; one fail; one skipped; one selected
case missing from the results (early stop); verify the per-case lines and the aggregate for each.

**Acceptance Scenarios**:

1. **Given** results where every selected case passed, **When** they are verified, **Then** each case shows `pass`
   and the aggregate is `pass` (exit 0).
2. **Given** one failed case, **Then** that case shows `fail` and the aggregate is `fail` (non-zero exit).
3. **Given** one skipped case or one selected case absent from the results, **Then** that case shows `not-run`, and
   the aggregate is `incomplete` (non-zero exit) even when every other case passed.
4. **Given** results that contain a case not in the selection, **Then** it is listed as `extra` and does not change
   the verdict of the selected cases.

### Edge Cases

- A changed path with Windows separators is normalised to `/`; all comparisons ignore ASCII case on every host.
- A path that matches several map rows selects the union of their tests; any `full` row wins.
- A test's declared input names the source tree root itself: it is not treated as naming every file (only folders
  below the root count), otherwise every change would select it.
- The map file is malformed (wrong column count, unknown selector kind): the selection refuses with the line number.
- The test listing cannot be read: refusal, never an empty selection.
- Very large change sets (more than a configurable count of paths, default 200) are treated as `full-gate`
  (reason `too many changes`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A tracked, reviewed path map MUST exist as a machine-readable table under cmake/ with one row per path
  pattern: the pattern, the selector (`test:<name pattern>`, `label:<label pattern>` or `full`) and a note. It is a
  build input file only; it is not a document and is never read by a docs check.
- **FR-002**: A `test-select` subcommand of the repository check program MUST compute the selection from (a) the list
  of changed paths, (b) the map and (c) the test runner's JSON listing of the configured build, start no process, and
  write a selection record: verdict (`selected`, `full-gate`, `no-changes`), each changed path with the rows and
  declared inputs that matched it, each selected test with its reasons, and each full-gate reason.
- **FR-003**: A changed path MUST select every test whose map row matches it and every test whose declared inputs
  (command arguments, environment values, working directory) name that path or a folder strictly below the source root
  that holds it; values outside the source tree, in the build tree or equal to the source root are ignored.
- **FR-004**: The verdict MUST be `full-gate` when any changed path matches no map row and no declared input, matches
  a `full` row, matches a row whose selector matches no registered test, or when the change count exceeds the limit.
- **FR-005**: A selection script MUST, on every invocation: compute the changed paths fresh from the repository
  (committed since the base, staged, unstaged, untracked; renames give both paths, deletes the old path), write a
  fresh test listing of the build, delete any earlier selection record before writing the new one, run `test-select`,
  and then run either the selected tests plus the smoke set (verdict `selected`) or the full gate tier (`full-gate`).
  It MUST refuse (non-zero exit, nothing run) when the changed paths or the listing cannot be computed.
- **FR-006**: The selection script MUST record the per-case results of the run it started and hand them to the
  verifier (FR-007); it MUST NOT read results, selections or verdicts of any earlier run.
- **FR-007**: A `test-select --verify` mode MUST read a selection record and the per-case results file and print one
  line per selected case (`pass`, `fail`, `not-run`), list cases present only in the results as `extra`, and print an
  aggregate `pass`, `fail` or `incomplete`; exit 0 only for `pass`.
- **FR-008**: The full-gate fallback MUST run the MG-1014 gate tier (label `tier_gate`), which equals the full default
  run; the selection never changes tier labels, test registrations or the batch gate.
- **FR-009**: The selection MUST NOT need a test preset: the script takes the build folder and configuration, and
  CMakePresets.json (shared file S4) is not changed by this feature; the MG-1014 presets stay as they are.
- **FR-010**: Planted self-test cases MUST cover the map rules, the declared-input rule, every full-gate reason, the
  refusals and every verifier status; a planted end-to-end check MUST run the script on a planted git repository and
  a planted test project (no compiler needed) for AC01 (leaf and mutant vs full run), AC02 (unknown resource), AC03
  (rename, delete, stale record, omitted dependency) and AC04 (batch statuses), and print `SKIPPED:` (never a pass)
  when git is not available.
- **FR-011**: The selection never reads docs as a build or test step and never reads the frozen bin-root, out/ or the
  holdout; the planted checks write only under their work folder.

### Key Entities

- **Path map row**: pattern (`*` within a path part, `**` across parts), selector kind and value, note.
- **Changed path**: repository-relative path plus change kind (added, modified, deleted, renamed-from, renamed-to,
  untracked).
- **Selection record**: verdict, reasons, per-path matches, selected tests with reasons; rewritten every run.
- **Case result**: test name and status from the run's results file.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the planted leaf mutant, the set of tests failing in the full run is a subset of the selected set
  (AC01), and the selected set is smaller than the full set.
- **SC-002**: 100% of planted unknown, mapped-full, stale-row, too-many and omitted-dependency changes give
  `full-gate`, and their executed list equals the full gate list (AC02, AC03).
- **SC-003**: 0 planted cases where a skipped, missing or failed selected case yields an aggregate `pass` (AC04).
- **SC-004**: 0 reads of any earlier selection record or result in a run (planted stale record has no effect).
- **SC-005**: The real repository's map loads without error and every non-`full` row matches at least one registered
  test of the agent Release build (checked by the self-test against the real listing when given).

## Assumptions

- The test runner's JSON listing (MG-1005 reader) and per-case JUnit results file are available in the CMake version
  in use (4.x).
- git is on PATH for the selection script and its planted check; without it the planted check is skipped, never
  passed.
- The real map starts small and conservative: leaf rows for clearly isolated areas, `full` for shared code and build
  files; any path it leaves out runs the full gate, so a small map is safe.
- MG-1004 (disposition table) is not on this branch's base; the selection does not depend on it (divergence note).
