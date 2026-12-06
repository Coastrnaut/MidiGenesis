# Feature Specification: Headless AI song flow command

**Feature Branch**: `feat/mg-696-819-headless-flows`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-696 (R6-064) Headless AI song flow command. Why: theme T15 (Scriptable studio CLI for experiments); informs paper reasons C01-R3, C03-R4, C20-R4 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: the AI-first song flow runs headless with the same steps and announcements as the studio (C01-R3), and every step leaves a recorded plan and revision (C03-R4, C20-R4). Basis: Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285 (record intermediate results and random seeds). Acceptance scenarios: with the mock provider a brief reaches each `--until` step with the same plan text and revision content hash as the studio flow on the same seed; offline mode produces a song with `fallback.used=false` and no provider object; a mock failure stops with exit 10 and `fallback` stated; nothing is approved without `--approve`. Failure that must be detectable: the CLI and studio flows give different plans or revisions for the same mock script and seed, a fallback is silent, or a song is approved without the flag."

## Clarifications

### Session 2026-12-05

- Q: Which providers do the tests call? → A: None beyond the in-process mock (R6-032 scripted mock, selected with the
  MG-685 provider spec `mock:<script>`) and replay (`replay:<audit>`) providers; zero outbound connections; a provider
  failure exits 10 and never falls back silently. (FR-006, FR-007.)
- Q: Is a generated song promoted automatically? → A: No; the flow works on a draft branch and promotion stays an explicit
  `studio branch promote` (R6-068). Asking for `--until generate` (or later) adopts the reviewed plan, as the studio's
  "approve plan and generate" action does; `--approve` approves step 5 only (the generated proposals on the draft); it
  never touches main. (FR-005.)
- Q: What is the brief format? → A: The R6-004 JSON sidecar fields (tempo, metre, key, length, sections) plus the prose
  text; the brief is validated before any step and an invalid brief exits 4 (parse) or 5 (validation) with nothing
  saved. (FR-002.)
- Q: How does a stopped run resume? → A: `studio song create --resume` continues from the saved step; an uncertain
  request (sent, outcome unknown) is never resent: the command exits 7 (`studio.song.uncertain`) unless
  `--abandon-uncertain` is given, which records the uncertain request as abandoned in the result and the manifest and
  continues without resending (the scripted default for experiments). (FR-008.)
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD. (FR-007.)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Run the AI song flow headless, step by step (Priority: P1)

An experiment runner gives a brief and runs `studio song create --brief brief.json --provider mock:<script> --until
<step>` against a song project. The command walks the studio's AI song flow (brief, plan, review, generate, approve) on
the flow's draft branch and stops after the named step, printing the step reached, the plan text and its hash, the
revision and content hash, and the provider labels.

**Why this priority**: C01-R3 and C20-R4 need the AI-first flow to be scriptable with the same steps as the studio.

**Independent Test**: `core.r6_studio_song_flow` drives each `--until` value with the mock provider on in-memory songs
and compares the plan text and revision content hash with the studio's own Qt-free flow calls on an identical copy
(same seed, same mock script).

**Acceptance Scenarios**:

1. **Given** a valid brief and a mock script, **When** the runner calls `song create --until brief`, **Then** it exits 0,
   the brief is saved in the song (brief hash reported), no provider is called and `result.step` is `brief`.
2. **Given** the same, **When** `--until plan`, **Then** the prompt and assignment are saved before the one mock request,
   the plan attempt is stored, and `result.plan.text_sha256` equals the plan text hash the studio flow stores for the
   same brief, mock script and seed.
3. **Given** the same, **When** `--until review`, **Then** the reviewed plan (the brief's values where the plan diverged,
   each divergence named in `result.plan.divergences`) is checked as a generation plan and reported; nothing is generated.
4. **Given** the same, **When** `--until generate`, **Then** the song is generated on the flow's draft branch and
   `result.revision.content_hash` equals the content hash the studio flow's Qt-free generation produces for the same
   plan and seed.
5. **Given** the same, **When** `--until approve` without `--approve`, **Then** the command stops before approval with
   `result.outcome` `awaiting_approval`, exit 0, and nothing is approved; with `--approve` the approval is recorded as the
   person's decision, flag included; main is never changed.
6. **Given** a song at any saved step, **When** `studio song status` runs, **Then** it reports the step, the plan text
   hash and the draft branch's revision and content hash, writes nothing and contacts nothing.

---

### User Story 2 - Offline by default, fallback always announced (Priority: P1)

Without `--provider` the flow runs offline: the plan comes from the offline planner and the song from the offline
engines; the result has `fallback.used` false and no `provider` object. When a selected provider fails, the run stops
with exit 10 and `fallback` states what happened; it never switches to the offline planner or another provider by
itself.

**Why this priority**: the constitution forbids silent fallback (C12-R3 lineage, CLAUDE.md offline rules).

**Independent Test**: `core.r6_studio_song_fallback_announced`.

**Acceptance Scenarios**:

1. **Given** no `--provider`, **When** `song create --until generate` runs, **Then** it exits 0 with `fallback.used` false,
   no `provider` key, and a generated song.
2. **Given** a mock script with a scheduled timeout (or refusal, malformed reply, uncertain delivery), **When** `song
   create --until plan` runs, **Then** it exits 10 with `studio.provider.<failure>`, `result.fallback` `{used: false,
   reason: <the failure>}`, exactly one provider call, no resend and no plan from another source. An uncertain delivery
   leaves the attempt uncertain; a later `--resume` follows US3 scenario 2.
3. **Given** the same failure and `--fallback offline`, **When** it runs, **Then** the offline plan is used and
   `fallback` is `{used: true, reason: <the failure>}` in the result and in the stored plan provenance, exit 0.
4. **Given** a selected mock or replay provider without recorded consent or without an open budget session, **When** the
   flow would call it, **Then** it exits 8 or 9 before anything is sent (the MG-685 rules).

---

### User Story 3 - Resume without resending (Priority: P2)

A run stopped at a step (by `--until`, a failure or a kill) continues with `--resume` from the saved step.

**Independent Test**: `cli.r6_studio_song` through `midigenesis_ws` on a temporary project: stop at each step, resume to
the end, compare with a straight run; an uncertain request is refused without `--abandon-uncertain`.

**Acceptance Scenarios**:

1. **Given** a run stopped at `plan`, **When** `song create --resume --until generate` runs, **Then** it continues from
   review and the final content hash equals the straight run's.
2. **Given** a stored request with an uncertain outcome, **When** `--resume` runs, **Then** it exits 7
   (`studio.song.uncertain`) and nothing is sent; with `--abandon-uncertain` the request is recorded as abandoned and the
   flow continues with a new, recorded request.

### Edge Cases

- Brief file missing (3), not JSON (4), fields out of range or sections not summing to the length (5): nothing saved.
- `--until` value unknown: exit 2.
- `--approve` with `--until` before approve: exit 2 (`studio.usage.approve`).
- `local:` or `claude:` provider specs: exit 7 (`studio.provider.unavailable_in_cli`, MG-685).
- `--input FILE` (in-memory) runs are allowed for every step; nothing persists.
- `--dry-run` on a project: runs on the scratch copy; nothing persists.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio command family MUST offer `studio song create --brief FILE [--provider SPEC] [--until
  brief|plan|review|generate|approve] [--approve] [--resume] [--abandon-uncertain] [--fallback offline] [--seed N] [--out FILE.mid] [--plan-out FILE.mgl]` and
  `studio song status`, registered in the one command table with catalog records; default `--until` is `approve`.
- **FR-002**: The brief MUST be validated (R6-004 sidecar fields plus prose) before any step; it is saved in the song
  before any request (the studio's save-for-dispatch rule).
- **FR-003**: The steps MUST call the same Qt-free flow functions the studio uses: brief save and plan draft from the
  brief, the session planner (request recorded before sending, at most one repair turn, offline plan when selected),
  the generation plan check of the reviewed plan, plan adoption and the generation from the approved plan.
- **FR-004**: Each step MUST leave its record: the brief hash, the plan attempt (text sha256, provenance, divergences),
  the generation plan text sha256, and the draft branch revision and content hash; the result reports them.
- **FR-005**: The approve step (the generated proposals) MUST require `--approve`; without it the run stops with
  `awaiting_approval`. Plan adoption happens at `generate`, as in the studio. Approval is recorded as the person's
  decision with the flag in the record; main is never changed (promotion is `studio branch promote`).
- **FR-006**: A provider failure MUST exit 10 with `result.fallback {used:false, reason}`; the offline plan is used only
  with `--fallback offline`, and then `fallback {used:true, reason}` is in the result and the stored provenance.
- **FR-007**: Offline by default; providers limited to the MG-685 mock and replay; consent (8) and budget (9) checked
  before any send; at most one provider call per request; never a resend, never a provider switch; 0 USD.
- **FR-008**: `--resume` continues from the saved step; an uncertain request is refused with 7 unless
  `--abandon-uncertain`, which records the abandonment in the result.
- **FR-009**: `song status` reports step, plan text hash, revision and content hash; it writes nothing.
- **FR-010**: The command library stays Qt-free; the studio GUI page is not changed (parity at the service seam is
  R6-071's check).
- **FR-011**: The coverage map, the command catalog page and the studio action audit list both commands.

### Key Entities

- **Song flow result**: step, outcome, brief hash, plan {attempt, source, text_sha256, divergences}, generation plan
  sha256, revision {branch, id, content_hash}, provider labels (absent offline), fallback {used, reason}, calls, genre
  {requested, used, fallback_announced} (a preset other than the requested one is never used silently).

## Success Criteria *(mandatory)*

- **SC-001**: For 3 R6-004 briefs and each `--until` value, the CLI flow's plan text hash and revision content hash
  equal the studio flow's on the same mock script and seed (100%) (`core.r6_studio_song_flow`).
- **SC-002**: Each mock failure kind ends in exit 10 with `fallback` stated and 1 provider call; 0 silent fallbacks
  (`core.r6_studio_song_fallback_announced`).
- **SC-003**: 0 approvals without `--approve`; main unchanged in 100% of runs (`cli.r6_studio_song`).
- **SC-004**: Resumed runs reach the same final content hash as straight runs (100%) and 0 uncertain requests are
  resent (`cli.r6_studio_song`).

## Assumptions

- MG-685 supplies the provider spec parsing, mock and replay construction, consent and budget checks; this feature
  calls them and adds no provider code of its own.
- The studio flow's generation (roles in a durable session) has a Qt-free core; where the GUI adds only presentation,
  the CLI calls the core directly. Exact entry points are fixed in the plan.
- Dependencies: MG-662, MG-685, MG-690, MG-659, MG-651, MG-652.
