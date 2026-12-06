# Feature Specification: Boundary-aware melody engine

**Feature Branch**: `feat/mg-739-760-diag-boundary`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-760 (R6-200), preamble S1. Boundary-aware melody engine. Why: theme T7 (Plan-field realisation and seams); informs paper reasons C02-R3, C17-R3 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: the melody engine can respond to section boundaries without seeing the measures that judge it (C02-R3, C17-R3). Acceptance scenarios: Mode is opt-in and deterministic per seed; songs with the mode off keep their hashes; a governance check finds no call from src/generators to the seam metric or cadence classifier functions. Failure that must be detectable: The mode changes output when off, or the engine reads a held-out measure."

**Ledger scope**: The melody (lead) engine family uses the R6-013 position-in-form cue to place closing tones and longer final notes at section ends, as an opt-in, deterministic mode selected by `--engine-mode default|boundary-aware` on `studio reproduce` (R6-009) and `midigenesis mgl compile` (RP-169 U6; R6-201 adds the transition family to the same flag); it may not call the R6-014 seam metric functions or the cadence classifier (held-out measures for E17). Acceptance: `ctest --preset windows-msvc-release -R "^(core\.r6_boundary_melody|governance\.r6_boundary_engine_heldout|cli\.r6_engine_mode_flag)"` passes. Predecessors MG-673, MG-756, MG-670.

## Clarifications

### Session 2026-12-06

- Q: Is the boundary-aware mode on by default? → A: Opt-in until E17 reports (FR-001).
- Q: Does this feature cover one engine family only? → A: Yes; the transition family is a separate feature (MG-766) (Assumptions).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-010).
- Q: Can the seam metrics `seam.closing_tonic` and `seam.closing_long_note` show that this mode works? → A: No. The mode places a closing tone held to the section end by definition, so for the boundary-aware arm those two metrics are true by construction. Its tests and evidence never cite them as evidence of quality (FR-011; MG-756 red team finding M2, 2026-12-06).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Lead lines close at section ends (Priority: P1)

An experiment runner (or a person composing with MGL) compiles a song with the boundary-aware engine mode. In every section, the lead part's last note lands on a closing tone (a cadence target declared for that section end, otherwise the key's tonic) and is held to the end of the section, so the melody marks the boundary. With the default mode, nothing changes.

**Why this priority**: E17 compares current engines with boundary-aware ones; the comparison needs an engine that responds to the form position only through the plan's own cue.

**Independent Test**: `core.r6_boundary_melody`.

**Acceptance Scenarios**:

1. **Given** a song with several sections and a pitched lead ENGINE track, **When** it is compiled in boundary-aware mode, **Then** in every section the lead's last note has a closing-tone pitch class and ends at the section's last tick.
2. **Given** a section end with a declared cadence, **When** it is compiled in boundary-aware mode, **Then** the closing tone is one of that cadence's target pitch classes.
3. **Given** the same song and seed, **When** it is compiled twice in boundary-aware mode, **Then** the two outputs are byte-identical; **Given** two different seeds, **Then** both outputs still meet scenario 1.
4. **Given** any song (the R6-004 song set and the pinned fixtures), **When** it is compiled in default mode or with no mode given, **Then** its output is byte-identical to the output before this feature (pinned hashes unchanged).
5. **Given** a closing tone that does not fit in the lead's register, or a section where the lead plays no note (negative cases), **When** it is compiled in boundary-aware mode, **Then** the section is left unchanged and the compile succeeds (no failure, no new error code).
6. **Given** non-lead parts (bass, pads, drums), **When** the song is compiled in boundary-aware mode, **Then** those parts are byte-identical to the default-mode output.

---

### User Story 2 - The mode is a visible, opt-in flag (Priority: P1)

A person or agent selects the mode with `--engine-mode default|boundary-aware` on `midigenesis mgl compile` and on `midigenesis_ws studio reproduce`; the chosen mode is reported in the command's JSON output so a recorded result names how it was made.

**Why this priority**: an engine mode that cannot be named in the run record cannot be replayed or compared.

**Independent Test**: `cli.r6_engine_mode_flag`.

**Acceptance Scenarios**:

1. **Given** `midigenesis mgl compile` with `--engine-mode boundary-aware`, **When** it runs, **Then** it exits 0 and its output differs from the default-mode output for a song with a lead ENGINE track.
2. **Given** `--engine-mode default` or no flag, **When** it runs, **Then** the output is byte-identical to the output without the flag.
3. **Given** an unknown value such as `--engine-mode loud` (negative case), **When** either command runs, **Then** it exits with the usage code (2) and names the allowed values.
4. **Given** `studio reproduce --mgl FILE --seed S --engine-mode boundary-aware --json`, **When** it runs, **Then** the JSON reports `engine_mode: "boundary-aware"` and the SMF sha256 equals the one `mgl compile` produces for the same plan, seed and mode.

---

### User Story 3 - The engine never reads the measures that judge it (Priority: P1)

The lead verifying E17 needs proof that the boundary-aware engine does not consult the held-out seam metrics or the cadence classifiers that score it.

**Why this priority**: an engine tuned on its own judge makes E17 circular.

**Independent Test**: `governance.r6_boundary_engine_heldout`.

**Acceptance Scenarios**:

1. **Given** the generator sources, **When** the governance check scans them, **Then** no generator source includes the seam metric header or names a seam metric or cadence classifier function from the held-out list.
2. **Given** a planted generator source text that calls a held-out function (negative case, checked in memory or in a scratch copy), **When** the check scans it, **Then** it fails naming the file and the function.
3. **Given** the held-out list, **When** the check runs, **Then** every listed function still exists in the product headers (a renamed function cannot silently drop out of the check).

### Edge Cases

- A lead cell covers exactly one section (the cell end is the section end); a last note that stops early is held to the section end, never past it.
- A section whose lead part is a THEME (not an ENGINE) is left unchanged: the mode shapes ENGINE output only.
- Notes kept from a locked base composition are not engine output and are never shaped.
- A one-section song still closes its single section.
- Moving the last note must not create a duplicate note (same start and pitch) in the same part; if it would, the next-nearest closing pitch is used, else the note is left as it is.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST offer an engine mode with exactly two values, `default` and `boundary-aware`; `default` is used when no mode is given (opt-in until E17 reports).
- **FR-002**: In boundary-aware mode, for each pitched lead ENGINE cell, the last note starting in the cell MUST move to the nearest pitch inside the cell's register whose pitch class is a closing tone, and MUST be held to the end of the cell.
- **FR-003**: Closing tones are the target pitch classes of a cadence cue that ends at the cell's end when one exists, otherwise the key's tonic pitch class.
- **FR-004**: The mode MUST use only the plan's position-in-form cue (section index and count, declared cadence targets, cell span) and the key; it MUST NOT call any seam metric function or any cadence classifier (the held-out list in the plan).
- **FR-005**: Boundary-aware output MUST be deterministic for a given plan and seed and MUST draw no extra random numbers, so the other parts of the song are byte-identical to the default-mode output.
- **FR-006**: Default mode (and no flag) MUST leave every output byte-identical to the output before this feature.
- **FR-007**: `midigenesis mgl compile` and `midigenesis_ws studio reproduce` MUST accept `--engine-mode default|boundary-aware`; an unknown value exits 2 (usage) naming the allowed values; the reproduce JSON reports the mode used.
- **FR-008**: When a closing tone cannot be placed (no note, register too narrow, duplicate collision, locked note), the cell MUST be left unchanged; no new diagnostic code and no exit-code change.
- **FR-009**: A governance check MUST fail when a generator source names a held-out function or includes the seam metric header, and when a held-out function named in its list no longer exists.
- **FR-010**: The feature is offline only, with zero outbound connections and 0 USD; the generator code stays in the Qt-free core.
- **FR-011**: For the boundary-aware arm, `seam.closing_tonic` and `seam.closing_long_note` are true by construction (the mode's own rule). This feature's tests and evidence MUST NOT cite them as evidence of musical quality. The engine path (generators, compiler, `mgl compile`, `studio reproduce`) MUST NOT call the key estimator, the metric registry entry points or a `seam.` id filter. It uses the plan's declared key only (the held-out list in the plan; MG-756 red team findings M1 and M2).

### Key Entities

- **Engine mode**: `default` or `boundary-aware`; part of the compile request and of the reproduce report.
- **Closing tone set**: pitch classes from the cadence cue at the cell end, or the tonic.
- **Held-out list**: the seam metric, metric registry, key estimator and cadence classifier functions the engine path may not call.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted multi-section songs, 100% of sections with a lead note end on a closing tone held to the section end in boundary-aware mode (seeds 1-3).
- **SC-002**: 100% of pinned fixture hashes and R6-004 song hashes are unchanged in default mode.
- **SC-003**: Two runs with the same plan, seed and mode are byte-identical in 100% of cases.
- **SC-004**: The governance check reports 0 held-out references in the generator sources and catches 100% of planted references.
- **SC-005**: An unknown mode value is refused with the usage exit code in 100% of cases.

## Assumptions

- The R6-013 position-in-form cue (MG-673) is the only boundary information the engine sees; it is filled for every ENGINE cell by the compiler.
- "Lead" means parts with the lead role; other melodic roles stay unchanged in this feature (one family only; the transition family is MG-766).
- MG-756's seam metrics (the held-out measures) are on main before implementation; this spec only names them as forbidden calls.
