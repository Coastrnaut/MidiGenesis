# Feature Specification: MG-642 Real song production check

**Feature Branch**: `feat/mg-642-real-song-production` (spec directory `642-mg-642-real-song-production-check`)

**Created**: 2026-12-03

**Status**: Draft (built and proven with mock providers; the real run is the lead's remaining step)

**Input**: User description: "MG-642 Real song production check: Run the song stages with real Claude and local Qwen
for one full song, and the album bible when the cap allows, within a new owner spend cap (owner 2026-12-03: +20 USD,
total hard cap 91.711733 USD). Lead scope split: this feature builds and proves with mock providers only a one-command
real-song production mode of the real_validation harness (MG-633 BatchCampaign, one brief, stages S0-S8 with Claude and
Qwen lanes, wire guard, shared spend ledger, consent, key by file path only, stop at 80% of the run allowance, no
uncertain resend, optional album bible gated by the remaining cap), a dry-run preflight that prints the planned stages,
worst-case reservations and remaining cap and refuses when the worst case exceeds it, CTest coverage with mocks, the
raised cap constant and a runbook; the real run itself is done later by the lead. Acceptance: Real run evidence within
the owner cap with no uncertain resend (completed by the lead's real run)."

## Background

The research production strategy (docs/lab/production-strategy.md, sections 3 and 7) makes one song in stages S0-S8:
Claude at the leverage points (song spec, plan with hook, final critique as an MGL diff), local Qwen for volume
(alternative hook, first critique, two-order selection) and offline engines, lint, compiler and metrics for the rest.
Pilot P1a (docs/lab/p1/RESULTS.md) ran only the product's current AI song flow with real providers; no run has yet
taken one brief through the staged strategy with both providers. MG-633 (provider batch campaigns) supplies the durable
staged runner with budget reservations, resume and held uncertain requests; the real_validation developer harness
(MG-494/375/286/607) supplies the wire guard, the shared spend ledger, consent and the key-file-path rule.

Owner decisions: on 2026-12-03 the owner approved another 20 USD of real-run spend, raising the harness's hard total
cap from 71.711733 USD to 91.711733 USD, for MG-642 and the prompt A/Bs; stop at 80% of a cap; no uncertain resend.
Lead decision (scope split): real providers and LM Studio are off limits to the implementing agent; this feature
delivers everything the lead needs to run the real check with one command, proven with mocks only.

Predecessor divergences: the plan names MG-641 as predecessor; it is not recorded yet and nothing here depends on it.
This branch is based on MG-633's branch (BatchCampaign), which is not merged to main yet; the lead merges MG-633 first.

## Clarifications

### Session 2026-12-03

Autonomous run (lead rule): documented reversible defaults, not owner approvals.

- Q: What does "stop at 80% of cap" mean for one run? → A: The run has an allowance: the smaller of the requested run
  budget (default 3.00 USD) and what is left under the hard cap after the shared spend ledger's committed total. The
  campaign's Claude budget is limited to 80% of that allowance, so no Claude request is reserved once 80% would be
  passed; the song is then finished offline from the last accepted plan and the stop is reported. The hard cap itself
  is still enforced per request by the wire guard against the shared spend ledger.
- Q: What does the preflight refuse? → A: It refuses (nothing created, nothing sent) when the summed worst case of all
  planned Claude requests, each repair turn included, exceeds 80% of the allowance, or when the committed total plus
  that worst case exceeds the hard cap. It prints both checks.
- Q: When is the album bible stage added? → A: Only when not switched off and the worst case of the song stages plus
  the album bible stage still fits under 80% of the allowance and under the hard cap; otherwise it is left out and the
  preflight says why. It runs after the song's export, so it can never block the song.
- Q: How is a stage failure handled for a single-brief campaign? → A: The spec (S0) and plan (S1) stages are required:
  a refused reply gets one repair turn, then the brief fails. Optional stages (Qwen alternative hook, first critique,
  judge, Claude critique diff after its repair turn, album bible) never fail the song: an unusable reply is stored as
  unusable with its reasons and the song continues without it. Provider failures and uncertain requests hold the brief
  as MG-633 defines; the song is then finished offline from the last accepted plan, announced, never silently.
- Q: How is resume shown? → A: Running the same command again with the same work directory resumes the campaign from the
  workspace event log; decided steps are not sent again; a request dispatched without a stored result stays held and is
  listed; only the person resolves it with an explicit resolve command.
- Q: May the evidence directory contain prompts or raw model replies? → A: No raw replies and no prompts. Only checked
  stage outputs (plan text, guard facts, verdicts, unusable reasons), the song files, request/usage lines of the wire
  logs (never content), the campaign view and the summary. Mock mode writes the same shapes, labelled mock.
- Q: Is the exported song also kept in the durable song workspace? → A: Yes: after the export stage the selected score
  is committed once to the work directory's song workspace (main branch) as the run's result, so the song is
  reachable through the durable workspace as well as the exported files; a resume does not commit it twice.
- Q: Which evidence does the lead commit after the real run? → A: The evidence directory under
  `.autonomy/evidence/MG-642/` (preflight, summary, campaign view, stage results, wire logs, song MGL/project/MIDI) and
  the appended shared spend ledger lines; the work directory (SQLite workspace) stays in a scratch location and is not
  committed. Owner blocker: none beyond the approved cap; any spend above 91.711733 USD needs a new owner approval.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Preflight before spending (Priority: P1)

Before any provider is contacted the lead asks the harness what a real song run would do: the stage list with lanes,
the worst-case cost of every Claude stage, the hard cap, the committed total from the shared spend ledger, the run
allowance, the 80% stop line and whether the album bible fits. The harness refuses when the worst case does not fit.

**Why this priority**: No real money may be spent without a bound the lead has seen.

**Independent Test**: Dry run with a spend ledger far below the cap prints the plan and accepts; with a ledger near the
cap it refuses; neither run creates a workspace, reads the key or contacts any provider.

**Acceptance Scenarios**:

1. **Given** a spend ledger at 63.45 USD and a run budget of 3 USD, **When** the dry run is asked, **Then** it lists every
   stage with lane and worst case, the remaining cap, the 2.40 USD stop line and "accepted", and sends nothing.
2. **Given** a spend ledger within the worst case of the hard cap, **When** the dry run (or a real run) is asked,
   **Then** it refuses with the reason, exits with the refused code and nothing is created or sent.
3. **Given** a small run budget that fits the song but not the album bible, **Then** the album bible is left out and
   the reason is printed.

### User Story 2 - One full song through the stages (Priority: P1)

The lead runs one command with a brief, the key file path, the shared spend ledger and an evidence directory. The
harness takes the brief through S0-S8 (spec, plan with hook, lint, alternative hook, compile, measure, first critique,
final critique as an MGL diff, revise, two-order selection, export) with Claude and Qwen lanes and writes the song
(MGL plan, project file, MIDI), per-stage guards, the campaign view (reservations, per-lane totals) and a run summary.

**Why this priority**: This is the production check itself.

**Independent Test**: With mock providers (labelled mock), the run completes every stage, writes the song files, the
campaign view and the summary, charges every Claude request in the shared ledger and labels everything mock.

**Acceptance Scenarios**:

1. **Given** mock Claude and mock Qwen, **When** the run completes, **Then** every stage is decided, the song files
   exist with their hashes, Claude-lane stages reached only Claude and Qwen-lane stages only Qwen, and each send has a
   dispatch and a result line in the shared spend ledger (Claude) and the lane's wire log.
2. **Given** the run summary, **Then** it states mock, the cap, the committed totals before and after, the per-lane
   totals and the per-stage guard values, and it never calls mock numbers real.

### User Story 3 - Interrupt, resume, and held uncertain requests (Priority: P1)

The run can end at any point (crash, closed window). Running the same command again continues without sending decided
stages again. A request that was dispatched without a stored result is never resent automatically: the brief is held,
the summary lists it, and the song is finished offline from the last accepted plan, announced.

**Independent Test**: Interrupt after a stored result, resume: provider calls total equal the uninterrupted run.
Interrupt after a send before its result is stored, resume: that request is held and listed, no further call is made
for it, and the summary says so.

**Acceptance Scenarios**:

1. **Given** an interruption after the plan's result was stored, **When** resumed, **Then** the run completes and the
   total number of provider calls equals the uninterrupted run.
2. **Given** an interruption after the plan request was sent, **When** resumed, **Then** the plan request is held as
   uncertain, it is never sent again, the run exits with the held code and the summary lists the held request.
3. **Given** a held request, **When** the person abandons it with the resolve command, **Then** the brief is
   abandoned and nothing is sent.

### User Story 4 - Stop rule and hard cap (Priority: P2)

When the next Claude request would pass 80% of the allowance, no request is sent, the run stops with the budget reason
and the song is finished offline from the last accepted plan (announced). The hard cap constant is 91.711733 USD and a
larger requested cap is clamped to it.

**Acceptance Scenarios**:

1. **Given** a run budget that admits the first Claude stages only, **Then** the run stops with "budget", nothing is
   sent for the refused request and the summary announces the offline finish.
2. **Given** a requested cap of 1000 USD, **Then** the cap used is 91.711733 USD.

### Edge Cases

- Missing or unreadable key file: blocked before anything is created or sent (the key is never printed).
- Model without a confirmed official price: blocked before anything is sent.
- Qwen reply truncated or failed: the brief is held (provider failure), never resent, reported.
- Plan refused after its repair turn: the brief fails; no song is exported and the summary says so (no offline planner).
- A test-only stop point or mock script outside mock mode: refused as a usage error.
- Resolve without the duplicate-charge acknowledgement for a dispatched Claude request: refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The harness's hard total cap MUST be 91.711733 USD (owner approval 2026-12-03) and any requested cap MUST
  be clamped to it; tests and docs that pinned 71.711733 are updated.
- **FR-002**: The production mode MUST run exactly one brief through the stage table S0, S1, S1.5, S2, S3, S4, S5a, S5b,
  S6, S7a, S7b, S8 (plus the optional album bible stage) through the MG-633 campaign with a Claude lane and a Qwen lane.
- **FR-003**: Every Claude request MUST pass the existing wire guard (worst case before sending against the shared
  spend ledger and the clamped cap, dispatch line before and result line after, no resend), the consent gate and the
  campaign budget reservation; the key MUST come only from a file path and never appear in any output.
- **FR-004**: The campaign's Claude budget MUST be 80% of the run allowance; a refused reservation MUST stop the run
  before sending and the song MUST be finished offline from the last accepted plan, announced in the summary.
- **FR-005**: A dry-run preflight MUST print the stages, lanes, output limits, repair turns, the worst case per Claude
  stage and in total, the hard cap, committed total, remaining cap, run allowance, stop line and the album decision,
  and MUST refuse when the worst case exceeds the stop line or the remaining cap; a real run MUST perform the same
  preflight first and refuse the same way. The preflight worst case MUST bound every actual request's worst case.
- **FR-006**: A request dispatched without a stored result MUST never be resent automatically; the summary MUST list
  held requests; a resolve command MUST let the person abandon or retry (retry of a dispatched Claude request needs the
  duplicate-charge acknowledgement).
- **FR-007**: Running the same command with the same work directory MUST resume; decided stages MUST NOT be sent again.
- **FR-008**: Outputs MUST be written under the given evidence directory: preflight, song (MGL, project file, MIDI),
  per-stage results with guard values, campaign view (reservations, per-lane totals), wire logs and a run summary.
- **FR-009**: Required stages (S0, S1) get at most one repair turn; optional stages never fail the song (unusable
  replies are stored with reasons).
- **FR-010**: Mock mode MUST label every output as mock (summary, campaign view statement, stage records) and mock runs
  MUST never be described as real; test-only seams (stop points, scripts) MUST be refused outside mock mode.
- **FR-011**: The selection MUST use the two-order judge rule: both orders agreeing pick the winner; disagreement or an
  invalid verdict is a tie resolved by the guard ranking.
- **FR-012**: The run MUST not change product code paths used by the studio; it lives in the developer harness, which
  CTest never runs against real providers.
- **FR-014**: The evidence directory MUST NOT contain prompts, raw replies, the key or account labels.
- **FR-015**: The selected song MUST be committed once to the run's durable song workspace (no duplicate on resume).
- **FR-013**: A runbook MUST give the exact real-run command (key passed as a path only), the expected cost bound and
  which evidence to commit.

### Key Entities

- **Preflight**: stages with worst cases, cap figures, album decision, verdict.
- **Production run**: brief, work directory (durable song workspace and campaign), evidence directory, lanes.
- **Stage result**: stage key, state, turns, checked output (plan text, guard facts, verdicts), usable flag, reasons.
- **Run summary**: mock flag, approval text, cap, committed before/after, allowance, stop line, campaign report, held
  requests, song source (campaign, offline finish, none), file hashes, per-lane totals.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A mocked full run completes all 12 song stages, exports a song with a non-empty MIDI file and leaves
  every Claude send with one dispatch and one result line in the shared spend ledger.
- **SC-002**: A mocked interrupted-and-resumed run makes exactly as many provider calls as the uninterrupted run.
- **SC-003**: A mocked held request is sent 0 more times after the interruption and is listed in the summary.
- **SC-004**: The dry run contacts 0 providers, creates no workspace, and refuses whenever the worst case exceeds the
  stop line or the remaining cap.
- **SC-005**: The cap constant equals 91.711733 USD (checked at compile time).
- **SC-006 (lead's real run, not claimed here)**: One real run within the owner cap, with no uncertain request resent,
  evidence committed per the runbook.

## Assumptions

- The default run budget is 3.00 USD (stop line 2.40 USD); the expected real cost is well below that (pilot P1a spent
  0.53-0.68 USD per Claude AI song run; the strategy estimates 0.10-0.25 USD per staged song).
- Qwen runs on the loopback LM Studio endpoint at no cost; its requests use the large local output limit because its
  reasoning consumes most of the output (pilot P1a F-P1-3).
- Seeds 1 and 2 of each usable plan are compiled so the judge always has two candidates.
- The real run, its evidence and the recording of SC-006 are the lead's remaining step after merge.

## Non-goals

- No real provider call, LM Studio use or spend by this feature's implementation.
- No change to the studio's AI song flow, the campaign engine's semantics, prompt kit texts or metric definitions.
- No listening judgement: metrics are guards; only the owner's blind listening judges quality.
- No album production beyond the album bible stage (track list and per-track production are later work).
