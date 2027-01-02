# Feature Specification: write-manifest never replaces a manifest without --overwrite

**Feature Branch**: `feat/mg-4780-4798-group` (ledger id MG-4782)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4782 (value 1): "`theory fixtures write-manifest` refuses to replace DIR/manifest.json without --overwrite
(studio_theory_fixtures.cpp:350)."

## Background (facts at 5403759da5)

- `studio theory fixtures write-manifest --definitions FILE --out DIR` writes the version 1 dev files under `DIR/dev/`
  and the manifest as `DIR/manifest.json`. A non-empty `DIR/dev/` already needs `--overwrite`
  (`src/cli/studio/studio_theory_fixtures.cpp:79-80`), but `DIR/manifest.json` is opened for replacing without any
  check (`:350-353`), so an existing manifest, possibly edited by hand, is lost.

## Clarifications

### Session 2026-12-25

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: Is a dry run refused when the manifest exists and `--overwrite` is missing? → A: Yes, the same refusal, so a dry run shows what a real run would do (AS3).
- Q: Is the manifest checked before or after the dev folder? → A: Both are checked before anything is written; when both would be refused, the message names the manifest.

### Session 2026-12-31

- Q: MG-4755, MG-5064 and MG-4760 are on main and refuse an existing manifest before the first write. What is left here? → A: The refusal also when the system can't tell whether the file is there (research 2026-12-25), the words of `--overwrite`, and a test of the refusal, which main didn't have.
- Q: Research AC-2: is the manifest written last and whole? → A: Yes, since MG-4760: `writeFiles` saves the dev files first and the manifest after them, each through a temporary file that takes its place (tests of MG-4760).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An existing manifest is kept unless I ask to replace it (Priority: P1)

A person runs `write-manifest` into a folder that already holds a `manifest.json`. Without `--overwrite` the command is
refused and nothing in the folder changes; with `--overwrite` the manifest is replaced as today.

**Why this priority**: the manifest names the fixtures' hashes; replacing it silently loses the person's file.

**Independent Test**: on synthetic definitions in a temporary folder, put a `manifest.json` with known bytes in the out
folder and run the command with and without `--overwrite`, and as a dry run.

**Acceptance Scenarios**:

1. **Given** `DIR/manifest.json` exists and `DIR/dev/` is missing or empty, **When** `write-manifest` runs without
   `--overwrite`, **Then** it is refused with `studio.output.exists`, the message names `manifest.json` and says nothing
   was changed, `DIR/manifest.json` keeps its bytes and no `DIR/dev/` file is written.
2. **Given** the same, **When** it runs with `--overwrite`, **Then** the dev files and the manifest are written as today
   (same bytes, same result JSON).
3. **Given** the same, **When** it runs as a dry run without `--overwrite`, **Then** it is refused the same way and
   nothing is written.
4. **Given** no `DIR/manifest.json`, **When** it runs without `--overwrite`, **Then** the result is unchanged from today.

### Edge Cases

- `DIR/manifest.json` is a folder or another kind of entry: refused the same way; the entry is unchanged.
- `DIR/dev/` is not empty and `manifest.json` exists: refused once, naming `manifest.json`.
- The system can't tell whether `DIR/manifest.json` exists: refused the same way.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Without `--overwrite`, `write-manifest` MUST refuse with `studio.output.exists` before writing any file
  when an entry named `manifest.json` exists in the out folder, or it can't be told whether it does; the message says nothing was changed.
- **FR-002**: With `--overwrite`, and when no manifest exists, the output and result MUST be unchanged from today.
- **FR-003**: The `--overwrite` option's description MUST say that it also allows replacing `manifest.json`.
- **FR-004**: A test on synthetic definitions covers FR-001 and FR-002, and a plant that removes the check turns it red.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of runs without `--overwrite` on a folder with a manifest, the manifest keeps its bytes and no dev
  file is written.
- **SC-002**: Runs with `--overwrite`, or into a folder without a manifest, give byte-identical files to today.

## Assumptions

- The refusal reuses the existing code `studio.output.exists` and main's sentence; only the option's help has new words.
- Other `theory fixtures` actions (generate, v2) already refuse a non-empty target and are unchanged.
