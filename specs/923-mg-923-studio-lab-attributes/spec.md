# Feature Specification: `studio lab attributes` (brief attribute verdicts and key_met)

**Feature Branch**: `feat/mg-920-923-analysis-outputs` (spec directory `923-mg-923-studio-lab-attributes`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-923, Round 7 group G4 (analysis outputs), engineering amendment `round7pre1206` (owner direction
2026-12-06 late evening EST: execute all of Round 7 before the freeze; CLAUDE.md amended e912ef9cf). New `studio lab
attributes --brief SIDECAR --score F.mid [--plan P]` returning stated, realised and met per attribute, key_met, tempo
and metre pass, in src/analysis/brief_adherence.cpp, porting corpus.key_met (corpus.py keeps a thin call until MG-965)
and replacing the e56, e57 and e63 attribute verdicts. Acceptance (round7-plan.md G4): verdicts equal e56, e57 and e63
on dev sidecars; key_met equals corpus.key_met; `core.r7_lab_attributes` and `cli.r7_lab_attributes` pass.

## Clarifications

### Session 2026-12-07

Autonomous run (CLAUDE.md: never stop to ask); each answer is the documented default, a reversible lead decision.

- Q: Which verdict rule does the command apply when the three entries differ? -> A: The caller names it with `--mode e56|e57|e63`; there is no default rule, so a result never silently mixes rules (FR-004..FR-006).
- Q: Does the command realise an MGL plan into a song itself? -> A: No; `--score` names the realised song (as the entries score what `studio snapshot` wrote); `--plan` is only the plan the adherence check compares against (FR-001, FR-002).
- Q: Is the held-out (P031..P040) attribute sidecar used for equivalence? -> A: No; only the tuning sidecar and synthetic rows (FR-012, FR-013, Assumptions).
- Q: What does e56 report as the realised value of tempo and metre? -> A: The plan-vs-brief field's `actual` (the plan value the check compared), since e56 judges plan against brief; e57/e63 report the score's realised tempo and metre (FR-006).
- Q: How large a brief or plan file is accepted? -> A: A brief up to 1 MiB and a plan up to the adherence instrument's MGL limit; larger files are refused with exit 3 (`studio.io.brief`, `studio.io.plan`) (User Story 3).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Judge one realised song against a prompt's stated attributes (Priority: P1)

The E57/E63 step lists (after migrations MG-936) or a researcher pass one realised Standard MIDI File, the prompt's
attribute sidecar row and the verdict rule of their entry to `studio lab attributes`, and read per attribute what was
stated, what the song realises and whether it is met, plus key_met and the met share, instead of running the verdict
code in Python.

**Why this priority**: E57's and E63's primaries are computed from these verdicts; their migrations cannot move without
the command.

**Independent Test**: Realise a development fixture, run the command and the Python verdict functions on the same
`studio adherence` document and attribute row, compare every field.

**Acceptance Scenarios**:

1. **Given** a realised development song, an attribute row and `--mode e57`, **When** the command runs, **Then** the
   `met` of tempo, metre and key and the `share` equal scripts/experiments/e57/analysis.py `judge(realised(...), attrs)`
   and `share(...)` on the adherence document of the same song with the neutral plan.
2. **Given** the same with `--mode e63`, **Then** the `met` of key_tonic, mode, tempo and metre (only the attributes
   the prompt text states; a mode without a tonic is dropped) and the `share` equal e63 `verdicts(real, text_attrs(a))`
   and `score(...)`.
3. **Given** a realised song, its MGL plan (`--plan`) and `--mode e56`, **Then** the realised verdicts (tempo and metre
   as the plan-vs-brief check judges them, the key from the notes-only realised key), `all_met` and the declared
   verdicts equal e56 `verdicts(env, attrs)` and `passes(...)`, where `env` is `studio adherence --plan P --score F
   --brief B` with B the row as a brief-targets document (corpus.brief_targets).
4. **Given** any realised key text and attribute row, **Then** `key_met` equals corpus.key_met(realised key, row)
   (true, false or null).
5. **Given** the same inputs twice, through either studio host, **Then** the result bytes are identical.

---

### User Story 2 - Brief forms (Priority: P2)

A caller hands over the brief in the form it has: an R6-220 attribute sidecar with several prompts (picked with
`--prompt-id`), a single attribute row, or a midigenesis.r6.brief_targets.v1 document (read as e63 `brief_attrs`
reads a sealed brief).

**Acceptance Scenarios**:

1. **Given** a sidecar with one prompt and no `--prompt-id`, **Then** that prompt is judged.
2. **Given** a sidecar with several prompts and no `--prompt-id`, **Then** exit 2 (`studio.usage.prompt_id`); with an
   unknown id, exit 5 (`studio.validation.lab.prompt_id`).
3. **Given** a brief-targets document, **Then** the attribute row equals e63 `brief_attrs(doc, brief_id)` (the
   `brief_id`, or the file stem when absent).

---

### User Story 3 - Refusals (Priority: P2)

1. **Given** no `--mode` or a mode other than e56, e57, e63, **Then** exit 2 (`studio.usage.mode`).
2. **Given** no `--score`, **Then** exit 2 (`studio.usage.score`); no `--brief`, exit 2 (`studio.usage.brief`).
3. **Given** `--mode e56` without `--plan`, **Then** exit 2 (`studio.usage.plan`).
4. **Given** a brief file that is not JSON, **Then** exit 4 (`studio.parse.brief`); JSON of none of the three forms,
   exit 5 (`studio.validation.lab.brief`); a missing or too large brief or plan file, exit 3 (`studio.io.*`).
5. **Given** a `--plan` that is not valid MGL, **Then** exit 5 (`studio.validation.plan`).

### Edge Cases

- No tonic stated: key_met is null and the key verdict is null (not stated) for every rule.
- A realised key text that is not `<A-G>[#|b] major|minor`: key_met is null; under e57/e63 a stated key is then not
  met (false), as `key_met(...) is True` gives.
- A church mode (dorian, phrygian, lydian, mixolydian, locrian): the key is met when the realised key's scale has the
  same pitch-class set as the stated tonic's mode; major/ionian and minor/aeolian compare tonic and family.
- A stated mode outside the nine modes: exit 5 (`studio.validation.lab.attributes.mode`); Python raises there.
- e56 with a row whose brief targets the adherence instrument refuses (for example nothing stated): exit 4
  (`studio.parse.brief`), as `studio adherence --brief` refuses the same targets in e56's Python (no verdict).
- A score tempo that is not a number: the realised tempo is null and a stated tempo is not met.
- Nothing stated: `share` is null and `all_met` is false (e56 `passes` gives 0.0 for no stated field).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The command `studio lab attributes` MUST read the brief (`--brief`), the realised song (`--score`, any
  song format the studio opens), the rule (`--mode e56|e57|e63`) and optionally the plan (`--plan`) and the prompt
  (`--prompt-id`), and report per attribute `name`, `stated`, `realised` and `met` (true, false or null when not
  stated), plus `key_met`, `tempo_pass`, `metre_pass`, `share`, `all_met`, `realised` {key, tempo, metre},
  `prompt_id` and `inputs`.
- **FR-002**: The realised key, tempo and metre MUST come from the one adherence document `studio adherence` prints for
  the same song and plan (notes-only `realised_key.key`, `score_vs_plan.tempo.actual` read as a number,
  `score_vs_plan.metre.actual`); without `--plan`, the e57/e63 neutral plan (`MGL 1`, `TEMPO 120`, `METER 4/4`,
  `SECTION A 8 BARS`) is used.
- **FR-003**: `key_met` MUST equal corpus.key_met: null without a stated tonic or when the realised key does not parse;
  tonic and family for major/minor (ionian as major, aeolian as minor, no mode as any family); equal scale
  pitch-class sets for a church mode.
- **FR-004**: `--mode e57` MUST judge as e57 `judge`: tempo met within 0.5 BPM of the stated value, metre met when equal
  to the stated text, key met when key_met is true; each only when the row states it (truthy).
- **FR-005**: `--mode e63` MUST judge as e63 `verdicts(real, text_attrs(row))`: only text-sourced attributes, a mode
  dropped without its tonic; key_tonic judged with a church mode only, mode judged by key_met with the row's mode.
- **FR-006**: `--mode e56` MUST judge as e56 `verdicts`: tempo and metre met when the plan-vs-brief field passes (stated
  meaning not null), the key by key_met of the realised key; it MUST also report the declared verdicts (`declared`,
  with key_met of `declared_key`) and `declared_key_met`. The brief handed to the adherence check is the row as a
  brief-targets document (corpus.brief_targets: tempo and metre with their source, the key only when tonic and mode
  are both stated).
- **FR-007**: `share` MUST be the met fraction of the stated verdicts (null when none), `all_met` true only when at
  least one is stated and all are met.
- **FR-008**: The command MUST be registered for both studio hosts with the mg.studio.cli/1 envelope, the exit-code
  table (0, 1, 2, 3, 4, 5), a closed parameter schema (brief and mode required), an output schema, side effect
  `read`, base revision `none` and at least one catalog example; the command catalog document, the studio action
  audit and the generated studio client wrapper MUST be regenerated by their generators.
- **FR-009**: The result MUST be canonical JSON with no clock, host or directory: input files appear as last path
  component and sha256 (the score as its file name).
- **FR-010**: The command MUST be read-only and offline.
- **FR-011**: The logic MUST live in the Qt-free core (src/analysis/brief_adherence.cpp); the studio command file only
  reads files, picks the row and maps errors.
- **FR-012**: Tests MUST use hand-built attribute rows and development MGL fixtures realised by the real studio
  (tests/fixtures/mgl/genres), never a registered evaluation input, the held-out sidecar, out/r6-holdout or its backup.
- **FR-013**: Equivalence with e56, e57, e63 and corpus.key_met MUST be shown on development (D) and synthetic (S)
  inputs only (the tuning-set sidecar rows and synthetic rows), with a per-field comparison recorded in the feature's
  equivalence log.
- **FR-014**: Real-shaped inputs (equivalence-checklist condition 9): every adherence field the verdicts read
  (`realised_key.key`, `declared_key`, `score_vs_plan.tempo.actual`, `score_vs_plan.metre.actual`,
  `plan_vs_brief.tempo.pass`, `plan_vs_brief.metre.pass`, `plan_vs_brief.*.actual`) MUST be checked present in a
  document captured from the real `studio adherence` on a development fixture, so the test fails when a verdict reads
  a key the real output never emits.
- **FR-015**: scripts/experiments (corpus.py, e56, e57, e63) MUST stay unchanged in this feature.

### Key Entities

- **Attribute row**: id, tempo, key_tonic (value, pc), mode, metre (each with value and source text|hint, or null).
- **Verdict**: name, stated value, realised value, met (true, false, null).
- **Rule**: e56 (plan vs brief tempo and metre), e57 (realised against every stated attribute), e63 (text-stated only).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On every (song, row, rule) case of the equivalence set (development fixtures realised at seed 1, the
  tuning sidecar rows and at least 10 synthetic rows covering every edge case above), 100% of `met`, `key_met`,
  `share` and `all_met` values equal the Python (identical).
- **SC-002**: key_met equals corpus.key_met on at least 50 (realised key, row) pairs including unparsable keys, flats,
  sharps and every mode.
- **SC-003**: Two runs and both hosts give byte-identical results.
- **SC-004**: Each refusal of User Story 3 gives its documented exit and error code.
- **SC-005**: `ctest -R "^(core\.r7_lab_attributes|cli\.r7_lab_attributes)$"` passes on the Release build.

## Assumptions

- "Dev sidecars" are the tuning-set attribute sidecar (scripts/experiments/prompt_attributes.json, prompt set
  `tuning`) and synthetic rows; the held-out sidecar is not used.
- The verdict tolerances (0.5 BPM, exact metre text) are the entries' registered rules and are not command options
  (research plan-v3 review B1).
- Predecessor MG-752 (studio client) is passed; the wrapper comes from the catalog generator.
