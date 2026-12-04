# Feature Specification: Parameter integrity: density, energy and integer checks

**Feature Branch**: `feat/mg-653-parameter-integrity`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-653 (R6-015), preamble S1. Parameter integrity: density, energy and integer checks. Why: theme T7 (Plan-field realisation and seams); informs paper reasons C03-R2, C16-R1, C16-R3 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: Behaviour: every declared parameter value acts or is reported (C03-R2, C16). Acceptance scenarios: Fractional input yields a warning or error, never silent truncation; energy 0.1 and 0.4 differ; tests pass. Failure that must be detectable: Any parameter value is silently ignored. Any of these means not done."

## Context

MidiGenesis engines take numeric parameters (for example `density`, `energy`, `pulses`). Research inventory row C03-R2 and paper-code mismatch item 15 found two ways a declared value can be silently ignored:

1. **Drum energy dead zones.** The six catalogue drum engines (`drums_four_on_floor`, `drums_breakbeat`, `drums_half_time`, `drums_rock`, `drums_broken_beat`, `drums_ambient_pulse`) react to `energy` only through a few thresholds (above 0.5, 0.6, 0.8). Every value from 0 to 0.5 plays exactly the same pattern, and wide bands above 0.5 do too (for `drums_broken_beat` and `drums_ambient_pulse` everything above 0.5 is identical). A person asking for energy 0.1 and another asking for 0.4 get byte-identical drums.
2. **Fractional values where only whole numbers act.** The legacy command line `midigenesis preview ID --param K=V` reads any text that starts with a number (`2.5abc` is read as 2.5) and passes fractional values to engines that act on whole numbers only (`density`, integer parameters such as `pulses`), where they are rounded down without any message. Whole-number options (`--seed`, `--bars`, `--start-bar`) are also cut at the first non-digit (`--bars 2.5` plays 2 bars) without a message.

Experiment E03 (parameter response, experiments-r6.md) treats any remaining dead zone as a falsifier, so this feature must remove the dead zones, not only document them.

The MGL path already warns on fractional `density` (`mgl.sem.param_truncated`) and the MCP generator tools already refuse fractional integer parameters; this feature keeps both and closes the remaining gaps.

## Clarifications

### Session 2026-12-04

- Q: Error or warning? → A: Warning plus rounding, recorded in the manifest; `--strict` makes it an error.
- Q: Hash changes? → A: Versioned fixture hash changes for the energy fix.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every drum energy value acts (Priority: P1)

A person, agent or experiment runner sets the `energy` of a catalogue drum engine (directly, through MGL section ENERGY, or through the MCP drum tool) and gets audibly different material for different values: no band of values plays identical output.

**Why this priority**: The energy dead zone is the main silent-ignore defect named by C03-R2 and the E03 falsifier.

**Independent Test**: Sweep each of the six drum engines over the energy grid 0.0, 0.1, ..., 1.0 on one fixture song and compare outputs (test `core.r6_energy_response`).

**Acceptance Scenarios**:

1. **Given** any of the six drum engines on the catalogue fixture song with a fixed seed, **When** it is run with energy 0.1 and with energy 0.4, **Then** the two outputs differ (different note fingerprints).
2. **Given** any of the six drum engines, **When** it is run at every pair of adjacent levels of the grid 0.0, 0.1, ..., 1.0, **Then** every adjacent pair differs (no dead zone on the grid: 6 engines x 10 adjacent pairs = 60 distinct pairs).
3. **Given** any of the six drum engines, **When** energy rises across the grid, **Then** the total velocity of the output (sum over all hits) does not fall (energy is monotone in loudness; the mean can dip where a threshold adds soft hits) and both the total and the mean velocity are strictly higher at 1.0 than at 0.0.
4. **Given** any drum engine run at its default energy 0.7 with no other parameter, **When** its fingerprint is compared with the value pinned before this feature, **Then** it is unchanged (catalogue fixture hashes of the defaults stay).
5. **Given** a drum engine, **When** its catalogue entry is read, **Then** its version is 2 (the output for non-default energies changed: a versioned fixture change) and its `energy` description states the continuous velocity response together with the pattern thresholds.

---

### User Story 2 - Drum velocity is an explicit parameter (Priority: P2)

A person or agent sets the overall loudness of a catalogue drum engine independently of the pattern, through a `velocity` parameter.

**Why this priority**: Energy previously mixed pattern and loudness with no direct control of loudness; an explicit parameter makes the control declared rather than implied. Lower priority than the defect fixes.

**Independent Test**: Run each drum engine with `velocity` below, at and above its default (test `core.r6_energy_response`).

**Acceptance Scenarios**:

1. **Given** a drum engine, **When** it is run with `velocity` 0.5 and with 1.5, **Then** the outputs have the same onsets and keys and the mean velocity at 1.5 is higher than at 0.5.
2. **Given** a drum engine, **When** it is run with `velocity` at its default 1.0, **Then** the output equals the output without the parameter.
3. **Given** a value outside the declared range (for example 3.0), **When** the engine is run through the registry, **Then** it is refused with `registry.param_range` and nothing is generated.
4. **Given** the parameter discovery lab, **When** it samples drum parameters, **Then** it does not sample `velocity` or `energy_velocity` (both are opt-in parameters, so existing discovery outputs keep their meaning).
6. **Given** an MGL plan with a `drums_rock` track, **When** it is compiled with `PARAM energy = 0.1` and with `PARAM energy = 0.4`, **Then** the drum tracks differ; **When** it is compiled at section ENERGY 0.1 and 0.4 without a parameter, **Then** the drum tracks are identical (pinned threshold-only response), and **When** the track declares `PARAM energy_velocity = 1`, **Then** they differ.
5. **Given** a drum engine run with `energy_velocity` 0, **When** energy 0.1 and 0.4 are compared, **Then** they are identical (the threshold-only response), and the output at the default energy equals the pinned default; **Given** the full-song engine (`midigenesis generate`), **When** it runs a drum engine for a section, **Then** it sets `energy_velocity` 0 because it already scales every engine's velocities continuously by section energy, so its outputs (and the round-1 reference songs and committed benchmark cells built on it) keep their hashes.

---

### User Story 3 - Fractional and malformed CLI values are never silently truncated (Priority: P1)

A person or script running `midigenesis preview` (and `midigenesis generate` for `--seed` and `--tempo`) passes numeric values; values that are malformed are refused, and fractional values where only whole numbers act are rounded with a warning and recorded, or refused under `--strict`.

**Why this priority**: The second silent-ignore defect of C03-R2; the acceptance line "fractional input yields a warning or error, never silent truncation".

**Independent Test**: Run the CLI with fractional, malformed and strict inputs and check exit codes, warnings and the parameter record (test `cli.r6_param_integrity`).

**Acceptance Scenarios**:

1. **Given** `midigenesis preview contour_arch --param density=2.5`, **When** it runs, **Then** it exits 0, prints a warning with code `cli.param_rounded` naming `density`, 2.5 and the effective value 2 on standard error, and the parameter record lists density with requested 2.5, effective 2 and action `rounded`.
2. **Given** the same command with `--strict`, **When** it runs, **Then** it exits 5 with an error naming `cli.param_rounded` and `density`, and writes no MIDI file and no record.
3. **Given** `--param pulses=7.5` for `euclidean_melody` (an integer parameter), **When** it runs, **Then** it warns `cli.param_rounded` with effective value 7 and the output equals the output for `pulses=7`.
4. **Given** a malformed value such as `--param density=2.5abc`, `--param density=` or `--param density=nan`, **When** it runs, **Then** it exits 2 with an error naming the item, and nothing is generated.
5. **Given** `--bars 2.5` or `--start-bar 1.5` or `--seed 7.5` on preview, **When** it runs, **Then** it warns `cli.option_rounded` naming the option, the requested and effective values (2, 1, 7) and uses the effective value; with `--strict` it exits 5; a malformed value (`--bars 4x`) exits 2.
6. **Given** `midigenesis generate --seed 7.5 ...` or `--tempo 120abc`, **When** it runs, **Then** `--seed 7.5` warns `cli.option_rounded` (exit 5 under `--strict`), and `--tempo 120abc` exits 2.
7. **Given** a whole or real value that acts as given (for example `--param rest=0.25` or `--param density=3`), **When** it runs, **Then** no warning is printed and the record lists action `as_given`.
8. **Given** an MGL plan whose drum-free lead part declares `PARAM density = 2.5`, **When** it is checked with `midigenesis mgl validate`, **Then** the existing warning `mgl.sem.param_truncated` is still reported (FR-012; the MCP refusal of fractional integer parameters stays covered by the existing MCP suites).

---

### User Story 4 - Parameter values that have no effect are reported (Priority: P1)

A person or agent who sets a parameter on `midigenesis preview` learns when the value made no difference to the output compared with the engine's default.

**Why this priority**: The failure line "any parameter value is silently ignored" also covers engines whose output does not react to a given value; reporting it makes the ignore visible.

**Independent Test**: Run preview with a value that changes the output and with one that does not, and check the report (test `cli.r6_param_integrity`).

**Acceptance Scenarios**:

1. **Given** a parameter value different from the default whose output fingerprint equals the output at the default value (for example `--param gate=0.70001` on `arp_up`, where the gate is rounded to ticks), **When** preview runs, **Then** it prints a warning with code `cli.param_no_effect` naming the parameter, and the record lists action `no_effect`.
2. **Given** a parameter value that changes the output (for example `--param energy=0.1` on `drums_rock`), **When** preview runs, **Then** no `cli.param_no_effect` warning is printed for it.
3. **Given** a parameter set to exactly its default, **When** preview runs, **Then** the record lists action `default` and no warning is printed.
4. **Given** `--strict` and a no-effect value, **When** preview runs, **Then** it still exits 0 with the warning (the no-effect report is information, `--strict` covers rounding only).

---

### User Story 5 - The parameter record is written as a manifest (Priority: P2)

An experiment runner keeps, next to each preview output, a machine-readable record of every requested parameter and option value, its effective value and what happened to it.

**Why this priority**: Clarification Q1 requires the rounding to be recorded in the manifest; experiment runners need it for E03.

**Independent Test**: Run preview with `--manifest FILE.json` and parse the file (test `cli.r6_param_integrity`).

**Acceptance Scenarios**:

1. **Given** `midigenesis preview ID --param ... --manifest FILE.json`, **When** it runs, **Then** FILE.json holds schema `midigenesis.param_record` version 1 with the strategy id and version, seed, output fingerprint, `strict` flag, and one entry per requested parameter and per given numeric option with name, requested text, requested number, effective number, action (`as_given`, `default`, `rounded`, `no_effect`) and the warning code if any.
2. **Given** the same command run twice, **When** both manifests are compared, **Then** they are byte-identical (deterministic, no timestamps or paths).
3. **Given** a manifest path whose folder does not exist, **When** preview runs, **Then** it exits 3 (I/O).

### Edge Cases

- Energy exactly 0 and exactly 1: both valid; 0 is the softest output, 1 the loudest; velocities stay within 1..127.
- A velocity scale that would push a hit above 127 or below 1 is clamped to that range; clamping alone never makes two adjacent grid levels identical (the scenario test checks it).
- A fractional value that rounds below a parameter's minimum (for example `density=0.5`, minimum 1): refused with `registry.param_range` exit 5 as before (range check runs on the requested value).
- Repeated `--param` names (`density=2,density=3`): exit 2 naming the duplicate (no silent override).
- Unknown parameter names: refused with `registry.unknown_param` exit 5 (existing behaviour, kept).
- `--param` on a strategy without parameters: refused as unknown (existing behaviour).
- Values with exponent notation (`2e0`) are valid numbers; leading/trailing spaces are malformed.

## Terms

- **Dead zone**: two adjacent levels of a parameter grid whose outputs are byte-identical (same note fingerprint) on the same fixture song, seed and other parameters.
- **Energy grid**: the eleven energy levels 0.0, 0.1, ..., 1.0.
- **Acts on whole numbers only**: a parameter declared integer, or declared as rounded down by its engine (`density`).
- **Effective value**: the value the engine actually uses after rounding.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every catalogue drum engine MUST respond to `energy` over its whole range 0..1: on the grid 0.0, 0.1, ..., 1.0 on the catalogue fixture song, every two adjacent levels give different outputs, and energy 0.1 and 0.4 differ.
- **FR-002**: The drum energy response MUST be monotone in loudness: the total hit velocity (sum over all hits) is non-decreasing in energy on the grid, and the total and the mean hit velocity are strictly higher at 1.0 than at 0.0; the existing pattern thresholds (crash above 0.5, extra hits above 0.6 / 0.8) stay.
- **FR-003**: At the default energy 0.7 with default parameters the drum output MUST be unchanged (pinned catalogue fixture fingerprints stay); outputs at other energies change, and the six drum engines' catalogue version MUST be raised to 2 to mark the versioned fixture change.
- **FR-004**: The six drum engines MUST declare a `velocity` parameter (range 0.25..1.5, default 1.0, opt-in so the discovery lab does not sample it) that scales every hit velocity; default 1.0 leaves the output unchanged.
- **FR-004a**: The six drum engines MUST declare an opt-in whole-number switch `energy_velocity` (0 or 1, default 1). With 1 the energy velocity response of FR-001..FR-002 applies; with 0 only the pattern thresholds act. The full-song engine MUST set it to 0, because it already applies a continuous section-energy velocity mapping to every engine, so drum velocities are never scaled twice and its outputs keep their hashes.
- **FR-004b**: In MGL, a drum track's `PARAM energy` value MUST get the continuous response (it is a parameter value). A section `ENERGY` handed to a drum engine keeps the threshold-only response unless the track declares `PARAM energy_velocity = 1`, so every compiled plan pinned so far (MGL corpus, Round 2 preregistered comparative benchmark cells) keeps its hash; the default for section ENERGY is a recorded known issue whose change needs an owner decision because it alters registered benchmark results.
- **FR-005**: The drum engines' `energy` description MUST state the continuous velocity response and the pattern thresholds per style.
- **FR-006**: `midigenesis preview --param NAME=VALUE` MUST accept only a complete finite number per value; malformed, empty, non-finite or duplicate items MUST exit 2 naming the item.
- **FR-007**: When a preview parameter acts on whole numbers only (declared integer, or declared as rounded down like `density`) and the requested value is fractional, the CLI MUST round it down to the whole number the engine plays, print a warning with code `cli.param_rounded` (name, requested, effective) on standard error, and use and record the effective value; with `--strict` it MUST instead exit 5 with that code and write nothing.
- **FR-008**: Whole-number CLI options of `preview` (`--seed`, `--bars`, `--start-bar`) and `generate` (`--seed`) MUST follow the same rule with code `cli.option_rounded`; `--tempo` of `generate` MUST accept only a complete finite number (exit 2 otherwise).
- **FR-009**: For each parameter the person sets on preview whose effective value differs from its default, the CLI MUST compare the output fingerprint with the output at the default value and, when equal, print a warning with code `cli.param_no_effect` and record action `no_effect`; this is information and never changes the exit code, also under `--strict`.
- **FR-010**: `midigenesis preview ... --manifest FILE.json` MUST write the parameter record (schema `midigenesis.param_record`, version 1) described in User Story 5, deterministically; an unwritable path exits 3.
- **FR-011**: Exit codes MUST stay within the CLI's existing table (0 ok, 2 usage, 3 I/O, 5 validation, 6 generation); no new exit code is introduced; warnings never change a 0 exit outside `--strict` rounding.
- **FR-012**: The existing MGL warning `mgl.sem.param_truncated` and the MCP refusal of fractional integer parameters MUST keep working unchanged.
- **FR-013**: The engine changes MUST live in the Qt-free core; the `midigenesis` command still links only the Qt-free core; nothing contacts a provider or the network (0 USD); records hold no paths, credentials or personal data.

### Key Entities

- **Parameter record**: per preview run, the strategy id and version, seed, fingerprint, strict flag and the list of parameter/option entries. It is always printed on standard output as one `param NAME requested=R effective=E action=A` line per entry (when any parameter or numeric option is given) and is written as JSON only with `--manifest`.
- **Parameter entry**: name, kind (`param` or `option`), requested text and number, effective number, action (`as_given`, `default`, `rounded`, `no_effect`), warning code (empty when none).
- **Energy grid**: the eleven energy levels 0.0, 0.1, ..., 1.0 used to check the drum response.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 60 of 60 adjacent energy-grid pairs (6 drum engines x 10 pairs) give different outputs, and 6 of 6 engines differ between energy 0.1 and 0.4.
- **SC-002**: 6 of 6 drum engines keep their pinned default-energy fixture fingerprint.
- **SC-003**: 100% of fractional whole-number inputs in the CLI test (at least 6 cases across parameters and options) produce a warning and a recorded effective value, or exit 5 under `--strict`; 0 cases are truncated without a message.
- **SC-004**: 100% of malformed numeric inputs in the CLI test (at least 5 cases) exit 2.
- **SC-005**: The named tests `core.r6_energy_response` and `cli.r6_param_integrity` pass, and the full Release test suite passes with only the versioned fixture changes of FR-003.

## Assumptions

- Rounding means rounding down to the whole number the engine already plays (MGL does the same for `density`), so no previously accepted value changes its musical result; only a message and a record are added.
- The no-effect check compares with the output at the declared default value for the same seed, context and other parameters; it costs one extra engine run per non-default parameter and is limited to `preview`.
- The energy fix affects only the six catalogue drum engines (the only engines whose `energy` parameter had dead zones). The full-song engine already realises section energy continuously on every engine's velocities, so it keeps the threshold-only drum response (FR-004a); MGL `PARAM energy` values, MCP and direct catalogue runs get the continuous response; an MGL section `ENERGY` keeps the threshold-only response unless the track opts in (FR-004b).
- Paper text is not edited; consequences are reported to the lead.

## Out of Scope

- Changing the default realisation of MGL section `ENERGY` on drum tracks (it would change the Round 2 preregistered comparative benchmark cells and the MGL corpus pins; reported as a known issue for an owner decision).

- Studio CLI (`midigenesis_ws studio`) commands, Qt code, Debug builds, provider calls, paper edits and ledger writes.
- Changing `density` from round-down to another rounding rule; changing MGL or MCP parameter semantics.
