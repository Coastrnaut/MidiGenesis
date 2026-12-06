# Feature Specification: Plan edit and MGL apply commands

**Feature Branch**: `feat/mg-690-branch-commands` (slot-2 group branch: MG-690, MG-686, MG-689, MG-670, MG-694)

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-686 (R6-066) Plan edit and MGL apply commands. Why: theme T15 (Scriptable studio CLI for experiments); informs paper reasons C01-R2, C02-R4, C05-R3 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: Behaviour: a written plan enters the workspace headless with parse and lint checks before any commit (C01-R2, C02-R4, C05-R3). Basis: Wilson et al. 2014, doi:10.1371/journal.pbio.1001745 (make incremental, checked changes). Acceptance scenarios: Applying an R6-004 song gives the same revision content hash as `midigenesis mgl compile` plus `midigenesis_ws import` of the result; an invalid MGL file exits 4 or 5 with located diagnostics and leaves the project unchanged; tests named here pass. Failure that must be detectable: An invalid plan changes the project, or CLI and compile-plus-import results differ. Any of these means not done."

## Clarifications

### Session 2026-12-05

- Q: Where does the command live? → A: `midigenesis_ws studio <group> <verb>`; logic in the Qt-free studio command library, persistent store injected by the `midigenesis_ws` studio host; `midigenesis` itself stays core-only. (FR-001.)
- Q: Dry run? → A: `--dry-run` runs the command against a copy of the song (in memory, or the R6-061 scratch copy of the project on the persistent host) and prints the proposed result and content hash; nothing is persisted and the exit code is the one the real run would give. (FR-010; US1 sc. 4.)
- Q: Locked regions? → A: A plan apply touching a locked unit is refused with exit 7 and the lock named. (FR-006; US1 sc. 7.)
- Q: Lint severity? → A: Errors refuse; warnings are returned and do not block, as in the studio. (FR-002; Edge Cases.)
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD. (FR-012.)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Apply a written MGL plan to a song workspace headless (Priority: P1)

An experiment runner (or a person or agent at the command line) holds an MGL plan file and a song workspace. They want
the plan to become the song's next version through the studio command family (`midigenesis_ws studio plan apply`,
JSON in and out), with the same parse, validation and lint checks the studio applies before any commit, and with the
same music that the stand-alone compiler would produce for the same plan and seed.

**Why this priority**: the plan experiments (C01-R2, C02-R4, C05-R3) feed written plans into workspaces; without a
checked, scriptable apply they cannot run headless.

**Independent Test**: for frozen R6-004 songs, apply each plan to a fresh workspace with a fixed seed, and separately
run `midigenesis mgl compile` with the same seed followed by `midigenesis_ws import` of the compiled project file;
compare the stored music.

**Acceptance Scenarios**:

1. **Given** a fresh workspace and an R6-004 song plan, **When** the runner calls `studio plan apply --mgl song.mgl
   --seed S --base-revision <head> --project DIR --json`, **Then** it exits 0, the branch has exactly one new version
   (kind mgl_compile) with the plan attached, and its music hash (the score content hash without the plan mirror) equals
   the score content hash of the version that `midigenesis mgl compile song.mgl --seed S --project out.mgproj` plus
   `midigenesis_ws import out.mgproj` stores.
2. **Given** a plan file with a syntax error, **When** the runner calls `studio plan apply`, **Then** it exits 4 with
   error code `studio.parse.mgl`, the envelope's `result.diagnostics` lists each error with code, severity, line and
   column, and the workspace files are byte-identical before and after.
3. **Given** a plan that parses but fails validation or has lint errors, **When** the runner calls `studio plan
   apply`, **Then** it exits 5 with error code `studio.validation.mgl`, located diagnostics (validation and lint
   findings with fix hints) are listed in `result`, and nothing is written.
4. **Given** a valid plan, **When** the runner calls `studio plan apply` with `--dry-run`, **Then** it exits 0, reports
   the version it would store (content hash) and the change by track and by section, and the workspace files are
   byte-identical before and after.
5. **Given** the head moved after the runner read it, **When** the runner applies with the old `--base-revision`,
   **Then** it exits 7 with `ws.service.stale` and nothing is written; **Given** no `--base-revision` and no
   `--dry-run`, **Then** it exits 2 with `studio.usage.base_revision` and nothing is written.
6. **Given** a song whose music did not come from its current plan (hand-edited after a compile, or notes without a
   plan), **When** the runner applies a plan without `--replace`, **Then** it exits 7 with `ws.plan.replace` and
   nothing is written; with `--replace` it applies.
7. **Given** a plan whose compile would change a locked unit of the song, **When** the runner applies it, **Then** it
   exits 7, the error names the lock, and nothing is written.

---

### User Story 2 - Lint a plan file and see what an apply would change (Priority: P2)

A runner wants to check a plan before applying it: `studio plan lint --mgl FILE` returns the parse, validation and
lint findings with locations and fix hints (no song needed), and `studio plan diff --mgl FILE` returns, without
writing, how the song would change by track and by section.

**Why this priority**: incremental, checked changes (Wilson et al. 2014) need the check and the preview before the
commit; apply already runs both, so these commands are the read-only halves.

**Independent Test**: lint the valid and the planted invalid plans; diff a valid plan against a fixture song and
compare with the dry-run apply.

**Acceptance Scenarios**:

1. **Given** a valid plan, **When** `studio plan lint --mgl FILE --json` runs, **Then** it exits 0 and `result` lists
   the warnings (possibly none) with `errors: 0`.
2. **Given** a plan with a syntax error (or a validation or lint error), **When** lint runs, **Then** it exits 4 (or 5)
   with `studio.parse.mgl` (or `studio.validation.mgl`) and the located diagnostics in `result`.
3. **Given** a fixture song and a valid plan, **When** `studio plan diff --mgl FILE --seed S` runs, **Then** it exits
   0, writes nothing, and its counts by track and by section equal those of the dry-run apply with the same seed.

---

### User Story 3 - Show the plan of a version (Priority: P3)

A runner wants the plan state of a version: `studio plan show [--revision ID]` returns the plan state (none,
attached, detached), the canonical plan text and, for a detached plan, the reason.

**Why this priority**: experiments record which plan produced a version; reading it back closes the loop.

**Independent Test**: after an apply, `plan show` returns state attached and the canonical text of the applied plan;
on a song without a plan it returns state none.

**Acceptance Scenarios**:

1. **Given** a version stored by `plan apply`, **When** `studio plan show` runs, **Then** it exits 0 with
   `plan_state: attached` and the canonical text of the applied plan.
2. **Given** a song imported from MIDI, **When** `studio plan show` runs, **Then** it exits 0 with `plan_state: none`
   and no plan text.
3. **Given** an unknown revision id, **When** `studio plan show --revision ID` runs, **Then** it exits 2.

### Edge Cases

- A plan file larger than 1 MiB: exit 2 (`studio.usage.mgl`), nothing read further.
- A missing or unreadable plan file: exit 3 (`studio.io.mgl`).
- A plan in MGL JSON form is accepted like the text form.
- A plan that declares locks is stored as the compiled version plus a lock change, as in the studio.
- Lint warnings never block an apply; they are returned as `warnings` in `result`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio command family MUST offer `plan show`, `plan lint`, `plan diff` and `plan apply`.
- **FR-002**: `plan apply`, `plan diff` and `plan lint` MUST read the plan from `--mgl FILE` (MGL text or MGL JSON,
  at most 1 MiB) and MUST parse, validate and lint it before anything else; any error refuses the command with exit 4
  (parse) or 5 (validation or lint error) following the MGL exit-code mapping, with every diagnostic located (line and
  column for text input, JSON path for JSON input) and carrying its fix hint where one exists.
- **FR-003**: `plan apply` MUST compile the plan with `--seed` (default 1) through the studio's single plan compile
  path and store the result as one atomic commit (two versions when the plan declares locks, as in the studio).
- **FR-004**: `plan apply` MUST require `--base-revision` (the head the runner reviewed) unless `--dry-run`; a moved
  head exits 7 (`ws.service.stale`).
- **FR-005**: `plan apply` MUST apply the studio's compile guard: when the song holds music that did not come from its
  current plan (its plan is detached after hand edits, or it has no plan but holds notes), the apply needs `--replace`; otherwise it exits 7 (`ws.plan.replace`).
- **FR-006**: A compile that would change a locked unit MUST be refused with exit 7 and the lock named.
- **FR-007**: `plan apply` (also as dry run) and `plan diff` MUST report the change by track (added, removed, modified,
  moved notes per track) and by section (the same counts per section), a note counting in the section that holds its start
  (its start before the change for a removed note) and notes outside every section under the label `(none)`, plus the version's content hash and music hash.
- **FR-008**: Applying a plan to a fresh workspace MUST store the same music (score content hash without the plan
  mirror) as `midigenesis mgl compile` with the same seed followed by `midigenesis_ws import` of the compiled project.
- **FR-009**: `plan show` MUST report plan state, canonical plan text and detach reason of the head or `--revision`.
- **FR-010**: Every command MUST honour `--dry-run` (nothing persisted; same exit code as the real run) and MUST be
  listed in the machine-readable catalog with parameter and output schemas, side effect and an example.
- **FR-011**: Errors MUST use only the existing exit-code table (0-10); no new exit code. The commands report no
  verdict (`result.outcome` is not used).
- **FR-012**: The commands MUST work offline only: no provider, no network, no spend; outputs contain no credentials
  and no directory paths (file names only).
- **FR-013**: Every refusal (usage, I/O, parse, validation, stale, replace, lock) MUST leave the workspace unchanged.

### Key Entities

- **Plan file**: MGL text or MGL JSON naming a song plan; identified in outputs by file name and sha256.
- **Diagnostic**: code, severity, line, column, JSON path, message, fix hint; from parse, validation or lint.
- **Change report**: counts of added/removed/modified/moved notes by track and by section, plus counts of track,
  chord, section and lock changes and a plain-text summary.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On 100% of the frozen R6-004 songs used by the test (at least 3, each with its recorded seed), the music
  hash of `plan apply` equals the score content hash of compile-plus-import.
- **SC-002**: 100% of the planted invalid plans (syntax error, validation error, lint error) exit 4 or 5 with at
  least one located diagnostic and leave the workspace files byte-identical.
- **SC-003**: 100% of the negative cases (stale base, missing base, replace without `--replace`, locked unit) exit
  with their documented code and write nothing.
- **SC-004**: The named tests `core.r6_studio_plan_apply` and `cli.r6_studio_plan` pass.

## Assumptions

- The R6-004 frozen song set (24 MGL songs under the fixture tree, seed family 20261203) is the source of fixture
  plans; tests use a subset to stay within their time limit.
- The compile guard's dry-run requirement is met by the command itself (an apply previews and commits in one call);
  the `--base-revision` binds the commit to the version the runner reviewed.
- Out of scope: editing a plan in place, MCP tools for these commands, provider calls.
