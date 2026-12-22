# Feature Specification: MG-2632 Omitted-target baseline for adherence attainment (extends MG-668)

**Feature Branch**: `feat/r7-g095-studio-cli`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2632 rule-8 addition to passed MG-668 (adherence instrument in studio adherence and MCP evaluate.adherence). 11 asks, larger than 3 hours: build the stand-alone part AC-2 (test backlog.r8_359.ac02): an omitted-target baseline when scoring attainment of common defaults such as 4/4. Opt-in `studio adherence --baseline` and MCP `baseline: true` add `baseline`: for every given tempo, metre and key field of plan_vs_brief and score_vs_plan, the product default the song has when the target is omitted (120 BPM, 4/4, C major), whether the target equals it, and an attainment summary with and without default-valued targets. Without the flag the report is byte-identical. Prove AC-1 and AC-8 with named existing tests. Proposed split for the rest. Planted fault: baseline absent."

## Clarifications

### Session 2026-12-22

- Q: Does --baseline also apply when there is no brief (plan only)? → A: Yes; then only score_vs_plan fields are listed (recommended default).
- Q: Is the baseline added to --findings output or the outcome? → A: No; it is a separate `baseline` part and never changes outcome, failed_fields or findings (recommended default).
- Q: Is a plan's own default-valued declaration (e.g. METER 4/4 written explicitly) treated as a target equal to the default? → A: Yes; an explicitly stated default is still marked target_is_default, because the song would meet it without the target (recommended default).

## Scope of this feature

This id carries eleven asks. This feature delivers **AC-2** and proves **AC-1** and **AC-8** with existing named tests.
The other asks are proposed as new ids (see "Proposed split"); nothing of them is built here.

| Ask | Disposition |
|---|---|
| AC-1 notes-only key confidence and coverage independent of the declared key | Covered by MG-668: `realised_key {evidence notes_only, key, confidence}` is reported beside `declared_key`; tests `cli.r6_studio_adherence` (harmony_up case: declared key kept, notes-only key margin non-zero) and `mcp.r6_evaluate_adherence` |
| AC-2 omitted-target baseline for common defaults such as 4/4 | **Built here** (test `backlog.r8_359.ac02`) |
| AC-8 realised key, declared fidelity and individual targets stay separate | Covered by MG-668: separate `realised_key`, `declared_key`, `shipped` and per-field entries; same tests as AC-1 |
| AC-3, AC-4, AC-5, AC-7, AC-10 | Proposed split A |
| AC-6 form strip screen | Proposed split B |
| AC-9, AC-11 | Proposed split C |

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See which passes would have happened anyway (Priority: P1)

A researcher scores how well songs meet their briefs. Many briefs ask for 4/4 or 120 BPM, which every song gets when
the brief says nothing. They run `studio adherence --plan PLAN --brief BRIEF --score SONG --baseline --json` (or the
MCP tool `evaluate.adherence` with `baseline: true`) and get, next to the usual report, a `baseline` part: for each
stated tempo, metre and key field, the default the song would have with that target omitted, whether the target equals
that default, and an attainment summary that counts the passes both with and without the default-valued targets.

**Why this priority**: it is the one ask (AC-2) with a planted-fault test; without it attainment of defaults inflates
the pass rate.

**Independent Test**: A brief and plan asking for 4/4 and 120 BPM and a song meeting them: with `--baseline` both
fields pass, both are marked `target_is_default: true`, and `given_beyond_default` excludes them. A 3/4 plan: the metre
field is counted beyond the default. Planted fault: without the baseline (MG-668 behaviour) the `baseline` part is
missing and the test fails.

**Acceptance Scenarios**:

1. **Given** a plan with `TEMPO 120` and `METER 4/4` and a song realised from it, **When** `studio adherence --baseline`
   runs, **Then** `baseline.fields` lists `score_vs_plan.tempo` and `score_vs_plan.metre` with `default` `120` and `4/4`,
   `target_is_default: true`, `pass: true`, and `baseline.attainment.passed_beyond_default` does not count them.
2. **Given** a plan with `METER 3/4`, **When** the command runs with `--baseline`, **Then** `score_vs_plan.metre` has
   `target_is_default: false` and is counted in `given_beyond_default`.
3. **Given** a brief stating key C major, **When** the command runs with `--baseline`, **Then** the key field is marked
   `target_is_default: true` (C major is the default key).
4. **Given** the MCP tool `evaluate.adherence` with `plan` and `baseline: true`, **When** it runs, **Then**
   `instrument.baseline` is the same object the CLI prints.

---

### User Story 2 - Reports without the flag are unchanged (Priority: P1)

Every existing caller (experiment evidence, MCP clients) gets byte-identical reports when it does not ask for the
baseline.

**Why this priority**: frozen evidence entries hold MG-668 reports.

**Independent Test**: the existing adherence tests and goldens pass unchanged; a run without the flag has no `baseline` key.

**Acceptance Scenarios**:

1. **Given** no `--baseline`, **When** the command runs, **Then** the report equals the MG-668 report byte for byte.

### Edge Cases

- A field that is not given (no target) is not listed in `baseline.fields` and is not counted.
- A field whose verdict did not run (pass is null, for example an undefined key estimate) is listed with `pass: null` and
  counted as given but not passed.
- A key target in another spelling of C major (for example `C:major`) is normalised by the instrument before comparison;
  only C major (ionian) is the default key; A minor is not.
- Tempo targets are compared with the default as numbers (120 equals 120.0).
- With no brief, only `score_vs_plan` fields are listed.
- Length and sections have no product default that a song gets without a target; they are counted in both totals as
  beyond-default fields.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio adherence` MUST accept `--baseline` (boolean); MCP `evaluate.adherence` MUST accept `baseline` (boolean) and apply it to the `instrument` report.
- **FR-002**: With the flag, the report MUST contain `baseline` with `defaults` `{tempo: 120, metre: "4/4", key: "C major"}`, a note on what they are, and `fields`: one entry per given tempo, metre or key field of `plan_vs_brief` and `score_vs_plan`: `{part, field, requested, default, target_is_default, pass}`.
- **FR-003**: With the flag, `baseline.attainment` MUST give `given` and `passed` over every given field of both parts (all fields, including length and sections), and `given_beyond_default` and `passed_beyond_default` over the same fields without those whose target equals the default.
- **FR-004**: Without the flag the report MUST be byte-identical to the MG-668 report (CLI and MCP).
- **FR-005**: The baseline MUST NOT change any verdict, `outcome` or `failed_fields`.
- **FR-006**: The studio command catalog and the MCP tool schema MUST list the new input and output; generated catalogs MUST be regenerated.
- **FR-007**: The baseline MUST be computed offline from the report alone (no provider, no extra song).

### Key Entities

- **Default table**: the values a song has when its brief omits the field: tempo 120 BPM, metre 4/4, key C major.
- **Baseline field**: part, field, requested, default, target_is_default, pass.
- **Attainment summary**: given, passed, given_beyond_default, passed_beyond_default.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a song meeting a 4/4, 120 BPM plan, 100% of default-valued passes are excluded from `passed_beyond_default`.
- **SC-002**: The CLI and MCP baselines for the same inputs are identical.
- **SC-003**: All existing adherence tests and evidence goldens pass unchanged.

## Proposed split (not built here)

- **Split A (new id)**: AC-3, AC-4, AC-5, AC-7, AC-10: an independent notes-only event timeline and bar-length aggregate,
  notes-only checks for every named attribute (form included), realisation scores insensitive to metadata with labels
  for inferred versus imported evidence, sections judged against a notes-only segmentation (MG-920 route).
- **Split B (new GUI id)**: AC-6: compare planned and heard section form on the studio form strip screen.
- **Split C (new id)**: AC-9, AC-11: the report produced after each compile, bar durations as a field, per-field pass
  rates across songs.

## Assumptions

- The product defaults are those of the composition model and MGL compiler when a plan states no TEMPO, METER or KEY
  (120 BPM, 4/4, C major).
- AC-1 and AC-8 are delivered by MG-668 and proved by its named tests; this feature adds no code for them.
