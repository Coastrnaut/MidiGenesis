# Feature Specification: MG-161 MGL CLI

**Feature Branch**: `worktree-agent-a9d2d4b6b5aacb7bc` (spec directory `161-mg-161-mgl-cli`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-161 MGL CLI: Add compile, format, validate, inspect and patch commands using shared library. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Headless native tests and invalid exit codes. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers (offline, local files only).

- Q: What is the exact command surface? → A:
  `mgl validate PLAN` · `mgl format PLAN [--json] [--out FILE] [--check]` ·
  `mgl compile PLAN --out FILE.mid [--seed N] [--project FILE.mgproj] [--base FILE.mgproj] [--source-map FILE.json]` ·
  `mgl inspect PLAN [--base FILE.mgproj]` (MG-160 preview as JSON on stdout) · `mgl revision PLAN PROJECT.mgproj` ·
  `mgl patch PLAN PROJECT.mgproj PATCH.json (--dry-run | --out-plan FILE --out-project FILE.mgproj)` ·
  `mgl decompile FILE.mid|FILE.mgproj [--out FILE] [--json]`. PLAN is MGL text or JSON (JSON is migrated, MG-156). Seeds are
  decimal integers 0..2^64-1 (default 1); anything else is a usage error (2).
- Q: Which exit code applies to which failure? → A: 2 usage (unknown subcommand, missing/extra positional arguments,
  missing required option, bad seed, both or neither of --dry-run/--out-*); 3 I/O (missing/unreadable input over 16 MiB,
  unwritable output); 4 parse (MGL lexical/syntax/schema/migration errors, invalid patch JSON schema, malformed MIDI or
  project); 5 validation and refusal (semantic/time/harmony/motif/arrangement/patch-directive errors, compile lock refusals,
  `mgl.tx.*` refusals including stale revisions, `mgl.preview.too_large`, non-canonical file in `--check` mode); 6 generation
  or export failure (`mgl.compile.engine_failed`, `mgl.compile.invalid_score`, `mgl.compile.too_large`, unformattable
  output). Classification is by diagnostic code prefix.
- Q: How are diagnostics and results printed? → A: Diagnostics on stderr, one per line, `<file>: <formatDiagnostic>`
  (text location or JSON path). Results on stdout: `validate` prints `ok <file> warnings=N notes=N`; `compile` prints
  `wrote <file> tracks=N notes=N bars=N seed=N`; `inspect` and `patch` print JSON (`dump(2)`); `revision` prints the revision only.
- Q: How are outputs written? → A: Atomically (temporary file + rename, existing helpers). `format --out` and `decompile
  --out` write canonical text (or JSON with `--json`); `patch` writes the new plan as canonical text unless the output path ends in
  `.json`. A refused patch or a dry run writes nothing; inputs are never overwritten unless the same path is given as output.
- Q: How are headless tests and exit codes demonstrated? → A: CTest `cli.mgl_*` tests run the real executable. Exact exit codes
  and output patterns are checked by a CMake script (`tests/cli/mgl_expect.cmake`) that runs a command and compares its exit code
  and a regular expression; the patch flow (compile → revision → write patch → dry run → apply → stale re-apply → files
  unchanged) runs in `tests/cli/mgl_patch_flow.cmake`; determinism compares two compiles with `cmake -E compare_files`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Validate and format plans from the command line (Priority: P1)

A composer, a script or an assistant checks an MGL plan file without the studio: `validate` reports every diagnostic with
file, line and column; `format` prints the canonical text or JSON (or checks that a file already is canonical).

**Why this priority**: The cheapest, most frequent use; basis of automation.

**Independent Test**: Run the commands on valid, invalid and non-canonical fixture files and check output and exit codes.

**Acceptance Scenarios**:

1. **Given** a valid plan, **When** validated, **Then** exit code 0 and a summary line.
2. **Given** a plan with a syntax error, **Then** exit code 4 and a located diagnostic; with a semantic error, exit code 5.
3. **Given** a canonical file, **When** format is run in check mode, **Then** exit 0; a non-canonical file gives exit 5.

---

### User Story 2 - Compile and inspect (Priority: P1)

The user compiles a plan to a MIDI file (and optionally a project file and a source map) with a seed, and inspects a plan
(resource estimate, planned changes, diagnostics) without generating anything.

**Why this priority**: Turns plans into music headlessly; inspection uses the preview (MG-160).

**Independent Test**: Compile twice with the same seed and compare the files byte for byte; inspect and check the JSON
report.

---

### User Story 3 - Patch a project transactionally (Priority: P1)

The user prints a project's revision, applies a patch file (MG-159) to a project (plan + composition), or dry-runs it; stale or
lock-conflicting patches are refused with a non-zero exit code and nothing is written.

**Why this priority**: Named in scope; the transactional guarantees must hold at the command line too.

**Independent Test**: Scripted flow: compile → revision → write patch → dry run → apply → apply again (stale, refused).

---

### User Story 4 - Decompile (Priority: P2)

The user turns a MIDI file or project into an editable plan (MG-158) and sees the loss report.

**Why this priority**: Completes the round trip at the command line.

### Edge Cases

- Missing files, unreadable files, oversized input, unknown subcommands, missing required options, non-numeric seeds.
- Output paths that cannot be written.
- Patch files with schema errors; patches whose plan and project do not belong together.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `midigenesis mgl validate|format|compile|inspect|revision|patch|decompile` subcommands MUST exist and use only the shared core library (no Qt, no network).
- **FR-002**: Exit codes MUST be: 0 success, 2 usage, 3 I/O, 4 parse (MGL syntax, JSON, MIDI), 5 validation/refusal (semantic errors, lock or revision refusals, non-canonical in check mode), 6 generation or export failure.
- **FR-003**: Diagnostics MUST be printed one per line with the file name and the location or path.
- **FR-004**: `compile` MUST be deterministic for a given seed (byte-identical MIDI and project files).
- **FR-005**: `patch` MUST never write output when the transaction is refused, and MUST support a dry run that writes nothing.
- **FR-006**: Outputs MUST be written atomically; inputs are never modified unless explicitly named as outputs.
- **FR-007**: Headless native tests MUST cover every subcommand and every non-zero exit code.
- **FR-008**: Existing CLI commands, tests and gates MUST remain unchanged.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every subcommand has at least one passing headless test; every exit code 2..6 is produced by at least one test.
- **SC-002**: Two compiles with the same seed produce identical files.
- **SC-003**: Refused and dry-run patches leave all files unchanged.
- **SC-004**: All historical tests remain green in Debug, Release and core-only builds; the CLI still links the core only.

## Assumptions

- Builds on MG-156..MG-160 library functions; MIDI files through the existing writer/reader.
- Non-goals: interactive editing, network or model providers, audio rendering of plans (existing `render` covers projects).
