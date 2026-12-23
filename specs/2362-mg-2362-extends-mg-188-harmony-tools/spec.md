# Feature Specification: Cadence judged on the ensemble and previewed against the section harmony (MG-2362)

**Feature Branch**: `feat/spec-ahead-5` (spec directory `2362-mg-2362-extends-mg-188-harmony-tools`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2362 (R8-089; units CX008-0075, CX016-0115), a rule-8 addition to the passed MG-188 harmony tools, started
under owner decisions 311 and 323 (group R7-G061, evaluation). AC-1: judge the cadence on the combined ensemble voicing
@ diagnose output. AC-2: preview a cadence change against the section harmony @ candidate preview.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Which sections does a revision touch? → A: Every section whose `harmony` names the revised harmony, in song
  order, each listed once; sections with another or no harmony are not listed.
- Q: Where is the planned cadence read? → A: From the chord track of the project score (before) and of the candidate
  score (after): the roman numerals of the last two chord events starting inside the section, classified with the
  MG-188 cadence rule (the one `harmony.cadence` reports as `formed`); fewer than two chords gives "none". With a goal
  `AT bar`, the last two chord events up to the end of that bar of the section.
- Q: Where is the ensemble cadence read? → A: The MG-1985 section-cadence reading (key in force) on the project score
  (before) and the candidate score (after); its subtype is mapped for `agrees`: PAC and IAC = authentic, HC = half,
  PC = plagal, DC = deceptive, none = none; unknown never agrees.
- Q: Does preview still validate the revision? → A: Yes: lock refusals and the transaction run as without preview; the
  transaction's result is kept in memory only and no candidate is stored.
- Q: When does the "notes unchanged" note appear? → A: When the candidate score's notes are identical to the project
  score's notes (only chord events changed); the note is a string in the row, `notes_changed` false.

## Background

MG-188's harmony tools plan and revise harmony as roman numerals and chord symbols. `harmony.cadence` reports the cadence
"formed" by the last two planned numerals, and `harmony.apply` revises bars of a plan harmony into a workspace candidate
and returns only the number of chords changed. Nothing tells the caller (an MCP client such as Claude Code, or the
in-app agent) which cadence the song's parts actually play together at a section end, nor whether a revision still meets
the cadence the section's harmony declares (`CADENCE <type> [AT bar]` in MGL). The MG-1985 section-cadence reading
already judges each section end on all pitched parts together, in the key in force; this feature reports it from the
harmony tools. The frozen MG-753 cadence checkers are not used or changed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The cadence the ensemble plays (Priority: P1)

A caller revises the last bar of a section with `harmony.apply` and sees, for every section the revision touches, the
cadence the combined parts play at its end before and after the revision (subtype PAC, IAC, HC, DC, PC, none or
unknown, with the reason when unknown), beside the cadence the planned chords spell.

**Why this priority**: AC-1. A plan can spell V-I while the parts, read together, end on something else.

**Independent Test**: a planted project whose chord track ends section A on V-I while its bass and pad play IV then V
over the last two beats (a half cadence in the notes): `ensemble.before` is HC, `planned.before` is authentic, and `agrees.before` is false.

**Acceptance Scenarios**:

1. **Given** the planted project, **When** `harmony.apply` revises bar 3 of section A, **Then** the result lists section
   A with `planned` {before: authentic, after: <the revision's cadence>} and `ensemble` {before: HC, after: HC}.
2. **Given** a revision that changes only plan chords, **Then** the ensemble reading is made on the candidate's notes as
   they are, and the result says when the notes did not change ("notes unchanged: regenerate to hear the revision").
3. **Given** a section end in silence, **Then** the ensemble subtype is unknown with reason "silent".

---

### User Story 2 - Preview a cadence change against the section harmony (Priority: P1)

A caller previews a revision and sees, per touched section, the cadence goal its harmony declares, the planned cadence
before and after the revision, and whether the goal is still met, without creating a candidate when they ask for a
preview only.

**Why this priority**: AC-2.

**Independent Test**: a planted four-bar section playing a six-bar harmony `I | IV | V | I | V | I` that declares
`CADENCE authentic` (checked by MGL at harmony bars 5-6); revising the section's last bar from I to vi gives `goal`
authentic, `planned.after` deceptive, `goal_met.after` false. A revision that breaks the plan's own cadence bar is an
invalid plan (`mgl.harm.cadence_mismatch`) and is refused in preview exactly as without it (FR-003).
(Corrected 2026-12-22 during implement: with roman numerals MGL refuses a plan whose cadence bar contradicts its goal,
so `goal_met` false is only reachable where the section's ending is not the harmony's cadence bar.)

**Acceptance Scenarios**:

1. **Given** the planted plan, **When** the revision is previewed, **Then** the preview reports goal authentic, before
   authentic (met), after deceptive (not met).
2. **Given** `preview: true`, **Then** no candidate is created and the workspace is unchanged; the result has no
   `candidate_id`.
3. **Given** a harmony with no declared cadence, **Then** `goal` is null and `goal_met` is null.
4. **Given** a cadence goal with `AT bar`, **Then** the planned cadence is read at that bar's last two chords.

### Edge Cases

- A harmony with several `CADENCE` goals: the last one declared is the section's goal.
- A revision on a locked bar is refused before any preview (unchanged MG-188 behaviour, `mcp.harmony.locked_bar`).
- A harmony used by several sections: every section whose last bar falls in a revised bar's span is listed once, in
  song order.
- At most 64 sections are listed (the revision limit); a larger plan lists the first 64 and says "truncated".
- Without a stored cadence result in an old candidate, nothing is replayed differently: the new fields only appear in
  new tool results; stored projects and candidates are unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `harmony.apply` MUST add a `cadence` list: per touched section its name, last bar, `planned`
  {before, after} (the cadence spelled by the roman numerals of the section's last two chord events), `ensemble` {before, after, reason} (the MG-1985
  section-cadence reading on all pitched parts together) and `agrees` {before, after} and `notes_changed`.
- **FR-002**: The list MUST add `goal` (declared cadence type or null) and `goal_met` {before, after} (null without a goal).
- **FR-003**: `harmony.apply` MUST accept `preview` (default false); with it no candidate is created and the result
  carries `preview: true`, `project_id`, `base_revision`, `chords_changed`, `cadence`, `truncated`, `cadence_note` and
  `provenance`, and no `candidate_id` or `revision` (contracts/harmony-apply-cadence.md); a transaction error is refused
  exactly as without preview.
- **FR-004**: Existing result fields, refusals and the transaction stay unchanged; the new fields are additive.
- **FR-005**: No metric value, registry row or CHART input changes; nothing here is a quality judgement, and the result
  says the cadence readings are descriptive.
- **FR-006**: Offline and deterministic; tests use planted projects only.

### Key Entities

- **Section cadence row**: section, last bar, planned, ensemble, agrees, goal, goal_met.

## Success Criteria *(mandatory)*

- **SC-001**: Both planted cases give exactly the expected rows; with MG-188 behaviour the tests fail.
- **SC-002**: Existing harmony tool tests pass unchanged.

## Assumptions

- "Diagnose output" is read as the harmony tool's result returned to the MCP client (Claude Code reaches it over the
  stdio MCP server); no separate CLI command is added.
- Size about 2.5 h; no split needed (AC-1 and AC-2 share the section walk).
