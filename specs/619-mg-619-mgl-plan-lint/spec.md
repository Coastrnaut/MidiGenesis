# Feature Specification: MGL plan lint

**Feature Branch**: `feat/mg-619-plan-lint` (spec dir `specs/619-mg-619-mgl-plan-lint`)

**Created**: 2026-12-02

**Status**: Draft

**Input**: User description: "MG-619 MGL plan lint: Add `mgl validate --lint` and an MCP lint tool checking role gate ranges and engine register minimums against REGISTERs, one sustained harmony part per band per section, theme length against loop length, bar sums and bar-line crossings, THEME strong beats against the plan's chords, duplicate names and the MIDI channel budget, each finding with a fix hint (research EP-24). Acceptance: Each lint rule has a positive and a negative fixture; every pilot P0 round-1 failure (role ranges, the 24-semitone minimum, KEYS-PAD band overlap) and the P1a cases (duplicate names, more than 15 melodic tracks without CHANNEL, melodic tracks without REGISTER as a warning) are flagged before compile; the final P0, songs2 and repaired corpus plans report nothing; lint never changes the plan."

## Context and evidence

- Research EP-24 (`docs/lab/engineering-plan.md`): half of pilot P0's failures were deterministic (role gate ranges,
  engine register minimums) and were found only after compiling (`docs/lab/ep-pilot/REPORT.md` section 2).
- Pilot P1a (`docs/lab/p1/RESULTS.md`, F-P1-2): two of four Qwen plans were refused after their single repair turn
  for duplicate names and for running out of MIDI channels; engine leads without REGISTER took the role's whole range.
- Lab songs round 2 (`docs/lab/songs2/NOTES.md`): the offline theme checker (bar sums, bar-line crossings,
  strong-beat chord tones) is cheap and is the check an AI should run before compiling.
- Predecessor MG-618 (gate failure reasons) is not built yet; this feature is built before it (divergence note in
  plan.md). The repaired corpus (MG-616) does not exist yet either.

## Clarifications

### Session 2026-12-02

Resolved autonomously (owner rule: routine reversible decisions use documented defaults).

- Q: How does lint relate to `mgl validate` output and exit codes? → A: `--lint` adds findings after the normal
  validation diagnostics; exit 0 when there are no errors (warnings allowed), the validation exit code when validation
  fails, and the validation exit code (5) when only lint errors exist. Without `--lint` nothing changes.
- Q: Which tracks count as "sustained harmony parts" for the band rule? → A: non-drum tracks whose role is PAD,
  STRINGS, CHORDS, PIANO, GUITAR or OTHER and whose engine, probed with the catalogue fixture input, keeps at least
  0.75 notes sounding on average (threshold measured on the P0 engines, research.md) (so that P0 round-1 KEYS/PAD and KEYS/STRINGS
  are flagged and the final P0 PAD/CHORDS `comp_ostinato` pair is not). THEME tracks are melodies, never harmony parts.
- Q: Does lint persist anything or touch the workspace? → A: No. Lint is a pure function of the plan text; it stores
  nothing, sends nothing and never edits the plan. The CLI and MCP tool only print/return the report.
- Q: What happens when the plan has semantic errors? → A: Structural rules (names, channels, ranges, registers, theme
  bar arithmetic) still run on the parsed plan; rules needing the timeline, harmony realization or arrangement
  (band, loop/section length, strong beats) run only when those stages succeed; the report lists skipped rules with
  the reason.
- Q: How are findings ordered and bounded? → A: By source line, then rule id, then subject; at most 100 findings plus
  one `lint.too_many_findings` entry; identical input gives identical output.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Lint a plan from the command line before compiling (Priority: P1)

A person or an agent writing an MGL plan runs `midigenesis mgl validate --lint PLAN` and receives, before any
compile, every deterministic problem the research pilots hit only after compiling: a REGISTER outside the role's
gate range, a REGISTER narrower than the engine needs, two sustained harmony parts in one band in one section, theme
lengths that do not fit the harmony loop, rhythms that do not fill whole bars or cross bar lines, strong-beat theme
notes off the plan's chords, duplicate names and an exhausted MIDI channel budget. Each finding names the rule, its
severity, the line and a concrete fix.

**Why this priority**: it removes a whole compile-measure-revise round per song (P0 needed up to 3 rounds; half of
the failures were these deterministic classes).

**Independent Test**: run the CLI on a fixture per rule and on the pilot round-1 plans; compare the findings.

**Acceptance Scenarios**:

1. **Given** the P0 round-1 plan of track 1 (BASS D1..E2, ARP C6..D7), **When** linted, **Then** both tracks get a
   role-range error naming the gate range and a fix hint with a register inside it.
2. **Given** the P0 round-1 plan of track 2 (KEYS `gv_ghost_variation` in B2..E4, KEYS and PAD both in B2..E4 in the
   same sections), **When** linted, **Then** an engine-register error says the engine needs at least 24 semitones and
   a band-overlap warning names KEYS, PAD and the shared sections.
3. **Given** a plan with duplicate section names, **When** linted, **Then** each duplicate is reported with the line
   of the first declaration and a rename hint.
4. **Given** a plan with 16 melodic tracks and no CHANNEL, **When** linted, **Then** the channel budget finding
   says at most 15 melodic tracks fit without CHANNEL and suggests merging tracks or sharing channels.
5. **Given** a melodic engine track without REGISTER, **When** linted, **Then** a warning (not an error) suggests a
   REGISTER.
6. **Given** the final P0 plans, the lab songs2 plans, **When** linted, **Then** no finding is reported.

---

### User Story 2 - Lint over MCP (Priority: P1)

An agent (Claude Code over MCP, or the in-app tool loop) calls one read-only `mgl.lint` tool with the plan text and
receives the same structured findings (rule id, severity, line, column, message, fix hint) as the CLI.

**Why this priority**: the MCP path is how agents author plans; the structured report later feeds the LLM repair
turn (MG-625).

**Independent Test**: call the tool through the registry with a fixture and compare to the CLI's findings.

**Acceptance Scenarios**:

1. **Given** the registry, **When** listing tools, **Then** `mgl.lint` is present, read-only, capability `mgl.read`,
   with a strict input schema (source only).
2. **Given** a failing fixture, **When** called, **Then** findings match the core lint result exactly.

---

### User Story 3 - Structured result for later repair turns (Priority: P2)

A developer (MG-625) calls the core lint function and gets an ordered, deterministic list of findings with rule id,
severity, line, message and fix hint, plus a JSON form, without Qt or network.

**Independent Test**: core-only unit test on the Qt-free build.

**Acceptance Scenarios**:

1. **Given** a parsed P0 round-1 plan, **When** the core lint runs twice on it, **Then** both reports hold identical
   findings in the same order (by line, rule, message).
2. **Given** that report, **When** it is converted to JSON, **Then** the JSON carries `ok`, `errors`, `warnings`,
   `rulesRun` (all 11 rules) and `rulesSkipped`, and every finding carries rule, severity, line, column, path, message,
   hint, track, section and theme.
3. **Given** any finding, **When** it is formatted as text, **Then** the line names its rule id and ends with the fix hint
   (`(fix: ...)`).
4. **Given** a plan with semantic errors (duplicate names), **When** linted, **Then** the structural findings are
   reported and the rules that need a valid plan are listed as skipped with a reason.
5. **Given** the Qt-free core build, **When** the core lint check runs, **Then** it passes without Qt or network.

### Edge Cases

- A plan that does not parse: lint reports the parse diagnostics and no lint findings (nothing to lint).
- A plan with semantic errors (for example duplicate names): structural rules still run on the parsed plan; rules
  that need a valid timeline, harmony or arrangement are skipped and the report says which were skipped.
- Unknown engine names: reported by validation; the engine-minimum rule skips them.
- Drum and percussion tracks: excluded from range, register, band and channel-budget rules (drums use channel 10).
- Themes in odd meters or several meters: bar arithmetic uses the meter in force at each section.
- Roman-numeral harmony and slash chords: strong-beat checks use the realized chord pitch classes.
- Very large plans: the report is bounded (at most 100 findings plus one overflow finding).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST provide a lint of an MGL plan that reads the plan and returns findings; it MUST never
  modify the plan (the canonical form before and after is identical).
- **FR-002**: Each finding MUST carry a stable rule id, a severity (error or warning), the source line and column
  (or JSON path), a message and a fix hint.
- **FR-003**: Rule `range.role_gate`: a REGISTER (and, for THEME tracks, the theme pitches) outside the range the
  hard gate checks for that track's role MUST be an error, naming the range and suggesting a register inside it. The
  range data MUST come from the same source the gate uses.
- **FR-004**: Rule `register.engine_minimum`: a REGISTER narrower than the track's engine (default or section
  override) accepts MUST be an error naming the minimum span, measured from the engine itself.
- **FR-005**: Rule `register.missing`: a melodic engine track without REGISTER MUST be a warning.
- **FR-006**: Rule `band.sustained_overlap`: two sustained harmony parts whose registers overlap by more than half
  the narrower register and that both play in the same section MUST be a warning naming both tracks and the sections.
- **FR-007**: Rule `theme.loop_length`: a THEME/PHRASE played by a track in a section whose harmony loop length is
  neither a multiple nor a divisor of the theme length (in bars) MUST be a warning.
- **FR-008**: Rule `theme.section_length`: a section whose length is not a whole number of theme cycles MUST be a
  warning (the theme is cut mid-cycle).
- **FR-009**: Rule `theme.bar_sum`: a THEME/PHRASE whose total length is not a whole number of bars MUST be a warning.
- **FR-010**: Rule `theme.barline_crossing`: a theme note that starts in one bar and sounds past the next bar line
  MUST be a warning (each theme note at most once).
- **FR-011**: Rule `theme.strong_beat_chord`: a theme note starting on a strong beat (beat 1; beat 3 in 4/4) whose
  pitch class is not in the plan chord sounding there MUST be a warning (deduplicated per theme note and chord).
- **FR-012**: Rule `names.duplicate`: duplicate section, harmony, theme/phrase or track names MUST be errors with
  the line of the first declaration and a rename hint.
- **FR-013**: Rule `channels.budget`: more melodic tracks without CHANNEL than free channels (15 when no CHANNEL is
  set) MUST be an error with a merge/share hint; this MUST agree with the arrangement's channel assignment.
- **FR-014**: `midigenesis mgl validate --lint PLAN` MUST print the usual validation output plus the lint findings
  (one line each with rule, severity, location, message, hint) and, with `--json`, a JSON report; the exit code is
  the validation code when validation fails, the validation class code (5) when only lint errors exist, and 0 when only warnings exist. Without `--lint` validate is
  unchanged.
- **FR-015**: The MCP registry MUST offer exactly one new strict read-only tool `mgl.lint` (input: MGL text or
  canonical JSON; output: ok flag and findings), reading no files and changing nothing.
- **FR-016**: Lint logic MUST live in the Qt-free core and run without network or file access.
- **FR-017**: Every rule MUST have a positive fixture (flagged) and a negative fixture (not flagged).

### Key Entities

- **Lint finding**: rule id, severity, line, column, path, message, fix hint, track/section/theme subject names.
- **Lint report**: ordered findings, the list of rules run and skipped (with reason), and an ok flag (no errors).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the P0 round-1 deterministic failures (2 role-range failures, 1 engine-minimum failure, 2
  band overlaps) are flagged by lint on plans reconstructed from the revision log, without compiling.
- **SC-002**: 100% of the P1a deterministic refusal classes (duplicate names, channel budget) and the missing-REGISTER
  warning are flagged on fixtures.
- **SC-003**: 0 findings on the 4 final P0 plans and the 8 songs2 plans.
- **SC-004**: 11 rules x 2 fixtures (positive and negative) all pass.
- **SC-005**: The plan is byte-identical in canonical form before and after lint in every test.
- **SC-006**: Linting a pilot-size plan takes under 1 second on the development machine.

## Assumptions

- The gate range is the role's default instrument range as the hard gate checks it today; MG-618 will make the gate
  honour PROGRAM, and lint reads its range through the same function so it follows that change.
- "Sustained harmony part" is defined in Clarifications (role set plus probed engine hold time).
- The P0 round-1 plans are not in the repository; fixtures are reconstructed from the final plans and the revision
  log in `docs/lab/ep-pilot/REPORT.md` and marked as reconstructions.
- The repaired corpus (MG-616) does not exist yet: the current corpus is covered where findings are expected, and the
  "repaired corpus reports nothing" assertion is completed after MG-616.
- Non-goals: automatic fixing, compile-time changes, gate changes, LLM calls, the repair-turn wiring (MG-625).
