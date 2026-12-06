# Feature Specification: Recurrence ceilings and guards on campaigns

**Feature Branch**: `feat/mg-669-originality-screen` (group branch; lead rule 2026-12-05: about 5 related features per slot branch)

**Created**: 2026-12-05

**Status**: Draft

**Input**: MG-671 (R6-012), theme T7 (Plan-field realisation and seams); Spec Kit prompts docs/lab/round6/prompts.md#r6-012.
Predecessors MG-644, MG-659 (both pass). Paper reasons C17-R2 (a recurrence target should carry an upper bound) and
C13-R3. Research use: the guarded vs unguarded campaign arm of E10 (RP-169 U5, docs/lab/eng-support/cli-scriptability.md).

## Clarifications

### Session 2026-12-05

- Q: Where does the default ceiling come from? → A: From the plan's THEME declaration; none declared means no ceiling
  and a note. Applied: the campaign's (or job's) `theme.recurrenceCeiling`; absent gives `ceiling: null` and the note
  "no recurrence ceiling declared" (FR-001, Edge Cases).
- Q: What happens when a candidate fails a guard? → A: Reject and record; no silent repair. Applied: FR-003, FR-005,
  FR-006 (rejected candidates are listed in `flagged[]`; a job with no passing candidate fails rather than falling back).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD (FR-009).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A guarded campaign never selects a candidate over the recurrence ceiling (Priority: P1)

A person or agent runs an unattended composition campaign (plain or staged) whose plan declares an upper bound on exact
recurrence. While the search runs, every candidate that repeats material above that bound, or that breaks a hard
melody guard, is flagged and can never become the job's selected result. The flagged candidates are listed in the
job's JSON so nothing is dropped silently.

**Why this priority**: search optimises a composite score that can reward repetition; without a ceiling it can exceed
the declared recurrence without anyone noticing (C17-R2).

**Independent Test**: run seeded campaigns whose plan declares a ceiling that some candidates exceed; the selected
candidate of each job is at or below the ceiling and the flagged list names the rejected evaluations with their
measured recurrence and reasons.

**Acceptance Scenarios**:

1. **Given** a campaign whose plan declares a recurrence ceiling, **When** a candidate's exact recurrence is above it,
   **Then** the candidate is flagged with reason `recurrence_over_ceiling`, its measured value and the ceiling, and it is
   not selected.
2. **Given** the same campaign, **When** the job finishes, **Then** the selected candidate's exact recurrence is at or
   below the ceiling (or unknown, with a note), and the job JSON reports `selected`, `ceiling` and `flagged[]`.
3. **Given** a candidate that breaks a hard melody guard (the same bands the MCP evolution tools apply), **When** it is
   evaluated in a guarded campaign, **Then** it is flagged with that guard's code and not selected.
4. **Given** a staged campaign with a declared ceiling, **When** its evolve and refine stages run, **Then** the same
   check applies to every candidate of both stages, and a job whose final result is still flagged ends `failed` with
   failure `guard_rejected` and is not a finalist.
5. **Given** a guarded campaign job in which every candidate is flagged, **When** it finishes, **Then** the job fails
   with a message saying no candidate passed the guards (no silent repair, no fallback selection).

### User Story 2 - The unguarded arm is available and labelled (Priority: P1)

An experiment runner compares guarded and unguarded campaigns (E10). The legacy `midigenesis campaign` command takes
`--guard on|off`; `on` is the default and equals giving no flag; `off` selects without the guards and the job JSON
says so, while still listing which candidates would have been flagged.

**Independent Test**: run the same small campaign three times (no flag, `--guard on`, `--guard off`); the first two give
identical selected results and JSON; the third reports guard state `off` and records (does not reject) flagged
candidates.

**Acceptance Scenarios**:

1. **Given** a campaign file, **When** it runs with `--guard off`, **Then** every job JSON states guard `off` and its
   flagged entries say `recorded` instead of `rejected`.
2. **Given** the same file, **When** it runs with `--guard on` and with no flag, **Then** the selected candidates' MIDI
   hashes and the job JSON guard blocks are identical.
3. **Given** `--guard` with a value other than `on` or `off`, **When** the command runs, **Then** it exits 2 (usage)
   naming the option.
4. **Given** `--guard` together with `--resume`, **When** the command runs, **Then** it exits 2 (usage): the guard state
   is part of the stored campaign and cannot change on resume.

### Edge Cases

- No ceiling declared: no recurrence ceiling applies, the job JSON says `ceiling: null` with the note "no recurrence
  ceiling declared"; hard melody guards still apply when the guard is on.
- Melody line shorter than the window: exact recurrence is unknown; it never triggers the ceiling and the JSON says so.
- A job declares its own ceiling: it overrides the campaign's for that job.
- A ceiling outside 0..1 or not a number: the campaign file is refused as invalid (exit 5 for validation, as today).
- Existing campaign files without the new fields keep their configuration hash, so their checkpoints still resume.
- Very many flagged candidates: the JSON lists the first 64 in evaluation order and gives the total count.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A campaign plan (campaign level, overridable per job) MUST be able to declare a recurrence ceiling in 0..1
  under a `theme` declaration; none declared means no ceiling and a note in the JSON.
- **FR-002**: Exact recurrence MUST be measured on the song's melody line (the line every melody metric uses) as the
  share of 4-note windows, compared on exact pitch and on onset gaps with every onset snapped to the nearest
  sixteenth note (no transposition; durations are not compared, because performance timing and gate vary by design), that occur more than
  once; fewer than 4 notes means unknown.
- **FR-003**: With the guard on (default), every candidate evaluated by a plain campaign and by the evolve and refine
  stages of a staged campaign MUST be checked against the ceiling and the hard song-scope melody guard bands; a failing
  candidate is flagged and rejected (it can never be selected); nothing is repaired.
- **FR-004**: With the guard off, no candidate is rejected by these checks, and the JSON MUST state the guard state and
  record the candidates that would have been flagged as `recorded`.
- **FR-005**: Each job JSON MUST contain a guard block with: state (`on`|`off`), guard version, `ceiling` (number or
  null) with its source (`job`, `campaign` or `none`), `selected` (candidate id, exact recurrence or unknown, over
  ceiling yes/no), `flagged[]` (evaluation index, exact recurrence, codes, action `rejected`|`recorded`; at most 64) and
  the flagged total.
- **FR-006**: A guarded plain-campaign job whose best candidate is still flagged MUST fail (`campaign.job_failed`, exit
  6) with a message saying no candidate passed the guards; a staged job whose final result is flagged MUST end `failed`
  with failure `guard_rejected`.
- **FR-007**: `midigenesis campaign` MUST accept `--guard on|off` for a new run (default on); an invalid value, or the
  flag with `--resume`, is a usage error (exit 2).
- **FR-008**: Campaign files without the new fields MUST keep their configuration hash; guard off and a declared
  ceiling are stored in the campaign configuration so a resume uses the same guard state.
- **FR-009**: Offline only, zero outbound connections, 0 USD; the evolution code stays Qt-free; results stay
  deterministic for a fixed configuration and seed (resume equals an uninterrupted run).

### Key Entities

- **Theme declaration**: optional `theme` object on the campaign and on a job, holding `recurrenceCeiling` (0..1).
- **Guard block** (per job result): state, version, ceiling, ceiling source, note, selected, flagged[], flagged total.
- **Flagged entry**: evaluation index (order of evaluation in the job), exact recurrence (or unknown), codes
  (`evolve.guard.recurrence_over_ceiling` and melody guard codes), action: `rejected` (guard on: the candidate was
  excluded from selection) or `recorded` (guard off: listed only, still selectable).

## Success Criteria *(mandatory)*

- **SC-001**: In the seeded test campaigns with a ceiling that some candidates exceed, 0 guarded jobs select a candidate
  over the ceiling, and at least 1 candidate is flagged per such job.
- **SC-002**: `--guard on` and no flag give identical selected-candidate hashes on the same campaign (2 of 2 runs).
- **SC-003**: `--guard off` reports state `off` in 100% of job JSON files and rejects 0 candidates.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(core\.r6_recurrence_ceiling|core\.r6_campaign_guards|cli\.r6_campaign_guard_flag)"`
  lists 3 tests and all pass; the existing campaign and staged campaign tests stay green.

## Assumptions

- The campaign "plan" is the campaign configuration: campaigns compose from compose requests, not MGL plans, so the
  THEME declaration of the clarification is the campaign's `theme` object (reversible lead decision).
- The hard guards reused are the song-scope reject bands of the MG-622 melody guards (mg.melody_guards.v1); its guard
  objectives are not added to campaign scores, because campaigns score with a weight profile and changing the score
  would change unguarded results too.
- An old checkpoint resumed after this change runs its remaining jobs guarded (default on); this is stated in the
  report notes; a resume within one version stays identical to an uninterrupted run.
