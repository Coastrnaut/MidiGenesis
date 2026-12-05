# Feature Specification: Adherence instrument in the studio CLI and MCP

**Feature Branch**: `feat/mg-668-adherence-instrument`

**Created**: 2026-12-05

**Status**: Draft

**Input**: MG-668 (R6-007), theme T2 (Research instruments in CLI and MCP); informs paper reasons C01-R3, C01-R4, C04-R2,
C17-R3 (inventory.md; moves no claim reason). Spec Kit prompts: docs/lab/round6/prompts.md#r6-007.

## Clarifications

### Session 2026-12-05

- Q: Which tolerances decide each field? → A: Tempo exact, metre exact, key by the notes-only realised estimate with
  confidence, length +/- one bar; documented per field in docs/lab/engineering/rounds/round6/contracts/adherence.md.
  Applied: "tempo exact" means equal within the 0.5 BPM rounding allowance of the shipped prompt-adherence rule (a MIDI
  file stores tempo in whole microseconds per quarter note, so a stated BPM need not survive a round trip bit for bit);
  any planted tempo change of 1 BPM or more fails. Declared plan key vs brief key is exact (both are declarations);
  the song's key is judged only by the notes-only realised estimate (FR-005).
- Q: Which key evidence is the default for the realised-key check? → A: KeyEvidence::NotesOnly for the realised-key
  check from the first release, so no later switch is needed; the NotesAndFinalChord value is printed beside it,
  labelled `shipped`. Key accuracy is measured later by the theory-checker block; it does not change this default.
- Q: Does this feature change promptAdherence or evaluateStructureAdherence? → A: No; both are already public mg_core
  API and stay unchanged; this feature adds wrappers only.
- Q: What does this feature add to the MCP tool budget? → A: Adds one read-only tool; still within the role subsets'
  20-tool limit. Applied (reconciled with the plan scope "adds no second MCP tool when the existing one can carry the
  new fields"): the one read-only tool is the existing `evaluate.adherence`, extended with an optional `plan`; the
  registered tool count does not change (SC-005).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Check a song against its plan and brief from the studio CLI (Priority: P1)

An experiment runner or agent has a brief (the checkable targets of a prose brief), the MGL plan written for it and a
realised song. They run `midigenesis_ws studio adherence --brief <json> --plan <mgl> --score <file> --json` and get one
`mg.studio.cli/1` envelope whose result lists, field by field, whether the plan meets the brief (tempo, metre, key,
length, sections) and whether the song meets the plan (tempo, metre, key, length, sections, chords), each with pass or
fail and a numeric margin, plus a realised-key check from the notes only, the shipped key estimate labelled `shipped`
beside it, and chord fit per track.

**Why this priority**: every Round 6 experiment that measures adherence (E02, E03) needs this one scriptable command
with JSON in and out; without it no adherence number can be produced through the studio CLI.

**Independent Test**: `cli.r6_studio_adherence` runs the command on the frozen R6-004 fixtures (brief sidecar, plan,
song realised from the plan) and on planted variants, and compares golden reports.

**Acceptance Scenarios**:

1. **Given** the R6-004 brief sidecar main-01, its plan main-01.mgl and a song realised from that plan, **When** the
   command runs with `--json`, **Then** the exit code is 0, `result.outcome` is `pass`, and every stated field of
   `plan_vs_brief` and `score_vs_plan` has `pass: true` and margin 0 (length within one bar).
2. **Given** a plan whose TEMPO differs from the brief's tempo by +8 BPM, **When** the command runs, **Then**
   `plan_vs_brief.tempo` has `pass: false` and margin `+8`, and the metre, key, length and sections fields still pass.
3. **Given** a song whose tempo differs from the plan, **When** the command runs, **Then** `score_vs_plan.tempo` fails
   with the signed BPM margin and no other `score_vs_plan` field fails.
4. **Given** a song whose notes are transposed away from the plan key while its chord map and declared key are kept,
   **When** the command runs, **Then** `score_vs_plan.key` fails with the tonic distance as margin, and the declared key
   (still equal to the plan) does not make it pass.
5. **Given** a song whose section count differs from the plan while its total length stays the same, **When** the
   command runs, **Then** `score_vs_plan.sections` fails with the count difference as margin and `score_vs_plan.length`
   passes.
6. **Given** a song whose chord map alone differs from the plan's chords, **When** the command runs, **Then**
   `score_vs_plan.chords` fails with the number of mismatching chords as margin, and the realised key equals the realised
   key of the unchanged song.
7. **Given** a missing `--plan`, an unreadable brief file, a brief that is not valid JSON or a plan that does not
   load, **When** the command runs, **Then** it exits with the R6-061 table code (2 usage, 3 I/O, 4 parse, 5 validation),
   `ok` is false, the error code is named and no report is printed.

---

### User Story 2 - Ask the same question over MCP (Priority: P2)

An agent connected over MCP calls the existing read-only tool `evaluate.adherence` on an opened project or candidate,
giving the plan as MGL text (and optionally a brief). The result carries the same per-field report as the CLI. No second
adherence tool is added; calls without a plan behave exactly as before.

**Why this priority**: in-app and external agents check their own work through MCP; one tool keeps the role tool
subsets within their 20-tool limit.

**Independent Test**: `mcp.r6_evaluate_adherence` calls the tool on a project opened from a plan, with matching and
planted inputs, and checks the per-field verdicts, the unchanged legacy output and the refusals.

**Acceptance Scenarios**:

1. **Given** a project opened from plan P, **When** `evaluate.adherence` is called with `plan` = P's text, **Then** the
   result holds an `instrument` object whose `score_vs_plan` fields all pass and whose `realised_key` and `shipped` keys
   are both present and labelled.
2. **Given** the same project, **When** it is called with `plan` = P with a changed TEMPO, **Then**
   `instrument.score_vs_plan.tempo` fails with the signed margin.
3. **Given** a call with `brief` or `mgl` only (no `plan`), **When** it runs, **Then** the output is the existing
   adherence document with no `instrument` object (backward compatible).
4. **Given** a call with both `brief` and `mgl`, an unknown field, or neither `brief`, `mgl` nor `plan`, **When** it
   runs, **Then** the call is refused and the project revision is unchanged.

---

### User Story 3 - Trust the realised-key check (Priority: P1)

A researcher must be sure that the key the song is judged in comes from the notes, not from what the song or its chord
map declares.

**Why this priority**: a key check that reads the declared key or the chord map is circular and makes the adherence
claim worthless; the failure line of this feature names it.

**Independent Test**: `core.r6_adherence_planted` builds planted variants in process and checks the key fields.

**Acceptance Scenarios**:

1. **Given** a song and a copy with only its chord map changed, **When** both are checked, **Then** the realised key
   (`realised_key`, notes only) and its confidence are identical, while the `shipped` estimate is reported separately and
   labelled `shipped`.
2. **Given** a song and a copy with only its declared key changed, **When** both are checked, **Then** the realised key
   and the `score_vs_plan.key` verdict are identical.
3. **Given** a song transposed by two semitones, **When** it is checked against the original plan, **Then**
   `score_vs_plan.key` fails.

### Edge Cases

- The brief prose does not state a field (for example a level-1 brief without a stated length): the field is still
  compared when the sidecar holds a value, and the sidecar's `stated_in_text` flag is copied into the field; a field
  the brief does not give at all is reported `given: false` with `pass: null` and `margin: null` and never counts as a
  failure.
- No `--brief`: `plan_vs_brief` is absent and only `score_vs_plan` is judged.
- The score has no chord map (for example a plain MIDI file): `score_vs_plan.chords` and the per-track chord fit are
  reported as not estimable (`pass: null`) with a reason, never as 0 or as pass.
- A track without pitched notes or a drum track: left out of chord fit.
- A plan in a mode other than major or minor (dorian, mixolydian, lydian, phrygian, locrian): the realised-key check
  compares the estimate's scale pitch-class set with the plan mode's set, because the notes-only estimate knows only
  major and minor; the rule used is named in the report.
- `--score` together with `--project` or `--input`: refused as a usage error.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio command `studio adherence` MUST be available on `midigenesis_ws` and on the Qt-free host
  `midigenesis_studio_core`, follow the R6-061 envelope and exit-code conventions, and add no alias to the legacy
  `midigenesis` executable.
- **FR-002**: `--plan FILE` (an MGL plan, text or JSON) MUST be required; `--brief FILE` MUST be optional and accept a
  brief-targets sidecar (`midigenesis.r6.brief_targets.v1`) or a `midigenesis.brief/1` object; `--score FILE` (or
  `--input FILE`, or `--project DIR`) names the song.
- **FR-003**: The report MUST compare plan vs brief on tempo, metre, key, length and sections, and score vs plan on
  tempo, metre, key, length, sections and chords; every field MUST carry `requested`, `actual`, `pass` (true, false or
  null when not given or not estimable), a signed numeric `margin` = actual minus requested (or null) with its unit
  (BPM; quarter notes per bar; semitones of tonic distance, shortest way, -5..6; bars or seconds; sections; mismatching
  chords), and the tolerance applied.
- **FR-004**: Tolerances MUST be: tempo within 0.5 BPM (the shipped prompt-adherence rule), metre exact, declared key
  exact (tonic and mode family), length within one bar, sections exact (count and bars per section), chords exact
  (root and pitch-class set per plan chord). They MUST be documented per field in
  docs/lab/engineering/rounds/round6/contracts/adherence.md.
- **FR-005**: The score's key verdict MUST come only from the notes-only realised estimate; it MUST NOT read the
  score's declared key nor its chord map. The report MUST give that estimate's key and confidence as `realised_key`.
- **FR-006**: The shipped key estimate (notes plus final-chord emphasis) MUST be reported beside it, labelled
  `shipped`, and MUST NOT feed any verdict.
- **FR-007**: The report MUST give chord fit per pitched, non-drum track: share of sounding time on chord tones, share of
  strong-beat notes on chord tones and share of time in scale, with a pass verdict `chord_tone_time >= 0.5` (margin =
  chord_tone_time - 0.5) marked `uncalibrated`; chord fit is descriptive and does not enter `result.outcome`.
- **FR-008**: The command and the MCP route MUST wrap the existing prompt adherence and structure adherence checks
  and the existing key estimator; this feature MUST NOT add a key estimator nor change those checks' results.
- **FR-009**: `result.outcome` MUST be `pass` when every judged field of plan vs brief and score vs plan passes
  (fields with `pass: null` are skipped; chord fit and the `shipped` estimate never count) and `fail` otherwise, with the
  failing fields listed; a fail is a verdict with exit 0, never an error exit.
- **FR-010**: The MCP tool `evaluate.adherence` MUST accept an optional `plan` (MGL text) and then add the same report
  as `instrument`; with `plan`, zero or one of `brief`/`mgl` may be given (both is refused); without `plan` exactly one
  of them is required and the output MUST stay as before; refusals are tool errors carrying the core error code and leave
  the project unchanged; no second adherence tool is registered.
- **FR-011**: The command and the tool MUST be read-only, deterministic (same inputs give byte-identical JSON),
  offline (no provider, no network) and 0 USD; reports MUST name input files by last path component and sha256 only,
  never by directory, and carry no credentials or user data beyond the musical inputs.
- **FR-012**: Errors MUST use the R6-061 exit-code table without new codes: missing or invalid parameters
  `studio.usage.params` (2), `--score` with `--project`/`--input` `studio.usage.song` (2), unreadable brief or plan
  `studio.io.brief`/`studio.io.plan` (3), brief not valid JSON or not a known brief `studio.parse.brief` (4), plan
  that does not load or compile `studio.validation.plan` (5).
- **FR-013**: The command MUST be listed in the studio command catalog with a closed parameter schema, a result schema,
  side effect `read` and run examples.

### Key Entities

- **Brief targets**: tempo (BPM), metre, key, length (bars or seconds), ordered sections (name, bars), each stated or
  not.
- **Plan**: the MGL plan's declared tempo, metre, key, sections and harmony; realised once to obtain its chord map and
  length.
- **Field verdict**: field name, given, requested, actual, pass, margin, unit, tolerance, stated_in_text (brief only).
- **Key evidence**: realised (notes only) key with confidence, and the shipped estimate with confidence, labelled.
- **Track chord fit**: track, role, chord-tone time share, strong-beat chord-tone share, in-scale share, verdict.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Each of the four planted mismatches (tempo, key, section count, chord) is reported as a failure on exactly
  its own field in 4 of 4 cases, and the unplanted baseline passes on every field.
- **SC-002**: Changing only the chord map of a song changes the realised key and its confidence in 0 of the checked
  songs; changing only the declared key changes the key verdict in 0 of them.
- **SC-003**: Two runs with the same inputs give byte-identical reports on both studio hosts.
- **SC-004**: The three named tests `cli.r6_studio_adherence`, `mcp.r6_evaluate_adherence`, `core.r6_adherence_planted`
  pass, and the existing adherence tests stay green.
- **SC-005**: The MCP tool count stays the same as before this feature.

## Assumptions

- R6-004 frozen fixtures (tests/fixtures/r6/main) are the planted bases; planted variants are made in the tests, never
  committed as new frozen fixtures.
- The plan's chord map does not depend on the realisation seed; the plan is realised with seed 1.
- Brief section names and plan section names are compared after case folding and treating space and underscore alike;
  a name difference is reported but does not fail the field (bars and count decide).
- Song length in bars is the bar of the song's end, rounded up when it falls inside a bar.
- Offline only, zero outbound connections, 0 USD; no provider is contacted.
