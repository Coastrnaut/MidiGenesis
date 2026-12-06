# Feature Specification: Critique commands

**Feature Branch**: `feat/mg-731-754-critique-cli-docs`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-731 (R6-209). Critique commands: `studio critique run [--critic independent|role] [--revision <id>]`, `studio critique show <id>` and `studio critique list`. The independent critic is the existing deterministic critic; its report is byte-identical across runs and equal to the studio's critique of the same revision. A role critic runs on the mock or replay provider only and returns a staged critique, never a commit. Output carries `diagnostic, not quality` and the critic thresholds used. Tests: core.r6_studio_critique_run, cli.r6_studio_critique."

## Context

Theme T15 (scriptable studio CLI for experiments); informs paper reasons C04-R3 and C06-R1 (moves no claim reason). Split from R6-065 (review finding 14). Experiments that measure critique behaviour need the studio's critique as a scriptable, repeatable command whose output is the same report the studio shows. Later verbs of the same group (`critique check`, `critique counterfactual`, `critique consistency`) are registered by R6-159, R6-161 and R6-162 in their own features and files; this feature owns only `critique run|show|list`.

## Clarifications

### Session 2026-12-06

- Q: What is "the studio's critique of the same revision"? → A: The existing independent critic run on the score of that revision with no intent constraints and no extra context, the same input the studio's reviewer dashboard and the critique-round citation check use, with the default metrics and thresholds (flag threshold 0.15, at most 64 findings).
- Q: Which providers may a role critic use? → A: Only the in-process mock and the replay provider named with `--provider` (the R6-063 selection). Without `--provider` (or with `offline`) the role critic is refused with `studio.critique.provider_required` (exit 7); a local or remote provider is refused with `studio.provider.unavailable_in_cli` (exit 7); nothing is sent and nothing falls back silently.
- Q: What does a role critic change? → A: Nothing in the song. Its measured findings are the offline ones; only the provider's short commentary is added (dropped, with the reason recorded, when it claims listening). The result is a critique record in state `staged`; it never commits a revision.
- Q: Where are critiques kept and what do they hold? → A: For every critique run that is not a dry run, one workspace event `studio.critique.recorded` (payload schema `mg.studio.critique/1`) holding the critique id, critic kind, role, revision, content hash, thresholds, report and provenance label. Never provider transcripts, prompts or credentials. With `--input` (an in-memory song) the record lives only for that run.
- Q: Which exit codes? → A: Only the R6-061 table; a provider failure of a role critic exits 10 and is never resent or sent to another provider.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Run the independent critic on a revision (Priority: P1)

An experiment runner asks for the studio's critique of the head of main or of a named revision and gets the measured findings, the metrics evaluated, the thresholds used and the statement that the report is a diagnostic, not a quality judgement.

**Why this priority**: The core of the feature; critique experiments rely on a repeatable report that equals what the studio shows.

**Independent Test**: `core.r6_studio_critique_run`.

**Acceptance Scenarios**:

1. **Given** a song, **When** `studio critique run --project DIR --json` runs, **Then** it exits 0 and `result` holds `critic: independent`, the revision, `basis: "diagnostic, not quality"`, `thresholds` (flag threshold, max findings, metrics) and the `report` with findings, unknowns and metrics.
2. **Given** the same revision, **When** the command runs twice, **Then** the two `report` values are byte-identical and equal the studio's critique of that revision.
3. **Given** `--revision <id>` of an older revision, **When** it runs, **Then** the report is the critique of that revision, not of the head.
4. **Given** a malformed or unknown revision, **When** it runs, **Then** it exits 2 (`ws.service.revision`, the revision named) and records nothing.

---

### User Story 2 - Run a role critic on a mock or replay provider (Priority: P1)

The runner asks a critic role for its critique with a scripted mock (or a recorded replay). The answer is labelled as mock or replay, costs nothing, and is a staged critique record; the song is unchanged.

**Why this priority**: Role critique experiments must be scriptable without any real model and without any path that changes the song.

**Independent Test**: `core.r6_studio_critique_run`.

**Acceptance Scenarios**:

1. **Given** a song and a mock script with one reply, **When** `studio critique run --critic role --provider mock:<script> --project DIR --json` runs, **Then** it exits 0 with `state: staged`, `provider_class: mock`, `is_mock: true`, `live: false`, `cost_usd: 0`, the commentary of the reply, and the main head unchanged.
2. **Given** no `--provider`, **When** a role critic runs, **Then** it exits 7 (`studio.critique.provider_required`) and nothing is sent or recorded.
3. **Given** a provider whose call fails, **When** a role critic runs, **Then** it exits 10 and nothing is resent or recorded.
4. **Given** a reply that claims to have listened to audio, **When** a role critic runs, **Then** the commentary is dropped and the reason is reported.

---

### User Story 3 - List and show stored critiques (Priority: P2)

The runner lists the critiques of a song and shows one by id.

**Why this priority**: Experiments compare critiques across revisions after the fact.

**Independent Test**: `core.r6_studio_critique_run` and `cli.r6_studio_critique` (through `midigenesis_ws`, a project directory, transcript).

**Acceptance Scenarios**:

1. **Given** two recorded critiques, **When** `studio critique list --json` runs, **Then** it lists both in recording order with id, critic, revision, state and finding count.
2. **Given** a critique id, **When** `studio critique show <id> --json` runs, **Then** it returns the stored record, whose report equals the one printed by the run.
3. **Given** an unknown id, **When** `show` runs, **Then** it exits 2 (`studio.usage.critique`).

### Edge Cases

- `--dry-run`: the critique is computed and printed with `recorded: false`; nothing is stored.
- `--critic` other than `independent` or `role`: exit 2 (`studio.usage.params`, the catalog parameter check that runs before every command).
- `--role` with the independent critic, or `--provider` with the independent critic: exit 2 (the independent critic never consults a provider).
- An empty song: the critic's own error is reported as findings 0 with the critic error in the report; exit 0 (a check that ran).
- A role that is not one of the 20 role profiles: exit 2 (`studio.usage.role`). The default role is `independent_critic`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio critique run`, `studio critique show` and `studio critique list` MUST be registered studio commands with catalog records and `mg.studio.cli/1` envelopes; exit codes only from the R6-061 table.
- **FR-002**: The independent critic MUST run the existing deterministic critic on the score of the addressed revision (head of `--branch`, default main, or `--revision`) with the studio's input (score only) and default thresholds; its `report` MUST be byte-identical across runs and equal to the studio's critique of the same revision.
- **FR-003**: Every run result MUST carry `basis: "diagnostic, not quality"` and `thresholds` (flag threshold, max findings, metric ids).
- **FR-004**: A role critic MUST use only the in-process mock or replay provider selected with `--provider`; without it MUST exit 7 (`studio.critique.provider_required`); a provider failure MUST exit 10 and is never resent or switched.
- **FR-005**: A role critic MUST NOT change the song: its findings are the offline measured ones, only the provider's commentary is added (dropped when it claims listening), and its record has state `staged`; the main head MUST be unchanged.
- **FR-006**: Every non-dry-run critique MUST be stored as one `studio.critique.recorded` workspace event (schema `mg.studio.critique/1`) holding id, critic, role, revision, content hash, thresholds, report and provenance label; never transcripts, prompts or credentials.
- **FR-007**: `critique list [--critic independent|role]` and `critique show <id>` MUST return the stored records in recording order; an unknown id exits 2 (`studio.usage.critique`).
- **FR-008**: Every new command MUST be listed in the command catalog, the studio action audit and the regenerated catalog documents.

### Key Entities

- **Critique record**: id, critic kind (independent or role), role id, revision, content hash, state (`recorded` for the independent critic, `staged` for a role critic), thresholds, report, provenance label (offline, mock, replay), time.
- **Thresholds**: flag threshold, maximum findings, metric ids evaluated.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Two runs of the independent critic on the same revision give byte-identical reports (100%), equal to the studio's critique of that revision.
- **SC-002**: In every role critic run the main head is unchanged (0 commits).
- **SC-003**: Provider calls equal requests started (0 automatic resends), 0 outbound connections, 0 USD.
- **SC-004**: The two named tests pass: `ctest --preset windows-msvc-release -R "^(core\.r6_studio_critique_run|cli\.r6_studio_critique)"`; evidence log: the `cli.r6_studio_critique` transcript (`r6_studio_critique_transcript.txt` in the test binary folder).

## Assumptions

- The thresholds are the critic's defaults; this feature adds no option to change them (experiments that vary thresholds use the lab commands).
- The role critic's commentary request is the critic's existing commentary request; this feature adds no prompt.
- The critique id is derived from the workspace event id of the record, so it is deterministic under `--seed`.
- Privacy: records hold ids, hashes, measured findings, the commentary text and labels only. Nothing is resent automatically and the provider is never switched.
