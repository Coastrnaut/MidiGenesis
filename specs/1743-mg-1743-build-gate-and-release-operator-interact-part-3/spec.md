# Feature Specification: Registered run start from a freeze record outside the root (MG-1743)

**Feature Branch**: `feat/g-build-release` (group branch; spec folder `specs/1743-mg-1743-build-gate-and-release-operator-interact-part-3`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-1743, source CAP-0272 AC-3 (AC-4 merged into it; actor operator, artifact build, gate and release):
"For future freezes only: the runner reads the evidence-build record from a stated path outside the root, resolves
bin_root from the record, starts at the freeze head without a second worktree and leaves the root clean. Tests use dev
fixtures and a planted record. The 3190b5597 runs of record and their records stay as recorded. Test
backlog.cap_0272.ac03_run_from_freeze_record [fail: Reading the record writes to the root.]"

## Context

Today the registered runner (`mg_evidence run` and its shared preflight `mg_evidence run-preflight`) reads the
evidence-build record only from a fixed file inside the checkout
(`docs/lab/engineering/rounds/round6/evidence-build.json`), and the operator must also type `--bin-root` by hand. A
record written after the freeze commit cannot sit in the frozen checkout without making it differ from the freeze
commit, which is why the MG-769 freeze used a separate worktree. For future freezes the operator wants to start a
registered run from the frozen checkout itself, naming a record kept outside it.

## Clarifications

### Session 2026-12-20

- Q: Which commands does the acceptance test exercise? → A: The preflight (`run-preflight`) for every case, plus one
  `mg_evidence run` case (record inside the root, refused before anything is written) to prove the option is wired into
  the run command; a full `run` of an entry is not part of the test.
- Q: In what order are the record checks applied? → A: Usage (both record options) first, then inside-root, then
  readability and fields, then `--bin-root` agreement, then the freeze head, then the existing registered checks.
- Q: How does the report show where the binaries folder came from? → A: The `evidence_build` step's detail names the
  record path and the resolved binaries folder ("record <path>, bin_root <folder>").

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Start a registered run from a record kept outside the checkout (Priority: P1)

An operator has a checkout at the freeze commit and an evidence-build record stored outside that checkout. They start
the registered-run preflight (and the run) naming only the entry, the record and the revision; the binaries folder is
taken from the record, no second worktree is made, and the checkout is left exactly as it was.

**Why this priority**: It is the whole capability; without it a future freeze still needs a second worktree or a
record committed after the freeze.

**Independent Test**: On a planted checkout with a planted record outside it and stand-in binaries, run the preflight
naming the record and no binaries folder; it passes in registered mode, the worktree list is unchanged and the
checkout's status (ignored files included) is unchanged.

**Acceptance Scenarios**:

1. **Given** a planted checkout at commit H, a record outside it naming source commit H and the planted binaries
   folder, **When** the operator runs the preflight with `--evidence-record <record>` and `--revision H` and no
   `--bin-root`, **Then** it passes in registered mode and reports the binaries folder taken from the record.
2. **Given** the same setup, **When** the preflight finishes, **Then** `git worktree list` shows one worktree and
   `git status --porcelain --ignored --untracked-files=all` prints the same as before the run.
3. **Given** the same setup and `--bin-root` naming the record's folder, **When** the preflight runs, **Then** it
   passes; **Given** `--bin-root` naming a different folder, **Then** it is refused as `wrong_build`.

### User Story 2 - Refuse a record that does not fit the rule (Priority: P1)

**Why this priority**: A record inside the root, an unreadable record or a checkout not at the freeze head must never
start a registered run.

**Independent Test**: Planted cases, one per refusal, each expecting the stated exit and code.

**Acceptance Scenarios**:

1. **Given** a record path inside the checkout, **When** the preflight runs, **Then** it is refused with
   `evidence_record_inside_root` and writes nothing.
2. **Given** a record that is missing, not a JSON object, or has no `bin_root` or no `source_commit`, **When** the
   preflight runs, **Then** it is refused with `wrong_build`.
3. **Given** the checkout's HEAD is not the record's source commit (a later commit, even a docs-only one), **When**
   the preflight runs, **Then** it is refused with `not_freeze_head`.
4. **Given** `--evidence-record` together with `--cleanroom-record`, **When** the preflight runs, **Then** it is
   refused as a usage error (exit 2).

### Edge Cases

- A relative `bin_root` in an outside record is resolved against the record's own folder (an in-root record keeps
  resolving against the root).
- The in-root record file may be absent or different; with `--evidence-record` it is never read.
- A dry or mock run with `--evidence-record` stays not registered, as today.
- The record path is compared with the root after resolving both (case-insensitive on Windows, same as existing path
  comparisons), so `root/../root/x.json` counts as inside.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence run-preflight` and `mg_evidence run` MUST accept `--evidence-record FILE`; when given, the
  evidence-build record is read from FILE and the in-root record is not read.
- **FR-002**: FILE MUST lie outside the root; otherwise the command refuses with code `evidence_record_inside_root`
  (exit 7) before reading anything.
- **FR-003**: When `--bin-root` is not given, the binaries folder MUST be the record's `bin_root` (relative values
  resolved against FILE's folder); when given, it MUST equal that folder, else `wrong_build`.
- **FR-004**: The root's HEAD MUST equal the record's `source_commit` exactly; otherwise refuse with
  `not_freeze_head` (exit 7).
- **FR-005**: A record that is unreadable, not a JSON object, or lacks a non-empty `bin_root` or `source_commit`
  MUST be refused with `wrong_build`.
- **FR-006**: `--evidence-record` with `--cleanroom-record` MUST be a usage error (exit 2).
- **FR-007**: Reading the record and running the preflight MUST create no worktree and write nothing under the root
  (no tracked, untracked or ignored change).
- **FR-008**: Without `--evidence-record`, behaviour is unchanged (the in-root record form and the 3190b5597 runs of
  record and their records are untouched).
- **FR-010**: Checks MUST run in the order: usage, inside-root, readability and fields, `--bin-root` agreement, freeze
  head, then the existing registered checks; the passing `evidence_build` step detail MUST name the record path and the
  resolved binaries folder.
- **FR-009**: The acceptance test `backlog.cap_0272.ac03_run_from_freeze_record` runs the planted cases using the
  stand-in CLI only; no provider, paid or live run is started.

### Key Entities

- **Evidence-build record**: the existing `midigenesis.r6.evidence_build.v1` JSON (fields used here: `bin_root`,
  `source_commit`); unchanged schema.
- **Freeze head**: the root's HEAD commit, which must equal the record's `source_commit`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted pass case starts in registered mode with no `--bin-root` typed, in 1 of 1 runs.
- **SC-002**: After every planted case, the root shows 0 status lines (ignored included) and 1 worktree.
- **SC-003**: Each of the 6 refusal cases (inside root, missing, no bin_root, not freeze head, bin-root differs,
  both records) returns its stated exit and code.
- **SC-004**: The existing run-preflight self-test passes unchanged.

## Assumptions

- Scope is the preflight and the `run` command's option parsing; `run-all` and the run's output location are out of
  scope (an operator passes `--out` outside the root as today).
- "Starts at the freeze head" means HEAD equals the record's source commit exactly; the docs-only-descendant tolerance
  of `--revision` does not apply to this form.
- The source CAP has no owner HOLD in docs/lab/engineering/backlog.md.
- Tests use the existing planted repository and stand-in binaries of the run-preflight self-test.
- Path comparison reuses the existing portable path-equality rule of the evidence tool (case-insensitive only where the
  file system is), so no platform-specific branch is added and Windows outputs stay byte-identical.
