# Feature Specification: `studio mgl ablate` and `studio plan set`

**Feature Branch**: `feat/mg-917-919-music-inputs` (spec directory `918-mg-918-studio-mgl-ablate`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-918, Round 7 group G3 (music inputs), engineering amendment `round7pre1206` (owner 2026-12-06: "change of
plans, i want to execute all of round 7 before running the freeze and experiments"). Plan:
docs/lab/engineering/rounds/round7/round7-plan.md section 6 (G3). Two experiment scripts rewrite MGL plan text with
their own Python: E02 (scripts/experiments/e02/analysis.py statements, clauses, track, sections, flat, looped, no_theme,
no_register and the plan-writing rule of its ablation step) makes ablated plans, and E03
(scripts/experiments/e03/analysis.py edit_plan with set_section_item, first_item and the E03_SWING and E03_DRUMS probe
tracks) sets one parameter of a plan to a grid level. This feature gives the studio two commands that produce the same
plan text, so migration wave M3 (MG-930 for E02, MG-938 for E03) can call them instead. The Python stays in place until
those features re-point the scripts.

## Clarifications

### Session 2026-12-07

Answers from the round plan, research's equivalence checklist and the lead's briefs; nothing asked.

- Q: What status names does `mgl ablate` use? -> A: `ablated` and `not_applicable` (the ledger's names); E02 writes
  `ablated` and `not_ablatable`. The mapping is fixed in the contract and the equivalence log (FR-002).
- Q: Which kind names map to E02's arms? -> A: full = full, flat = flat, looped = looped, no-theme = theme,
  no-register = register (FR-001).
- Q: Is the probe track always added, as edit_plan does? -> A: Only with `--probe`; with it the file equals edit_plan's
  text byte for byte, without it the probe line is left out. E03's migration passes `--probe` (FR-006).
- Q: What line ending does `plan set` write? -> A: LF, as edit_plan returns (`"\n".join + "\n"`); E03 saved that text in
  text mode, which on Windows wrote CRLF. Equivalence is on edit_plan's returned text, and the difference is recorded
  (FR-007, Assumptions).
- Q: How are values printed? -> A: Python `f"{v:g}"` for plan set (0.3, 1, 0.375) and `f"{e:.2f}"` for the flat ENERGY,
  so the grid levels print as E03 and E02 print them (FR-005, FR-007).
- Q: Which inputs prove equivalence? -> A: Only D (development plans outside every registered set: the compile,
  harmony, arrangement and format fixtures under tests/fixtures/mgl), S (hand-written synthetic plans) and P (planted
  edits of those); never the R6-004 songs, recorded LLM plans, the holdout or its backup (FR-010).
- Q: How does condition 9 apply here? -> A: The plans read are real development plans, and the CLI outputs the E02 and
  E03 migrations will read (status, sections_before, sections_after, sha256, changed, probe_track, out) are captured
  from the real studio into committed fixtures; a key-presence test fails when a key the migrations read is missing
  (FR-011).
- Q: What value range does `--value` accept? -> A: 0..1 for density, energy, tension and swing and 0..2 for velocity
  (E03's velocity grid is 0.25..1.5); `--energy` 0..1; anything else exits 2 (FR-006, Story 3).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Make an ablated plan as E02 does (Priority: P1)

The migrated E02 script needs, for each plan and each ablation arm (full, flat, looped, no-theme, no-register), the
rewritten plan text and whether the arm applies to that plan, by calling one studio command.

**Why this priority**: E02 is a registered entry whose arms are these rewrites; without byte-identical plans its
migration cannot pass its equivalence proof.

**Independent Test**: Ablate each development plan with each kind and compare the written file and status with what
the E02 Python gives for the same text.

**Acceptance Scenarios**:

1. **Given** a development plan with several sections, **When** `studio mgl ablate --input PLAN --kind flat --out F`
   runs, **Then** F holds exactly the E02 flat rewrite (one `SECTION FLAT <total> BARS { TYPE VERSE; ENERGY <x.xx> }`,
   section references dropped from tracks) and the result reports status `ablated`, sections before and after, the
   output name and its sha256.
2. **Given** a plan with no THEME statement or clause, **When** `--kind no-theme` runs, **Then** the status is
   `not_applicable` (E02's `not_ablatable`) and no file is written.
3. **Given** a plan whose track has `FOLLOW HARMONY`, **When** `--kind no-theme` runs, **Then** the FOLLOW HARMONY
   clause stays (E02 pre-run row).
4. **Given** any plan, **When** `--kind full` runs, **Then** the status is `ablated` and F is the plan's statements joined
   one per line with a final newline (E02's full arm), also when the text is unchanged.
5. **Given** a plan that does not compile, **When** any kind runs, **Then** it is still rewritten (text rewrite only).

---

### User Story 2 - Set one plan parameter as E03 does (Priority: P1)

The migrated E03 script needs a plan with density, energy, tension, velocity or swing set to one of its 11 grid levels
(and the interaction arm's ENERGY), plus the probe track E03 adds, by calling one studio command.

**Why this priority**: E03 is a registered entry; its 11-level sweeps must produce byte-identical plans.

**Independent Test**: For each development plan, each parameter and all 11 levels, compare the written plan with
edit_plan's text and the reported probe track with edit_plan's probe flag.

**Acceptance Scenarios**:

1. **Given** a plan and `--param energy --value 0.3 --probe`, **When** `studio plan set` runs, **Then** every SECTION line
   carries `ENERGY 0.3` (an existing ENERGY item, ramp included, replaced) and F equals edit_plan(text, "energy", 0.3).
2. **Given** `--param density --value 0.7`, **Then** every TRACK line with an ENGINE has `DENSITY 0.7` (replaced, or
   added as the first item when the track has none before ` IN `).
3. **Given** `--param velocity` on a plan with a `drums_` engine track, **Then** that track's `PARAM velocity` is set as
   its first item and no probe is added; on a plan without one, `--probe` appends the E03_DRUMS track and the result
   names `E03_DRUMS`.
4. **Given** `--param swing --probe`, **Then** the E03_SWING track is appended and named in the result.
5. **Given** `--energy 0.5` beside a param, **Then** every SECTION line also carries `ENERGY 0.5` (the interaction arm).
6. **Given** `--section S`, **Then** only SECTION lines named S are edited (an addition to E03, which edits all).

---

### User Story 3 - Use the commands like every other studio command (Priority: P2)

Scripts and agents find both commands in the catalog with their parameter schema, exit codes and examples, on both
studio hosts, and get the same canonical JSON envelope.

**Independent Test**: The catalog check runs the commands' examples on both hosts; bad input gives the documented exit.

**Acceptance Scenarios**:

1. **Given** a missing `--input` file, **Then** the exit is 3 and nothing is written.
2. **Given** an unknown `--kind` or `--param`, a value outside 0..1 (velocity: 0..2), **Then** the exit is 2.
3. **Given** an existing `--out` file, **Then** the exit is 7 and the file is unchanged.
4. **Given** `--dry-run`, **Then** the result is reported and nothing is written.

### Edge Cases

- A plan with CRLF or other line breaks: lines are split as Python's `str.splitlines()` does.
- ENERGY written as a non-number in a SECTION body: flat refuses with a validation error (exit 5), where E02 raised.
- Looped over a 0-bar pick section: refused (exit 5), where E02 divided by zero.
- A plan with no SECTION: flat and looped are `not_applicable`.
- `plan set` on a plan with no carrier of the parameter (and no probe): the text is unchanged and `changed` is empty;
  the file is still written, as edit_plan returns the text.
- A plan file that is not valid UTF-8: refused with a parse error (exit 4), where Python's text read raised.
- Non-ASCII text in comments or names is kept byte for byte (patterns match ASCII whitespace and word characters).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio mgl ablate --input PLAN --kind full|flat|looped|no-theme|no-register --out F` MUST rewrite the plan
  text as E02's rewrite of the same arm does: statements (comments and blank lines dropped, lines joined until braces
  balance), section detection, track clause filtering, and the flat, looped, no-theme and no-register rules.
- **FR-002**: The result MUST report `status` (`ablated` or `not_applicable`), `kind`, `sections_before`,
  `sections_after`, the input name and sha256, and when ablated the output name, sha256 and byte count. A kind other
  than full whose rewrite leaves the statement list unchanged (compared item by item, as E02 compares `new == stmts`) MUST be `not_applicable` and MUST NOT write a file.
- **FR-003**: The written plan MUST be the rewritten statements joined with LF plus a final LF, encoded as the input
  bytes (UTF-8), byte-identical to the file E02 writes.
- **FR-004**: `no-theme` MUST remove THEME statements and THEME clauses (also inside `IN section { }` blocks, dropping a
  block left empty) and MUST NOT remove FOLLOW HARMONY or any other clause.
- **FR-005**: `flat` MUST print the bar-weighted mean energy with two decimals (Python `:.2f`, round half to even on the
  binary value); `looped` MUST repeat the first VERSE section (else the first) round(total / bars) times (Python round, half
  to even), at least once.
- **FR-006**: `studio plan set --input PLAN --param density|energy|tension|velocity|swing --value V [--energy E]
  [--section S] [--probe] --out F` MUST edit the plan as e03 edit_plan does for the same param, value and energy; with
  `--probe` the output MUST equal edit_plan's text byte for byte and the result MUST name the probe track (`E03_SWING`,
  `E03_DRUMS` or null) exactly when edit_plan's probe flag is true.
- **FR-007**: Values MUST print as Python `f"{v:g}"`; the output MUST use LF line breaks and end with LF.
- **FR-008**: The `plan set` result MUST list each changed line (1-based line number counted over the input's lines as
  Python `str.splitlines()` splits them, before, after), the param, value,
  energy, section, probe track, input and output names and sha256.
- **FR-009**: Both commands MUST be songless (`--input` is the plan file itself, never opened as a project), registered
  on both studio hosts with the mg.studio.cli/1 envelope, parameter schema, exit codes {0, 1, 2, 3, 4, 5, 7} and
  examples, refuse an existing `--out` (exit 7), honour `--dry-run`, and print canonical JSON with no clock, host or
  absolute path.
- **FR-010**: Equivalence MUST be shown only on D, S and P inputs (development plans outside every registered set,
  synthetic and planted plans), never on registered inputs, out/r6-holdout or its backup.
- **FR-011**: Committed fixtures MUST hold real studio outputs of both commands on development plans, regenerated and
  compared by a test, with a key-presence check that fails when any output key the E02 or E03 migration reads is absent.
- **FR-012**: The experiment Python under scripts/experiments (E02, E03 and every other analysis or runner) MUST be unchanged by
  this feature; the only change there is the generated client api block of studio.py written by the catalog generator.

### Key Entities

- **Plan text**: an MGL plan file read as UTF-8 text; never compiled by these commands.
- **Ablation**: kind, status, section counts, rewritten text.
- **Plan edit**: param, value, optional energy, optional section, probe flag; changed lines and probe track.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every development plan and all five kinds, the ablated file and status equal E02's (100% byte
  identity, 0 differing cases).
- **SC-002**: For every development plan, all five parameters and all 11 grid levels (plus the three interaction ENERGY
  values), the edited plan equals edit_plan's text and the probe track equals its probe flag (0 differing cases).
- **SC-003**: The four named tests pass on a clean Release build.
- **SC-004**: Every failure class (usage, missing file, bad plan, existing output) gives its documented exit code on
  both hosts, with nothing written.
- **SC-005**: Repeating any command gives byte-identical output and JSON.

## Assumptions

- E02 writes plans as UTF-8 bytes with LF; E03 writes edit_plan's text in text mode (CRLF on Windows). The commands
  write LF in both cases; equivalence for E03 is on edit_plan's returned text, and the CRLF write is recorded as a known
  difference for MG-938 to keep or drop.
- Kind and status names differ from E02's internal names as listed in the Clarifications; the migration maps them.
- `--section` and the opt-in probe are additions; E03's migration uses no `--section` and always `--probe`.
- Dependencies: the studio command registry and envelope (MG-891 family), MG-917's command-scoped flags and
  file-input rows in the same group.
