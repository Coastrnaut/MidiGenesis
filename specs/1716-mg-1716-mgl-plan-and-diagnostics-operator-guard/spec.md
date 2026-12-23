# Feature Specification: MGL operator guards (MG-1716)

**Feature Branch**: `feat/r7-g047-mgl` (group branch; no feature branch)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1716, "MGL plan and diagnostics, operator: guard" (source CAP-0260; P-E-0049, P-E-0050, P-E-0052).
AC-1 refuse `mgl format` overwriting its source; AC-2 refuse a patch beyond the last section at validate; AC-3 refuse
a patch on an unknown track at validate and in MCP `mgl.validate`.

## Clarifications

### Session 2026-12-22

- Q: Which other spellings of the same file must the format refusal catch? → A: The test uses two: the plan's path
  with a `./` segment inserted and its absolute path; the file-system same-file check covers others (letter case on
  Windows, links).
- Q: Does `--check` or printing to standard output change? → A: No; only `--out` is guarded (they never write).
- Q: Which error text does the format refusal print? → A: `error: --out names the input file '<PLAN>'; format never
  overwrites the plan it reads`, matching the wording of the other `--out` refusals.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Formatting never destroys the plan it reads (Priority: P1)

An operator runs `midigenesis mgl format PLAN --out PLAN` by mistake (or names the same file another way, for example
`./PLAN` or a different letter case on Windows). The command refuses, exits 2 and leaves the plan byte-identical.
Today the canonical text replaces the source.

**Why this priority**: formatting drops comments; overwriting the source loses the author's text.

**Independent Test**: test `backlog.cap_0260.ac01_refuse_mgl_format_overwriting_source` copies a plan with a comment,
runs format with `--out` naming the same file (two spellings), and checks exit 2, the message, and that the file bytes
are unchanged; a planted run without the refusal must fail the check.

**Acceptance Scenarios**:

1. **Given** a plan file, **When** `mgl format PLAN --out PLAN` runs, **Then** it exits 2 with an error that `--out`
   names the input file, and PLAN is byte-identical.
2. **Given** the same plan, **When** `--out` names a new file, **Then** format writes it as today (exit 0).

---

### User Story 2 - Validate refuses a patch outside the song (Priority: P1)

A PATCH whose bars start after the last section's last bar is refused by `mgl validate` with exit 5.

**Independent Test**: test `backlog.cap_0260.ac02_refuse_patch_beyond_last_section` validates a 4-bar plan with
`PATCH TRACK LEAD BAR 9 {...}` and checks exit 5 with a stable code; a planted plan with the patch inside the song
validates with exit 0.

**Acceptance Scenarios**:

1. **Given** a plan of 4 bars, **When** it holds a PATCH at bar 9, **Then** `mgl validate` exits 5 naming the bar and
   the last bar of the song.

---

### User Story 3 - Validate refuses a patch on an unknown track (Priority: P1)

A PATCH naming a track the plan does not declare is refused by `mgl validate` with exit 5, and MCP `mgl.validate`
returns `ok: false` for the same plan.

**Independent Test**: test `backlog.cap_0260.ac03_refuse_patch_unknown_track_validate` validates a plan with
`PATCH TRACK NOSUCH BAR 1 {...}` through the CLI (exit 5, stable code naming NOSUCH) and the MCP tool (ok false, same
code).

**Acceptance Scenarios**:

1. **Given** a plan whose tracks do not include NOSUCH, **When** it holds `PATCH TRACK NOSUCH ...`, **Then** CLI
   validate exits 5 and MCP mgl.validate returns ok false, both with the same stable code.

### Edge Cases

- `--out` naming a file that does not exist yet is never the source (allowed).
- A patch that starts inside the song but runs past its end is outside this feature (AC-2 covers start bars after the
  last bar only).
- A plan with no tracks declared at all and a PATCH: refused as an unknown track.
- A plan with no sections: the song length follows the existing timeline rules; no new rule here.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mgl format` MUST refuse an `--out` that names the input file (same file by any spelling) with exit 2
  and an error naming the input, before writing anything; the input MUST stay byte-identical.
- **FR-002**: `mgl validate` MUST refuse a PATCH whose first bar is after the song's last bar with exit 5 and the new
  stable code `mgl.patch.beyond_song`; the message names the patch bars and the last bar. The song's length is the
  composition being patched: the compiled plan, or the `--base` project when one is given. Because the patch stage is
  shared, `mgl compile`, MCP mgl.validate and the studio check refuse the same plan with the same code.
- **FR-003**: `mgl validate` MUST refuse a PATCH on a track the plan does not declare with exit 5 and a stable code
  naming the track; MCP `mgl.validate` MUST return ok false with the same code.
- **FR-004**: Where FR-002 or FR-003 already hold in the current build, no product change is made and the named test
  proves the behaviour; where not, the refusal is added to the one shared plan check (CLI validate, MCP mgl.validate and
  the studio check), using an existing code where one fits and otherwise a new registered code.
- **FR-005**: Each of the three named tests MUST fail on its planted fault (the refusal skipped, or a plan that must
  pass).
- **FR-006**: Diagnostic codes are never renamed or reused; existing MGL files and the corpus stay byte-identical.

### Key Entities

- **Plan file**: the MGL source an operator formats or validates.
- **PATCH**: a bounded edit of one track over a bar range.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 bytes of the source change when format's output names the source (2 spellings tested).
- **SC-002**: Both invalid patches (beyond the song, unknown track) exit 5 at validate; the MCP tool reports ok false
  for the unknown track.
- **SC-003**: All three planted faults make their tests fail.

## Assumptions

- "Same file" is decided by the file system (existing same-file helper used by other `--out` refusals), so a different
  spelling of the same path is caught.
- Exit codes follow docs/mgl/README.md: 2 usage, 5 validation or refusal.
- The MCP check runs the stdio server binary offline, as other MCP CLI tests do.
