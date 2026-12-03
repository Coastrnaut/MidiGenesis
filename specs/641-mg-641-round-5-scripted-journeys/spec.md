# Feature Specification: Round 5 scripted journeys

**Feature Branch**: `641-mg-641-round-5-scripted-journeys` (spec directory; work happens on the slot branch
`feat/mg-641-scripted-journeys`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Plan entry MG-641 (dependency MG-640) in docs/round5/round5-plan.md: "Script end-to-end journeys with mocked
providers: brief to plan, lint, compile, metrics, critique, revision, album sequencing and export. Acceptance: Every
journey passes with recorded oracles; mocks are labelled and never counted as real." Lead brief 2026-12-03: no provider
calls and no spend; mocks labelled mock in outputs and evidence; oracles are committed expected files with deterministic
seeds and documented regeneration; journeys use the real public surfaces (command line, MCP protocol, workspace
service), not private shortcuts; test code self-contained (new files plus one include line in tests/CMakeLists.txt).

## Context

Round 5 (MG-612..MG-643) turns the research song and album strategy into product features: specialist roles (MG-614),
theme recurrence (MG-615), whole-melody and song metrics (MG-617, MG-623), gate reasons (MG-618), plan lint (MG-619),
anti-gaming guards (MG-622), refused plan retention (MG-624), the prompt kit with the critic MGL diff (MG-625), MCP
authoring and usability (MG-626, MG-627), the album layer and album metrics (MG-629, MG-630), the two-order judge
(MG-631) and genre presets (MG-635). Each feature has its own checks, but nothing yet walks the whole path a song or an
album takes, stage after stage, and compares the result with a recorded expectation. MG-642 (real song production
check) will spend real provider budget on exactly these stages; MG-641 proves the stages connect, offline and with
labelled mocks, before any money is spent.

Divergence note: the plan's conservative predecessor MG-640 (song and album guide) is not started, and MG-620, MG-621,
MG-628, MG-632..MG-639 are not on main yet. The journeys are built on what main has at df3281c4 and are designed so a
later feature adds a step (or regenerates an oracle) without restructuring them.

## Clarifications

### Session 2026-12-03

Resolved autonomously with reversible documented defaults (owner rule: work autonomously; no questions held). No
owner blocker: the feature spends nothing and contacts no provider. No approval is invented: every "person approval"
in a journey is a labelled test simulation.

- Q: Which program runs the journeys, and at which level? → A: One Qt-free journey program (every preset, including
  core-only) drives the product's MCP protocol handler with the product tool registry, the workspace service over an
  in-memory store, the album service, the song planner and the independent critic; plus one process-level journey that
  runs the real workspace command-line executable (album sequencing and export) in the full (Qt) preset, so the
  command-line surface is covered too.
- Q: What exactly is recorded in an oracle, and what is left out? → A: Stage list, step name, surface, status, refusal
  codes, request counts, prompt ids and versions, mock labels, content hashes (MGL, score, MIDI, export files) and
  metric values rounded to 4 decimals. Left out: identifiers, tokens, time stamps, absolute paths and request digests
  (prompt wording is owned by other features; a prompt change must not break a journey unless the musical result
  changes).
- Q: What happens when a record differs from its oracle? → A: The journey fails, prints the journey, the first
  differing path with both values and the regeneration command, and writes the actual record next to the build for
  review; it never rewrites the committed oracle.
- Q: How are oracles regenerated? → A: One documented command (`--write-oracles <dir>` on the journey program, and
  the same flag on the process journey script); a second run reproduces byte-identical files.
- Q: How is "never counted as real" demonstrated? → A: Three ways: each provider-backed step records the provider's own
  mock flag (taken from the provider, not asserted by the script) and fails when it is false; each record carries
  `mock: true`, `counts_as_real: false` and `evidence_class: "scripted-mock"`; the build-independent oracle checker
  refuses any oracle without them, with a negative self-test.

## User Scenarios & Testing *(mandatory)*

Actors: the lead and the owner reading a scripted, mock-only journey record; engineering agents of later Round 5
features who extend a journey. The "person" and the "model" in each journey are scripted: the person's approvals are
test simulations through the same service calls the studio uses, and every model reply comes from a labelled mock.

### User Story 1 - In-app song journey with a mocked Claude (Priority: P1)

A brief goes to the song planner with a mocked Claude provider; the first reply fails plan lint and the planner sends
exactly one repair turn; the repaired plan is proposed, linted clean and compiled into a candidate on a draft branch;
song metrics are measured; the independent critic (mocked) answers with an MGL diff that the product checks; the
person applies the accepted change, the revised plan is linted, compiled and compared, the person approves it and the
song is exported as MGL text and a Standard MIDI File.

**Why this priority**: This is the full single-song path that MG-642 will run for real; it touches every stage named
in the plan entry except album sequencing.

**Independent Test**: Run the song journey alone; its record lists every stage in order with its status, the mock
labels and the content hashes, and it equals the committed oracle.

**Acceptance Scenarios**:

1. **Given** a brief and a mocked Claude whose first reply has a plan-lint error, **When** the planner runs, **Then**
   two requests are recorded (one repair turn), the outcome is proposed and its provenance says mock.
2. **Given** the proposed plan, **When** it is linted and compiled through the MCP protocol, **Then** lint reports zero
   errors and the candidate awaits the person's approval while the song's main branch is unchanged.
3. **Given** the critic's mocked MGL diff, **When** the product checks it, **Then** the change is accepted (cited facts
   exist, no locked statement touched) and the revised plan compiles into a second candidate.
4. **Given** export is asked before approval, **Then** it is refused and nothing is returned; **after** the simulated
   approval, export returns MGL and MIDI whose hashes equal the oracle.

### User Story 2 - Album journey: sequencing and export (Priority: P1)

The person saves an album (bible and planned tracks); four track plans are linted, each is added as a track (song
version and album revision together), the album is sequenced (preview first, stale apply refused, current apply
stored), the arc is checked, cross-track album metrics are read and the album is exported as one MIDI and one MGL file
per track plus a manifest.

**Why this priority**: Album sequencing and export are named in the acceptance and have no end-to-end check yet.

**Independent Test**: Run the album journey alone; order, arc outcome, metric curves and exported file hashes equal
the oracle.

**Acceptance Scenarios**:

1. **Given** four tracks in a shuffled order, **When** sequencing is previewed, **Then** the proposed order is recorded
   and the album revision is unchanged.
2. **Given** a stale album token, **When** the order is applied, **Then** it is refused and nothing is stored.
3. **Given** the applied order, **When** the album is exported, **Then** the file list and every file hash equal the
   oracle and the manifest hashes match the files.

### User Story 3 - Agent journey over MCP (Priority: P2)

An external assistant (a scripted MOCK client standing in for Claude Code over MCP; not a model) reads the song, lints
an MGL text that has a lint error, fixes it, compiles a candidate, reads metrics and the gate, asks for a diagnosis,
proposes a revision and, after the person's simulated approval, exports the song.

**Why this priority**: The research shows Claude Code over MCP is a main authoring route; this journey proves the
public tool surface carries the whole stage sequence.

**Independent Test**: Run the agent journey alone; the call sequence, statuses and hashes equal the oracle and no call
carries a path argument.

**Acceptance Scenarios**:

1. **Given** an MGL text with a lint error, **When** the client lints it, **Then** the finding is reported with its
   rule code and the fixed text lints clean.
2. **Given** the agent's candidate, **When** export is called before approval, **Then** it is refused.

### User Story 4 - Failure journeys stay honest (Priority: P2)

A mocked local model (Qwen-style, loopback) whose replies stay invalid ends refused with its text kept, and the
person's local repair makes it a proposal without contacting a provider; a mocked provider failure ends the attempt
without a resend and the announced offline fallback plans the song; a stale revision is refused at compile time.

**Why this priority**: Round 4 decisions (announced fallback, no silent switch, no automatic resend) must hold along a
whole journey, not only in unit checks.

**Independent Test**: Run each failure journey alone; refusals, request counts (never more than recorded), the
fallback announcement and the mock labels equal the oracle.

**Acceptance Scenarios**:

1. **Given** two invalid mocked replies, **Then** the attempt is refused after exactly two requests, the kept text is
   available, and the person's repair produces a proposal with zero further requests.
2. **Given** a mocked provider failure, **Then** exactly one request was sent, the outcome is provider_failed, and the
   offline plan is accepted only with a shown announcement.

### Edge Cases

- An oracle file is missing or differs: the journey fails and prints the first differing field and the regeneration
  command; it never rewrites the oracle unless explicitly asked.
- A step result claims a real provider (mock flag false, or a real provider kind without the mock label): the journey
  fails (mock-labelling guard).
- A mocked provider receives more requests than its script has replies: the journey fails (no hidden resend).
- An engine or prompt change in a later feature changes a hash: the oracle differs; the regeneration command updates it
  in one step and the reviewer sees the diff.
- Temporary folders are removed after each journey; a failing journey leaves no files in the repository.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The suite MUST contain at least these journeys: song with mocked Claude (US1), album (US2), agent over MCP
  (US3), refused-and-repaired local plan and provider failure with offline fallback (US4).
- **FR-002**: Together the journeys MUST cover the stages brief-to-plan, lint, compile, metrics, critique, revision,
  album sequencing and export; each journey record names the stages it covers.
- **FR-003**: Every step MUST go through a public product surface: the workspace service (as the studio uses it), the
  MCP protocol handler with the product's tool registry, the album service, the planner and critic role entry points,
  or the command-line executables. No step reads or writes the store directly.
- **FR-004**: Every model reply MUST come from a labelled mock provider; every provider-backed step records its
  provider label with mock true; every journey record carries `mock: true` and `counts_as_real: false`.
- **FR-005**: Each journey MUST produce a canonical record (stages, step names, surfaces, statuses, refusal codes,
  request counts, mock labels, content hashes, rounded metric values) and compare it with a committed oracle file.
- **FR-006**: Records MUST be deterministic: fixed seeds, fixed clocks, no time stamps, random identifiers or absolute
  paths in the record; metric values rounded to 4 decimals; request digests left out (prompt ids and versions kept).
- **FR-007**: The oracles MUST be regenerable with one documented command; regeneration is never automatic.
- **FR-008**: A build-independent checker MUST verify the committed oracles: every journey present, all required stages
  covered across the suite, mock labelling present, no record counting a mock as real, no user-profile path; with a
  negative self-test that detects each defect class.
- **FR-009**: Person approvals in a journey MUST be marked as test simulations of the person's studio action.
- **FR-010**: Journeys MUST never open a network connection or send to a real provider; the suite runs offline.
- **FR-012**: A process-level journey MUST run the real workspace command-line executable for album sequencing and
  export (full preset) and compare its export file names and hashes with a committed oracle.
- **FR-013**: On an oracle difference the journey MUST print the first differing path, both values and the
  regeneration command, and write the actual record to the build folder; it MUST NOT modify committed files.
- **FR-014**: Lock and revision invariants MUST hold along the journeys: a compile against a stale song token and a
  sequence apply against a stale album token are refused with nothing stored (revision or album token compared before
  and after); the song's main branch stays unchanged until the simulated person approval; no MCP call approves,
  merges or changes locks.
- **FR-011**: The journeys MUST be extensible: a later feature adds a step to an existing journey or a new journey
  without changing the others; the documentation lists which pending feature extends which journey.

### Non-functional Requirements

- **NFR-001**: The Qt-free journeys run in every preset, including the core-only preset; total run time under
  60 seconds on the build host.
- **NFR-002**: Existing tests and fixture hashes are unchanged; the only shared-file edit is one include line in
  tests/CMakeLists.txt.
- **NFR-003**: Failure output names the journey, the step and the first differing oracle field.
- **NFR-004**: Keyboard access: no user interface is added; the studio's keyboard-only journeys stay with MG-539 and
  MG-568 and are not re-recorded here.
- **NFR-005**: Evidence: red-phase log, build and test logs and the source revision are stored under
  .autonomy/evidence/MG-641/; the in-process journeys use an in-memory store (durability of the SQLite store is
  exercised by the process journey and by the existing workspace tests).

### Non-goals

- No real provider run (that is MG-642, blocked on an owner spend cap).
- No musical-quality judgement, listening claim or usability result; the journeys are scripted, not user research.
- No new product behaviour; when a stage has no product surface, the journey records it as a scripted person action.

### Key Entities

- **Journey**: id, title, user story, stages covered, ordered steps.
- **Step**: name, surface (service, mcp, album, planner, critic, cli), status, observations.
- **Oracle**: the committed canonical record of one journey.
- **Mock label**: provider name, kind, mock flag; journey-level `mock` and `counts_as_real`.

### Data ownership

The journeys own only their fixtures and oracles under tests/; the workspace data they create lives in memory or in a
temporary folder and is discarded. Product data formats are owned by their features and are only read.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of journeys pass against their committed oracles: the five in-process journeys in the Release and
  core-only presets, the process journey in the full (Release) preset.
- **SC-002**: The eight named stages are each covered by at least one journey (8 of 8).
- **SC-003**: 0 journey records count a mock as real; every provider-backed step carries a mock label.
- **SC-004**: The oracle checker's self-test detects 100% of its seeded defect classes.
- **SC-005**: Regenerating all oracles takes one command and reproduces byte-identical files on a second run.

## Assumptions

- Main at df3281c4 provides the surfaces listed in FR-003; later Round 5 features that change engines, prompts or
  metrics will change hashes and regenerate the affected oracles in their own commits.
- The album journey uses the MG-629 album fixtures (project-authored, original) rather than four planner runs.
- The critic's diff is applied by the scripted person (the product checks diffs but leaves applying them to the
  person); MG-637 (plan directive realization) may later add a product step here.
