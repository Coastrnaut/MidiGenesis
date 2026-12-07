# Feature Specification: `studio analyze` reports the MG-086 composite scores

**Feature Branch**: `feat/mg-894-895-energy-composite` (spec directory `specs/895-mg-895-studio-analyze-reports-the-mg-086-composite`)

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-895 (engineering amendment followups1206b). `studio analyze` gains an opt-in `--composite` option (plus optional `--weights NAME`, as legacy) whose JSON carries a `composite` block computed by the same MG-086 functions, weights and profile choice as legacy `midigenesis analyze` (no second implementation), labelled as an explained estimate and not a judgement of quality; catalog, CLI reference and parity map name the option; outputs without the option byte-identical. Acceptance: on shared fixtures (never the 24 R6-004 songs, E03 output or out/r6-holdout) every composite value equals legacy `midigenesis analyze`; `cli.r6_studio_analyze_composite` passes. Lands before MG-769."

## Context

Experiment E59 (MG-815) needs a primary score on the studio route. The legacy command `midigenesis analyze FILE` prints the MG-086 composite: a weighted mean of the 39 baseline metrics under a weight profile (explicit `--weights`, else the profile of the preset recorded in the file, else the announced default profile), with its coverage (the share of positive weight that was scorable) and the profile's basis. `studio analyze` (MG-691) reports the registry metrics of a workspace revision but no composite, so the studio route has no primary score and experiments would have to mix the two command families.

## Clarifications

### Session 2026-12-06

- Q: Opt-in or always on? → A: Opt-in `--composite`; without it the output is byte-identical to before (the acceptance line and the MG-769 frozen-build rule).
- Q: Which profile is used? → A: The legacy rule, decided by one shared core function used by both commands: `--weights NAME` when given; else the profile of the preset recorded in the song (if it has one); else the announced default profile, with a note saying why. The block records the profile, where it came from (`explicit`, `project` or `default`) and the note.
- Q: What does the block contain? → A: `profile`, `score`, `coverage`, `basis`, `source`, `note` (present when the default was used, the same text legacy prints as `profileNote`), `excluded` (the metric ids that were unknown and left out, never scored as zero) and `interpretation` = "explained estimate, not a judgement of quality".
- Q: Unknown `--weights NAME`? → A: Refused as a usage error (exit 2, code `studio.usage.weights`, message listing that the profile is unknown), nothing printed as a score. Legacy keeps its own behaviour (it prints `compositeError`); the refusal is the studio family's rule for invalid options.
- Q: `--weights` without `--composite`? → A: Usage error (exit 2, `studio.usage.weights`): a weight profile without the composite would silently do nothing.
- Q: With `--seeds`? → A: The composite is of the addressed revision (the same song the report describes); `--seeds` keeps adding its seed block unchanged.
- Q: Which fixtures? → A: Existing CLI test fixtures and hand-built songs; never the 24 R6-004 songs, E03 output or out/r6-holdout.
- Q: Provider, network, cost? → A: None. Offline, read-only, 0 USD; no consent or credentials involved.
- Q: Which shared fixtures does the equality test use, and how do both commands read the same song? → A: Songs made in the test's work folder from existing inputs: (a) `midigenesis generate --preset <a preset with an authored weight profile> --seed 7 --project song.mgproj --out song.mid` (the project records the preset: source `project`); (b) the plan tests/fixtures/mgl/compile/reference.mgl compiled by `midigenesis mgl compile --project` (no preset: source `default`); (c) song (a) with an explicit `--weights` naming another authored profile (source `explicit`). Legacy reads the .mgproj file; the studio command reads the same file with `--input`. The byte-identity check pins the sha256 of the `report` of `studio analyze --json` and `studio analyze --all --json` on song (a), taken from the build before this feature (the revision identity in `source` differs on every run of an `--input` file, so it is excluded).
- Q: Which studio host runs the test? → A: Both studio hosts (`midigenesis_ws` and `midigenesis_studio_core`) must print the same composite block; the equality with legacy is checked on `midigenesis_ws`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The composite on the studio route (Priority: P1)

An experiment runner or agent runs `studio analyze --composite --json` on a song and gets the MG-086 composite, the same numbers the legacy command gives for the same song.

**Why this priority**: E59 needs a primary score on the studio route before the MG-769 freeze.

**Independent Test**: For each shared fixture, run `studio analyze --composite --json` and `midigenesis analyze` on the same song and compare (test `cli.r6_studio_analyze_composite`).

**Acceptance Scenarios**:

1. **Given** a song that records a preset with a weight profile, **When** `studio analyze --composite --json` runs, **Then** `composite.profile`, `score`, `coverage`, `basis` and `source` equal legacy `midigenesis analyze`'s `composite` fields for the same song, and `source` is `project`.
2. **Given** a song without a preset, **When** it runs, **Then** the default profile is used, `source` is `default`, and `composite.note` equals legacy `profileNote`.
3. **Given** `--weights NAME` with a known profile, **When** both commands run with it, **Then** the values are equal and `source` is `explicit`.
4. **Given** the composite block, **When** read, **Then** it says "explained estimate, not a judgement of quality" and lists the unknown metrics it left out.

---

### User Story 2 - Nothing changes without the option (Priority: P1)

A person or script that does not pass `--composite` sees exactly the output it saw before.

**Why this priority**: Pinned outputs and experiment scripts depend on the current bytes.

**Independent Test**: `studio analyze --json` (with and without `--all`) on a fixture is byte-identical to the output recorded before this feature (test `cli.r6_studio_analyze_composite`; the existing MG-691 tests pass unchanged).

**Acceptance Scenarios**:

1. **Given** a fixture song, **When** `studio analyze --json` runs without `--composite`, **Then** the output equals the output recorded before this feature byte for byte and has no `composite` key.
2. **Given** `--weights NAME` without `--composite`, **When** it runs, **Then** it exits 2 with `studio.usage.weights`.
3. **Given** `--composite --weights NOSUCH`, **When** it runs, **Then** it exits 2 with `studio.usage.weights` and prints no score.

---

### User Story 3 - Documented like every studio command (Priority: P2)

A reader of the command catalog, the CLI reference or the parity map finds the option and what it returns.

**Why this priority**: The catalog is the machine-readable contract agents use.

**Independent Test**: governance.r6_studio_catalog_docs, governance.r6_cli_parity and governance.r6_cli_reference_* pass with the option listed.

**Acceptance Scenarios**:

1. **Given** the command catalog, **When** `studio analyze` is read, **Then** it lists `composite` and `weights` among the parameters, the `composite` block in the output schema and an example with `--composite`.
2. **Given** the parity map row for `analyze`, **When** read, **Then** it names the shared composite path the CLI calls.

### Edge Cases

- A song where every weighted metric is unknown: score is the MG-086 result for no scorable weight (as legacy), coverage 0, every metric in `excluded`; never a silent zero presented as a quality.
- A preset recorded in the song that has no weight profile: default profile, `source` `default`, `note` names the preset (legacy text).
- `--mgl FILE` input (a plan outside any workspace): the composite of the realised plan, as for `--input`.
- `--seeds` with `--composite`: both blocks; the composite is of the addressed revision only.
- Floating-point equality: legacy and studio print the same double through the same JSON writer, so the comparison is exact.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio analyze` MUST accept an optional boolean `--composite`; with it the JSON MUST carry a `composite` object with `profile`, `score`, `coverage`, `basis`, `source`, `excluded`, `interpretation` ("explained estimate, not a judgement of quality") and, when the default profile was used, `note`.
- **FR-002**: The composite MUST be computed by the MG-086 scoring over the 39 baseline metrics with the profile chosen by one shared core rule that legacy `midigenesis analyze` also uses (explicit weights, else the song's preset profile, else the announced default); there is no second implementation.
- **FR-003**: For the same song (and the same `--weights` when given), `profile`, `score`, `coverage`, `basis` and `source` MUST equal legacy `midigenesis analyze`'s `composite` fields, and `note` MUST equal legacy `profileNote`.
- **FR-004**: `studio analyze` MUST accept an optional `--weights NAME` only together with `--composite`; otherwise, or for an unknown profile, it MUST exit 2 with `studio.usage.weights` and print no score.
- **FR-005**: Without `--composite`, `studio analyze` output MUST be byte-identical to the output before this feature; legacy `midigenesis analyze` output MUST stay byte-identical.
- **FR-006**: The studio command catalog (parameters, output schema, an example), docs/lab/reference/cli/command-catalog.md, the generated CLI reference and the parity map MUST name the option.
- **FR-007**: Tests and fixtures MUST NOT read, render or measure the 24 R6-004 songs, E03 output or out/r6-holdout.
- **FR-008**: The change MUST be offline and read-only; the core stays Qt-free.

### Key Entities

- **Composite block**: profile name, score (0..1 over known metrics), coverage (0..1 share of positive weight scored), basis (authored, derived or neutral), source (explicit, project, default), excluded metric ids, interpretation text, optional note.
- **Profile choice**: the shared rule turning (explicit weights, recorded preset) into (profile, source, note).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On every shared fixture (at least 3: a song with a preset profile, one without a preset, one with explicit weights), 5 of 5 composite fields equal the legacy command's.
- **SC-002**: Without the option, 0 bytes differ in the `report` of `studio analyze --json` and `studio analyze --all --json` against sha256 pins taken from the pre-feature build, no `composite` key appears, and `--composite` adds only the `composite` key (the report is equal with and without it). The revision identity in `source` is run-specific for `--input` files (a fresh temporary workspace each run), so it is not part of the byte comparison.
- **SC-003**: 2 of 2 refusal cases (`--weights` without `--composite`, unknown profile) exit 2 with `studio.usage.weights`.
- **SC-004**: The catalog, catalog page, CLI reference and parity checks pass with the option listed (0 failures).
- **SC-005**: `ctest --preset windows-msvc-release -R "^(cli\.r6_studio_analyze_composite)$"` passes.

## Assumptions

- MG-086's compositeScore and weight profiles are unchanged; this feature only exposes them on the studio route.
- MG-891 changes `studio analyze` on another branch (engine mode, seams); whichever merges second resolves the catalog and parity rows (amendment note).
- Dependencies: MG-691 (studio analyze), MG-732 (parity map), MG-086 (composite), MG-651/MG-652 (pins, goldens). MG-769 waits on this feature.
