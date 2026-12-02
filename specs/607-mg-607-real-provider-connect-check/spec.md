# Feature Specification: Real provider connect check (MG-607)

**Feature Branch**: `607-mg-607-real-provider-connect-check`

**Created**: 2026-12-02

**Status**: Draft

**Input**: User description: "MG-607 Real provider connect check: Owner-approved small real run: paste-key connect with Claude and auto-detected local Qwen, one AI song end to end. Within an owner-set spend cap; evidence recorded; mocks never counted as real. Lead brief: this agent builds the harness only (real_validation connect + aisong commands, mock-only tests, runbook docs/round4/real-connect-check.md); owner decision 2026-12-02 spend cap $10 for MG-607 => hard cumulative Claude cap 71.711733 USD (61.711733 spent + 10); no real or paid request is sent by the agent; the lead runs the real steps (Qwen first, then Claude)."

## Scope split

This feature has two parts with different owners:

1. **Harness (this change)**: two commands of the existing owner-approved real-validation developer tool (`connect` and
   `aisong`), mock-only automated tests and a runbook. Built and verified without sending a single real or paid request.
2. **Real run (lead, after review)**: the lead runs the runbook commands against the local Qwen model and then Claude,
   under the owner's spend cap, and records the evidence. Until then the feature's real validation stays pending.

## Clarifications

### Session 2026-12-02

Resolved autonomously with documented, reversible defaults (lead instruction: no owner questions).

- Q: Does the cap apply per command or across every run of the tool? → A: Across every run: one hard cumulative cap of 71.711733 USD over the shared spend file, clamped in the tool (an older, higher constant is replaced).
- Q: How are mock runs selected and labelled? → A: An explicit `--mock yes` option swaps only the provider adapter and the model-list transport for scripted mocks; every result carries `"mock": true` and a "not a real model result" note; real runs carry `"mock": false`.
- Q: Which ports does local detect probe in the connect command? → A: Only the port of `--local-url` on 127.0.0.1 (default 1234); tests always pass a random loopback mock port.
- Q: What happens when the plan request fails or is refused? → A: The run stops after recording `real_path: failed` with the planner status; the offline planner is never called by the harness.
- Q: What generation budget does aisong use? → A: The studio flow's: 12 provider calls per session (`--max-calls`), tools on, seed 1, max 16 steps; every staged proposal is approved in staging order, refusals are counted.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Connect check with the app's own connect paths (Priority: P1)

The lead (on the owner's behalf) runs one command that performs the studio's real one-step Claude connect (key from the
owner's key file, model list, newest Opus chosen, parameters derived, consent recorded) and the studio's local model
auto-detect against the local server, and gets a result file naming the selected model, its derived parameters and a
masked key only. The stored test credential is removed afterwards and the removal is verified.

**Why this priority**: "paste-key connect with Claude and auto-detected local Qwen" is the first half of the acceptance.

**Independent Test**: with a scripted (mock) model list and a scripted loopback model server, the command selects the
newest Opus, records the derived parameters, deletes the test credential and labels the run as mock.

**Acceptance Scenarios**:

1. **Given** a key file and a model list with several Opus and Sonnet entries, **When** connect runs, **Then** the newest
   Opus is selected, parameters are derived from its metadata and consent is recorded in a test-scoped store.
2. **Given** connect succeeded, **When** the command finishes, **Then** the test credential target no longer exists and
   the result says so (verified by a fresh read).
3. **Given** a local server listing an embedding model and a loaded chat model, **When** detect runs, **Then** the chat
   model with its loaded context length is offered and the embedding model is not.
4. **Given** a mock run, **When** the result is written, **Then** it is labelled mock and not real.

---

### User Story 2 - One AI song end to end (Priority: P1)

The lead runs one command per provider that takes a short brief through the app's AI song path: the model plans the
song, the plan is approved, the roles generate through their musical tools, the staged changes are approved and the final
song is measured. The result records provenance, calls, tool calls, proposals, tokens, cost, time, final hash and counts.

**Why this priority**: "one AI song end to end" is the second half of the acceptance.

**Independent Test**: with a scripted tool-capable provider, the command reaches a final song with staged and approved
proposals and at least one tool call, labelled mock.

**Acceptance Scenarios**:

1. **Given** a provider that answers the plan, **When** aisong runs, **Then** the plan provenance names that provider,
   is not mock for a real run and is not an offline fallback.
2. **Given** a plan that fails or the provider fails, **When** aisong runs, **Then** no offline fallback is used and the
   result records the failure of the real path.
3. **Given** the roles use tools, **When** generation finishes, **Then** tool calls are counted by tool name and staged
   proposals are approved (approved and refused counts recorded).

---

### User Story 3 - Spend cap and no resend (Priority: P1)

Every Claude request is checked against the hard cumulative cap before it is sent; a request whose worst case would
exceed it is refused and nothing more is sent. A request with an unknown outcome is never resent.

**Independent Test**: with a mock provider and a spend file near the cap, aisong refuses before sending; with a
checkpoint holding a dispatched request without an answer, the request is not resent.

**Acceptance Scenarios**:

1. **Given** a spend file whose total leaves less than the worst case, **When** aisong runs, **Then** the first request
   is refused before sending and the run stops.
2. **Given** a checkpoint with a dispatched request without answer, **When** aisong runs again, **Then** it is not
   resent and the result records it as uncertain.

### Edge Cases

- Key file missing or without a valid account: connect stops before any request (blocked).
- Model list without an Opus: the best available model is reported as an offer, not committed; recorded as no_opus.
- No local server / several compatible models / token required: detect state recorded; aisong local not attempted.
- Selected model without a confirmed price: Claude requests refused before sending (price unknown).
- Credential deletion fails: the result says so and the command exits non-zero.
- Mock flag set: result labelled mock, never counted as real evidence.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `connect` MUST use the app's one-step connect (model list, newest Opus selection, derived parameters,
  consent, commit order with rollback) with the key read only from the given key file path.
- **FR-002**: `connect` MUST store the key only under a test-scoped credential target (never the studio's), use a
  temporary consent store and settings file, delete the test credential at the end and verify the deletion.
- **FR-003**: `connect` results MUST contain the selected model id, display name, derived parameters and a masked key
  only (no key text, no e-mail address).
- **FR-004**: `connect` MUST run the app's local detect against the given loopback URL only (default port 1234), and
  record state, offered model, loaded context length and derived parameters; embedding models never offered.
- **FR-005**: `aisong` MUST run brief, LLM plan (song-session planner), approval (adopt and start), generation through
  the coordinator with the role tool loop on, staging, approval of every staged proposal and the final song.
- **FR-006**: `aisong` MUST use the shared provider chain (validation/response isolation, audit, privacy, budget,
  consent) plus the tool's wire guard; no offline fallback; a fallback or failure is recorded as a failure of the real path.
- **FR-007**: `aisong` MUST record plan provenance, per-role calls, tool calls by name, proposals staged/approved/refused,
  tokens, charged USD, wall time, final song hash, bar/track/note counts and a metrics summary.
- **FR-008**: Claude requests MUST be refused before sending when the worst case would exceed the cap; the cap is clamped
  to the hard cumulative cap 71.711733 USD whatever is passed; spend is recorded in the shared spend file under the
  cross-process lock.
- **FR-009**: A request dispatched without a saved answer MUST never be resent (checkpoint rule).
- **FR-010**: Every result MUST carry `mock: true|false`; mock runs say "mock, not a real model result".
- **FR-011**: A runbook MUST list the exact commands (Qwen first, then Claude) and the evidence files under
  `.autonomy/evidence/MG-607/`.
- **FR-012**: Automated tests MUST use scripted/mock providers and loopback mock servers only (never port 1234, never
  the Claude API).

### Key Entities

- **Connect result**: selected model, derived parameters, masked key, consent recorded, credential deleted+verified,
  local detect state/offer, mock flag.
- **AI song result**: plan provenance, per-role calls, tool calls by name, proposal counts, usage, cost, wall time, final
  song hash and counts, metrics summary, wire/spend summary, mock flag.
- **Spend file**: append-only dispatch/result lines shared by every real-validation run.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Mock tests prove newest-Opus selection, test credential deleted (0 remaining), embeddings excluded, a full
  aisong pass with ≥1 tool call and ≥1 approved proposal, refusal before sending at the cap (0 requests sent) and 0
  resends of an unknown outcome.
- **SC-002**: The agent's work sends 0 real requests (no Claude API, no LM Studio).
- **SC-003**: The real run (lead) keeps cumulative Claude spend ≤ 71.711733 USD.
- **SC-004**: 100% of result files are labelled mock or real.

## Assumptions

- The owner's spend decision 2026-12-02 ($10 for MG-607) lowers the hard cumulative cap of the tool to 71.711733 USD
  (61.711733 already spent per the shared spend file); earlier commands share the same cap.
- The local model is the owner's `qwen/qwen3.8-27b` in LM Studio on 127.0.0.1:1234.
- Generation budget mirrors the studio's AI song flow (12 provider calls, tools on, seed 1).
- Owner manual checks, human listening and any UI usability claims are out of scope.

## Non-goals

- No new provider, no studio UI change, no change to the connect, detect, planner or coordinator behaviour.
- No real request by the agent; no tags or releases; no human-participant evidence.
