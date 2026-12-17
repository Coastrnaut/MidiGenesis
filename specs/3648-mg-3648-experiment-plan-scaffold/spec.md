# Feature Specification: Experiment plan scaffold from a step and its parent

**Feature Branch**: `feat/runner-fixes-1217` (spec folder `specs/3648-mg-3648-experiment-plan-scaffold`)

**Created**: 2026-12-17

**Status**: Draft

**Input**: User description: "MG-3648: `experiment.py scaffold --parent P --step S` derives an mg.experiment/1 plan
whose indexed edit list reproduces a registered step S from its parent P exactly, documents every field and the allowed
kit and mix values, refuses unknown values such as \"none\", is checked by a round-trip test and is described in
docs/cli/README.md."

Background: research's runner check of prototype 3 (2026-12-17) had to build a plan by hand to reuse registered step
103-s002. Registered steps are stored as whole chart and MIDI pairs, not as edit lists, so the researcher read the
step's note, extracted every lane and section to find 1-based note indices, and guessed the edit-item fields, the
meaning of `lane`, `section` and `lead_section` and the `kit` and `mix` values (the runner accepted `"none"`).

## Clarifications

### Session 2026-12-17

Autonomous run (no blocking questions, CLAUDE.md): each answer is the recommended default, recorded as a reversible
lead decision.

- Q: Should the experiment runner itself also refuse kit or mix values such as "none", or only the scaffold? → A: Only
  the scaffold refuses; the runner keeps accepting any non-empty string so running campaigns and existing workspaces are
  not broken. A runner-side refusal is a separate later change.
- Q: When verification does not reproduce the step, is the plan file still written? → A: Yes. The plan is written
  before verification and kept for inspection; the report says `reproduced: false` with both hashes and the command
  exits 3, so it is never presented as exact.
- Q: Which lanes does the scaffold compare in each section? → A: Every lane of the parent's or the step's exported
  tracks for the dialect (the same lane list the coverage receipt uses), in each section of the parent; a lane and section with no
  notes on both sides is skipped.
- Q: Are edit `start` values absolute or section-relative ticks? → A: Section-relative, exactly as `chart-extract`
  reports them and as the runner applies indexed edits.
- Q: What does a scaffolded plan's budget and question default to? → A: `budget: {"workers": 1, "seconds": 300}` and
  the question "Does step <step file name> reproduce from its parent?" unless `--question` is given.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Turn a registered step into a runnable plan (Priority: P1)

A researcher or Music agent has a registered step S (a chart file) and its parent P. They run one command naming P,
S, the lead lane, kit and mix, and get an experiment plan file whose single choice holds one indexed edit per changed
note field. Running that plan through the experiment runner produces S from P byte for byte.

**Why this priority**: it removes the hand work that made the runner check slow and error prone, and it is the
acceptance core (AC-1, AC-3).

**Independent Test**: scaffold a plan from a dev-fixture parent and a step made from it, run the plan, and compare the
candidate chart's sha256 with the step's sha256.

**Acceptance Scenarios**:

1. **Given** a parent chart and a step that changes pitch, start, duration or velocity of existing notes in one or more
   lanes and sections, **When** the scaffold command runs with lead, kit and mix, **Then** it writes a plan with one
   choice whose bundle has one item per changed note (lane, section, 1-based index and the new value of each changed
   field), the reference pinned to the parent chart and MIDI by path and sha256, and reports that the plan reproduced
   the step.
2. **Given** the plan from scenario 1, **When** it is run by the experiment runner in a fresh workspace, **Then** the
   choice completes and its candidate chart's sha256 equals the step's sha256.
3. **Given** a parent without a MIDI file beside it, **When** the scaffold runs, **Then** it exports the parent's MIDI
   beside the plan and pins it.

---

### User Story 2 - Know what every plan field means and which kit and mix values are allowed (Priority: P2)

The person reading or editing a scaffolded plan finds, inside the plan, a description of every edit-item field, of
`lane`, `section` and `lead_section`, and the allowed kit and mix values. A kit or mix value outside the allowed list
(for example `"none"`) is refused, and the refusal names the allowed values.

**Why this priority**: AC-2; it closes the documentation gaps the runner check listed.

**Independent Test**: scaffold with `--kit none` and check the refusal names the allowed values; scaffold with an
allowed value and check the plan's documentation block lists every field.

**Acceptance Scenarios**:

1. **Given** `--kit none` (or any value that is neither a 64-hex digest nor `symbolic`), **When** the scaffold runs,
   **Then** it exits with a usage error naming the allowed values and writes no plan.
2. **Given** a scaffolded plan, **When** it is read, **Then** its `$fields` block describes `lane`, `section`, `index`,
   `pitch`, `start`, `duration`, `velocity`, the reference's `lane`, `section`, `lead`, `lead_section`, and the allowed
   `kit` and `mix` values; the runner accepts the plan with the block present.

---

### User Story 3 - Refuse steps that indexed edits cannot express (Priority: P3)

A step that adds or removes notes in a lane and section, or a step equal to its parent, cannot be reproduced by an
indexed edit list. The scaffold refuses it and says which lane and section, and suggests a lane replace.

**Why this priority**: a wrong or partial plan is worse than none; the refusal keeps AC-1's "exactly".

**Independent Test**: scaffold from a step that drops one note, and from a step equal to its parent.

**Acceptance Scenarios**:

1. **Given** a step that has one note fewer than the parent in BASS section 3, **When** the scaffold runs, **Then** it
   refuses with a message naming BASS section 3 and the note counts, and writes no plan.
2. **Given** a step byte-identical to its parent, **When** the scaffold runs, **Then** it refuses ("the step equals
   its parent").
3. **Given** a plan whose verification run does not reproduce the step (different candidate sha256), **When** the
   scaffold finishes, **Then** it reports `reproduced: false` with both hashes and exits non-zero.

### Edge Cases

- A lane present in one section of P but empty in that section: the extract reports no section notes; a lane and
  section empty on both sides is skipped, and one empty on only one side is a note-count change (refused).
- A step whose changed notes exceed the runner's limit of 4096 edits in one bundle: refused before any plan is written.
- Charts with a different number of sections: refused (a structural change, not an indexed edit).
- A step whose bytes differ outside note values (for example a tempo or comment line): the edit list is written, but
  verification reports `reproduced: false`, so the plan is never presented as exact.
- The plan output path inside the verification workspace: not possible; verification always uses a fresh scratch
  workspace outside the plan folder, and it is removed afterwards.
- `QUIET` or machine pressure during verification: the runner's own stop or bounded wait applies; a stopped
  verification reports `reproduced: null` with the stop reason and exits non-zero.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `experiment.py scaffold` (also reachable as `midigenesis experiment scaffold`) MUST take `--parent`
  (chart), `--step` (chart), `--lead` (lane code), `--kit`, `--mix` and `--out` (plan file), with optional
  `--parent-midi`, `--dialect` (default `funk`), `--weights` (default the dialect), `--lead-section`, `--id` (choice
  id, default `step`), `--question`, `--no-verify` and `--max-wait` (passed to the verification run, default the
  runner's 600 s). `--out` MUST NOT already exist; its folder MUST exist.
- **FR-002**: For every section of the parent and every lane of the parent's or the step's exported tracks for the dialect, the
  command MUST extract the notes of P and S in the same order the runner uses for 1-based indices (section-relative
  ticks) and compare them note by note; a lane and section with no notes on both sides is skipped.
- **FR-003**: For each note whose pitch, start (section-relative ticks), duration or velocity differs, the plan MUST
  contain one edit item `{lane, section, index, <field>: <new value>...}` listing only the changed fields; all items
  form the bundle of one choice, ordered by section, lane and index.
- **FR-004**: The reference MUST pin the parent chart and MIDI by path (relative to the plan's folder) and sha256, and
  set `weights`, `dialect`, `lead`, `lead_section` (the option, else the section of the first change), `lane` and
  `section` (the first changed lane and section), `kit`, `mix` and `plan: {}`.
- **FR-005**: When `--parent-midi` is not given, the command MUST use the parent's `.mid` beside it when present, else
  export the parent's MIDI beside the plan and pin that file.
- **FR-006**: `kit` and `mix` MUST each be a 64-hex lowercase sha256 (of a registered kit or mix, as audio staging
  records them) or `symbolic` (no audio staged). Any other value MUST be refused with a usage error that lists the
  allowed forms; no plan is written.
- **FR-007**: The plan MUST carry a `$fields` block describing every edit-item field, the reference's `lane`,
  `section`, `lead` and `lead_section`, and the allowed kit and mix values; the runner MUST accept and ignore it.
- **FR-008**: A lane and section whose note count differs between P and S, a different section count, a step equal to
  its parent, or more than 4096 changed notes MUST be refused with the lane and section (or the reason) named and no
  plan written.
- **FR-009**: Unless `--no-verify` is given, the command MUST run the written plan through the experiment runner in a
  fresh scratch workspace (one worker) and report `reproduced` true when the choice's candidate chart sha256 equals the
  step's sha256, false (with both hashes) when it differs, and null (with the stop reason) when the run did not
  complete; the scratch workspace is removed afterwards. The plan is written before verification and kept whatever
  the outcome. The plan's budget is `{"workers": 1, "seconds": 300}` and its question defaults to "Does step <step
  file name> reproduce from its parent?".
- **FR-010**: The command MUST print one JSON report (plan path, plan sha256, edit count, lanes and sections changed,
  reproduced, step and candidate sha256) and exit 0 when reproduced is true or verification was skipped, 3 otherwise,
  and 2 on a usage error or refusal. A refusal prints `{"error": "scaffold: ..."}` on stderr naming the lane and
  section (or the reason) and writes no file.
- **FR-011**: The command MUST NOT modify P, S or their MIDI files, and MUST NOT write inside any workspace other than
  its own scratch workspace.
- **FR-012**: docs/cli/README.md MUST describe the command, its options, the plan schema with the edit-item fields and
  the allowed kit and mix values.
- **FR-013**: The plan MUST be written once as canonical JSON (through the package's canonical JSON helper), so the
  same parent, step and options give the same plan bytes and sha256.

### Key Entities

- **Step pair**: the parent chart P (with its MIDI) and the step chart S; S is the parent with some existing notes
  changed.
- **Edit item**: one changed note: lane code, section number, 1-based note index within that lane and section, and the
  new values of the changed fields.
- **Scaffolded plan**: an mg.experiment/1 plan with a pinned reference, one choice whose bundle is the edit list, and a
  `$fields` documentation block.
- **Scaffold report**: the JSON printed by the command, including `reproduced`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a step that changes existing notes only, one command produces a plan whose run reproduces the step's
  chart exactly (equal sha256) in 100% of the round-trip test cases.
- **SC-002**: Building a plan for a registered step takes one command instead of the manual extract-and-index work the
  runner check needed (6 obstacles listed); no hand-edited field is needed for the run.
- **SC-003**: Every value outside the allowed kit and mix forms is refused, with the allowed list in the message
  (tested with `none`).
- **SC-004**: Every edit-item and reference field used by the scaffold is described in the plan and in the README
  (checked by the test against a fixed list of field names).

## Assumptions

- Registered steps that only change existing notes are the target. Steps that add or remove notes are refused and
  pointed to lane replace entries (MG-3644), which can express them.
- Allowed kit and mix forms (lead decision, reversible): a 64-hex sha256 (what audio staging records for a registered
  kit and mix) or `symbolic`. The scaffold enforces them; the runner keeps accepting other strings so that existing
  workspaces and running campaigns are not broken mid-run (a runner-side refusal can follow as its own change).
- `track` is left out of the plan (it is optional for the runner); the lead lane code pins the lead.
- The runner's 1-based indices come from `chart-extract --boundary-policy preserve` per lane and section, the same
  reading the runner applies.
- Verification uses the experiment runner in the same package folder, so it inherits QUIET, the pressure wait and the
  4096-edit cap.
