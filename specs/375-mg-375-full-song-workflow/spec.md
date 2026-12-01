# Feature Specification: MG-375 Full song workflow

**Feature Branch**: `worktree-agent-a92e01ab83dc5c509` (spec directory `375-mg-375-full-song-workflow`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-375 Full song workflow (AMENDED): Compose a five-minute seven-track study with selected
providers and stages; preserve section boundaries; run plan-only and curated MCP tool-use variants and compare them on
symbolic metrics, repair turns, calls and cost. Acceptance: offline full run and mock provider run; real provider only
with an approved budget (record the real run as owner-approval pending, MG-375 real gate; no real provider call)."

**Design basis**: autocreator.md section 6 (durable task DAG: lead plan -> foundation -> independent track/section
tasks -> orchestration -> validation and critique -> bounded revision -> user approval; provider per role; owner
amendment 2026-12-01: "Benefit is a hypothesis until measured: MG-375 compares plan-only with tool-use variants on
symbolic metrics, repair turns, calls and cost"), constitution "seven-track five-minute reference composition
fixture". Builds on MG-060 (song engine and the five-minute reference specification), MG-358 (task DAG), MG-362
(ingestion), MG-363 (candidates), MG-373 (parallel batches, shared budget), MG-374 (critique loop), MG-174 (tool loop).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. Owner
blocker recorded: the REAL provider run needs an owner-approved budget (MG-375 real gate); not performed.

- Q: How is the empty starting song created? → A: The plan stage commits a skeleton to a draft branch (the reference
  request's tempo, key, meter, sections, chords and seven empty tracks); every later stage works on draft branches;
  main changes only by the person's approval of the final draft.
- Q: What do the mock providers know? → A: They are scripted: they answer each role request from the offline engine's
  material for that window (so the two variants can be compared on identical musical input), and inject a
  deterministic error (a note outside the window) for a fixed subset of windows on the first attempt to exercise
  repair turns. Identical scripts for both variants; only the tool turns differ.
- Q: What does the tool-use variant offer? → A: The three read-only MG-374 evaluation tools (metrics, diagnose, compare)
  bound to the stage's base draft; each role makes its tool calls before answering. No write tools.
- Q: How is cost estimated? → A: Reported tokens x an illustrative mock price (1 micro-unit per token), labelled
  "illustrative estimate for mock tokens"; no real price list is used.
- Q: Does the review stage change the music? → A: It runs one bounded MG-374 critique loop (at most 2 rounds) on the
  final draft; kept rounds produce a separate candidate, the final draft for approval is the orchestration-stage draft
  unless the person chooses the critique candidate.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A whole five-minute song is composed in stages and stays reviewable (Priority: P1)

The musician asks for a full study: about five minutes, seven tracks (drums, bass, piano, lead, strings, pad,
arpeggio), a fixed section plan (intro 16 bars, build 32, theme 32, breakdown 16, climax 48, outro 16). MidiGenesis
plans the song, then fills it stage by stage: foundation (piano harmony and lead), rhythm section (bass and drums),
orchestration (strings, pad, arpeggio), then a measured review and a bounded critique. Each stage's independent
tasks run in parallel; every result is validated and stored before it is used; each stage produces a reviewable
draft. The accepted song is untouched until the musician approves the final draft. Section boundaries are preserved:
every note of every task lies inside its section, and the final draft has exactly the planned sections.

**Why this priority**: This is the product's main journey: a full song from a brief, with every step durable.

**Independent Test**: Run the workflow offline (native engine only): the final draft has 7 tracks, 160 bars, about 300
seconds, the planned sections, every note inside its own section window, and the main version is unchanged until the
person approves; after approval main equals the final draft.

**Acceptance Scenarios**:

1. **Given** the offline variant, **When** the workflow runs, **Then** all stages complete, the final draft has 7
   tracks, 160 bars and sections 16/32/32/16/48/16, and no task's notes cross a section boundary.
2. **Given** a completed run, **When** the musician approves the final draft, **Then** main becomes exactly that
   draft; before approval main is unchanged.
3. **Given** a stage with a failed or quarantined task, **When** the stage finishes, **Then** the failure is reported
   and the other tasks of the stage are kept.

---

### User Story 2 - Plan-only versus tool-use is measured, not assumed (Priority: P1)

The owner wants to know whether offering the curated tools to the roles helps. The workflow runs the same study in
two provider variants: plan-only (each role answers in one request) and curated tool-use (each role may call the
read-only evaluation tools before answering). Both are compared on the final symbolic metrics, the number of repair
turns (re-asks after a rejected answer), provider calls, tokens and estimated cost. Without an approved budget these
variants run only with scripted mock providers, and the report says plainly that the numbers describe the mocks, not
real models.

**Independent Test**: Run both mock variants: the report lists, per variant, calls, tokens, repair turns, cost and
the metric vector, and the comparison's deltas; the mock label and "real run: owner approval pending" are present.

**Acceptance Scenarios**:

1. **Given** the two mock variants, **When** both run, **Then** a comparison lists metric deltas, repair turns, calls,
   tokens and cost for each, and states that mocks were used.
2. **Given** a mock answer that violates its section scope, **When** it is ingested, **Then** it is rejected and the
   role is asked again (a repair turn), at most a bounded number of times.
3. **Given** the tool-use variant, **When** a role calls tools, **Then** every tool turn is a counted call within the
   shared budget and at most 20 read-only tools are offered.

---

### User Story 3 - No real provider without an approved budget (Priority: P1)

A real Claude or Qwen run costs money or local resources and needs the owner's approved budget. Without it, the
workflow does not contact any real provider, and the evidence records the real run as pending owner approval.

**Independent Test**: The report and evidence carry "real provider run: pending owner approval (MG-375 real gate)";
no real adapter is constructed by the workflow or its tests.

### Edge Cases

- A task's answer is invalid after the last repair: the task is reported failed; the stage continues.
- The shared budget runs out mid-stage: remaining tasks are reported budget exhausted; nothing more is sent.
- A note at a window edge: windows are whole bars inside a section; notes are assigned by onset.
- The main version changes during the run: stage drafts keep their own base; the final approval is refused as stale.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The workflow MUST compose the seven-track, 160-bar, about-300-second study with sections
  16/32/32/16/48/16 in stages: plan, foundation, rhythm section, orchestration, review (critique).
- **FR-002**: Each stage MUST run its independent tasks as one parallel batch over the previous stage's draft and store
  every accepted result before use; stage drafts and the final draft are draft branches, never main.
- **FR-003**: Every task MUST be scoped to one track and a whole-bar window inside one section; results outside the
  window MUST be rejected; the final draft MUST contain exactly the planned sections.
- **FR-004**: Provider selection MUST be per run variant: offline (native engine), plan-only provider, or curated
  tool-use provider (at most 20 read-only tools); rejected answers MUST be repaired by re-asking at most a configured
  number of times (default 2).
- **FR-005**: The run report MUST state, per variant: stages and their outcomes, final draft identity, tracks, bars,
  duration, section check, provider calls, tool calls, repair turns, tokens, estimated cost (labelled an estimate) and
  the final symbolic metric vector; a comparison of two reports MUST list metric deltas and the differences in calls,
  repair turns, tokens and cost.
- **FR-006**: Reports MUST label mock providers as mocks and MUST NOT present mock numbers as model results; the real
  provider run MUST be recorded as pending owner approval unless an approved budget is given (not in this feature).
- **FR-007**: All provider calls MUST go through the shared budget (MG-373); nothing is sent once it is exhausted.
- **FR-008**: The person's approval MUST be the only way the final draft reaches main.

### Key Entities

- **Workflow variant**: offline, mock plan-only, mock tool-use (real: pending approval).
- **Stage report**: name, jobs, merged, conflicts, quarantined, failed, budget exhausted, draft identity.
- **Run report**: as FR-005.
- **Variant comparison**: metric deltas and resource differences.

### Non-goals

- No GUI; no real provider; no claim that tool use improves music (the comparison only measures).

## Success Criteria *(mandatory)*

- **SC-001**: Offline run: 7 tracks, 160 bars, duration within 1 second of 300, 6 sections as planned, 0 notes outside
  their task window.
- **SC-002**: Both mock variants complete and their reports carry calls, tool calls, repair turns, tokens, cost and
  metrics; the comparison has one row per metric.
- **SC-003**: 0 real provider calls; the real run is recorded as pending owner approval.
- **SC-004**: Main is unchanged until approval and equals the final draft after it.

## Assumptions

- The native "offline engine" is the MG-060 song engine with the reference request (progressive trance, 128 BPM,
  D minor, seed 2026, seven roles); role tasks transfer its material window by window (deterministic).
- Mock providers answer from the same engine output (scripted), with a deterministic error schedule that triggers
  repairs; mock cost uses an illustrative token price, labelled as such.
- Windows are 8 bars (all section lengths are multiples of 8), keeping each answer within the MG-362 patch bound.
