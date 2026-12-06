# Feature Specification: Warnings for implausible SMF values on import

**Feature Branch**: `feat/mg-740-886-replay-cli-fixes` (group branch, slot 8)

**Created**: 2026-12-06

**Status**: Draft

**Input**: MG-879 (engineering amendment followups1206; RP-178 F3-09, docs/lab/eng-support/bug-audit/area-3-midi-render.md,
left open by MG-835). Implausible Standard MIDI File values are accepted silently: a tempo of 1 microsecond per quarter
(60,000,000 BPM), a time signature with numerator 0 (imported as 1/1), a denominator exponent beyond 6 (imported as /64),
and a song of 139,811 bars that MGL and render later refuse with unrelated errors. Dependencies MG-835, MG-651, MG-652.

## Clarifications

### Session 2026-12-06

- Q: What exact text does each plausibility warning have on the command line? → A: One line per warning, the same in
  every surface after its prefix: `<code> at track <N> tick <T>: value <V>; <message>` (`at end tick <T>` for
  `import.too_long`, which has no track); `midigenesis validate` prints it after `warning `, `midigenesis_ws import` and
  the studio command family after `warning: `; `--json` outputs carry the same string in `warnings`.
- Q: How is the song length measured for `import.too_long`? → A: In bars of the imported song: the number of bars from the
  start to the last event tick with the imported meters (a last tick exactly on a bar line ends the bar before it, so a
  file of exactly 1024 bars whose End Of Track sits on the next bar line counts 1024); more than 1024 warns once.
- Q: Do the existing aggregated import warning lines (`<code> xN`) change? → A: No; the four new codes are listed one per
  value instead of being aggregated, every other code keeps its `xN` line (FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A damaged or odd MIDI file is imported with named warnings (Priority: P1)

A person imports a MIDI file into a workspace (`midigenesis_ws import`, a studio command with `--input`) or checks it
(`midigenesis validate`). The file has an absurd tempo, an invalid meter or is far longer than the product handles.

**Why this priority**: today the import says nothing and later steps fail with unrelated errors.

**Independent Test**: `cli.r6_smf_plausibility_warnings`.

**Acceptance Scenarios**:

1. **Given** a file with a tempo outside the plausible range, **When** it is imported or validated, **Then** exactly one
   warning `import.tempo_out_of_range` names its track, tick and value (microseconds per quarter and BPM).
2. **Given** a file with a time signature numerator of 0, **When** it is imported, **Then** exactly one warning
   `import.meter_zero_numerator` names its track, tick and value, and says what the import used instead (1).
3. **Given** a file with a denominator exponent above 6, **When** it is imported, **Then** exactly one warning
   `import.meter_denominator_out_of_range` names its track, tick and value and the denominator used (64).
4. **Given** a file longer than the bar limit, **When** it is imported, **Then** exactly one warning `import.too_long`
   names the last tick, the number of bars and the limit.
5. **Given** a plausible file, **When** it is imported, **Then** none of these four warnings appears.

---

### User Story 2 - The rules are fixed and documented (Priority: P2)

**Why this priority**: a warning is only useful when the user can see why a value was judged implausible.

**Independent Test**: `core.r6_smf_plausibility`.

**Acceptance Scenarios**:

1. **Given** values on both sides of each threshold, **When** the import diagnostics run, **Then** values at the limits
   give no warning and values beyond them give exactly one.
2. **Given** every MIDI file among the existing test fixtures, **When** they are imported, **Then** none raises one of the
   four warnings and the imported song is unchanged.

### Edge Cases

- A zero tempo keeps its existing warning `import.bad_tempo` (ignored) and is not also reported as out of range.
- A file with several implausible tempos gives one warning per tempo event (each has its own location).
- A meter with numerator 0 and a denominator exponent above 6 at once gives both warnings (two values).
- The import keeps the musical content exactly as today (no new clamping): the warnings describe, they do not change.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The Qt-free core import MUST report each implausible value as a named warning with code, track (1-based in
  text, absent for file-wide warnings), tick and value: `import.tempo_out_of_range`, `import.meter_zero_numerator`,
  `import.meter_denominator_out_of_range`, `import.too_long`.
- **FR-002**: Thresholds: a tempo is plausible from 10 to 1000 BPM inclusive (6,000,000 to 60,000 microseconds per
  quarter); a meter numerator is plausible from 1; a denominator exponent from 0 to 6 (denominator 1 to 64); a song is
  plausible up to 1024 bars inclusive (the MGL section limit). The thresholds and codes MUST be stated in
  docs/cli/README.md.
- **FR-003**: Import results MUST stay as today: no value is changed because of these checks.
- **FR-004**: The warnings MUST be shown, one line each with location and value in the form fixed in the Clarifications, by `midigenesis validate`,
  `midigenesis_ws import` (text and `--json` warnings) and the studio command family when it imports a MIDI input.
- **FR-005**: Plausible files MUST raise none of the four warnings; the other existing warning lines stay byte-identical.

### Key Entities

- **Plausibility warning**: code, track (or none), tick, value, message.

## Success Criteria *(mandatory)*

- **SC-001**: 4 planted files in tests/fixtures/r6/smf_plausibility/ (`tempo_1us.mid`, `meter_num0.mid`,
  `meter_den9.mid`, `too_long.mid`) give exactly 1 named warning each, with location and value, in the CLI outputs.
- **SC-002**: 0 plausibility warnings over every `.mid` file tracked in the repository outside
  tests/fixtures/r6/smf_plausibility/ (456 files on 2026-12-06).
- **SC-003**: Boundary values (10 and 1000 BPM, exponent 6, 1024 bars) give 0 warnings; one step beyond gives 1.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(core\.r6_smf_plausibility|cli\.r6_smf_plausibility_warnings)$"`
  reports 2 tests, all passing; the run log is kept under `.autonomy/evidence/MG-879/`.

## Assumptions

- The MCP server has no tool that imports a MIDI file (tools take project ids, never paths or MIDI bytes), so there is no
  MCP import result to extend; the warnings reach MCP clients wherever an import result is returned in the future through
  the same core diagnostics (lead decision, reversible; reported).
- The Qt studio has no MIDI file import; "the studio import notice" is the studio command family's import of a MIDI
  `--input` (it prints the import warnings).
- Tempo range 10..1000 BPM is wider than the 10..400 BPM F3-09 suggests, so fast but real music is not flagged; the
  bar limit uses the MGL section limit (1024 bars) named in F3-09.
- Offline only; no provider.
