# Feature Specification: MG-181 Actual provider smoke

**Feature Branch**: `main` (spec directory `181-mg-181-actual-provider-smoke`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-181 Actual provider smoke: Run one small user-approved Claude request and one approved local Qwen request if available. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Real model ID, usage, cost and output validated, or record precise owner blocker. Use existing MidiGenesis code and preserve historical gates."

## Owner approvals (verbatim, given in chat on 2026-11-30)

- Local Qwen: "the owner chose to run MG-128 with their local model" - model `qwen/qwen3.8-27b` in LM Studio at
  http://127.0.0.1:1234, license apache-2.0 (official model card Qwen/Qwen3.8-27B). Loopback only.
- Claude: the owner confirmed their key-file keys are Console API keys ("the keys are compared, they are the same")
  and approved exactly this request: "approved, use opus 5.5". Approved scope: the FIRST account in the owner's key
  file `claude-api.txt` (repository root, git-ignored), model Claude Opus 5.5, ONE plan request plus at most ONE
  repair turn, output capped at 2048 tokens per turn, plus one free model listing to confirm the exact model id.
  Nothing beyond that may be sent to the Claude API host. If the model list does not contain an Opus 5.5 id
  (expected `claude-opus-5-5`), the run stops and reports; no other model is substituted.

## Clarifications

### Session 2026-11-30

Autonomous run: the answers below are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals. Only the quoted approvals above are owner approvals.

- Q: Which listed model ids count as the approved Opus 5.5 model? → A: Exactly `claude-opus-5-5`, or a dated snapshot of it (`claude-opus-5-5-YYYYMMDD`) when only such an id is listed; the id used is the listed one, verbatim. Any other id (configured, listed or requested) is refused before a plan request.
- Q: How is the cost shown when the owner has not entered prices? → A: Tokens are recorded per request (input, output, cache creation, cache read, reasoning when reported) and the cost line reads "price not configured"; no price is shipped or assumed by the tool.
- Q: What does "validated output" mean for this smoke? → A: The reply passed the app's schema and semantic plan checks (accepted or accepted after the one repair), the plan composed to a MIDI file with the offline engine, and its conformance (prompt adherence, structure adherence, tempo, key, meter, duration) is recorded next to the algorithmic baseline. A fallback is recorded as fallback, never as validated.
- Q: Where does the session audit go so it does not leak prompt text into the repository? → A: A plain audit without transcript (hashes, ids, usage, stop reasons) is written into the evidence directory; the transcript audit, which contains the request text, is kept in memory only to verify an offline replay and is not saved.
- Q: In which order do the providers run, and does a local failure affect the Claude run? → A: Claude first (listing, then the plan), then the local model; each section records its own blocker and a failure in one never triggers anything in the other.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One approved real Claude plan request (Priority: P1)

The owner wants proof that the MidiGenesis provider stack works against the real Claude service with the account
they chose: the exact model id is confirmed from the provider's own model list, one structured song-plan request
for one fixed original brief is sent through the app's own safeguards (network policy, consent, budget, privacy
filter, audit), and the outcome (accepted, repaired or offline fallback) is composed with the offline engine and
compared with the algorithmic baseline on conformance only.

**Why this priority**: It is the only real validation of the remote provider path; everything before it used mocks.

**Independent Test**: Run the smoke tool once with the owner's key file; the evidence directory shows the listed
model id, the response model id, request ids, usage, stop reasons, timings, outcome, plan and MIDI hashes and the
cost line, with no key, e-mail or prompt text beyond the brief.

**Acceptance Scenarios**:

1. **Given** the key file and the approved scope, **When** the tool runs, **Then** exactly one model listing and
   at most two plan requests reach the Claude host, each with an output cap of 2048 tokens, and the run stops.
2. **Given** the listing does not contain the approved model id, **When** the tool runs, **Then** no plan request
   is sent and the evidence records the blocker with the listed ids.
3. **Given** the provider answers with an authentication, permission, rate or other error, **When** the tool runs,
   **Then** the typed failure is recorded and the tool neither retries beyond the budget nor switches accounts.

---

### User Story 2 - The same brief through the approved local Qwen model (Priority: P2)

The owner wants the same brief run through their local model (as in MG-128) so the evidence shows both providers
side by side under identical conditions.

**Why this priority**: The local path was already validated in MG-128; the side-by-side view is the new value.

**Independent Test**: Run the tool with LM Studio serving the approved model; the evidence has a local section
with the listed model, usage, outcome and conformance for the same brief and seed.

**Acceptance Scenarios**:

1. **Given** LM Studio is running on loopback with the approved model, **When** the tool runs, **Then** the local
   result is recorded next to the Claude result for the same brief and seed.
2. **Given** LM Studio is not reachable or the model is not listed, **When** the tool runs, **Then** the local
   section records the precise blocker and the Claude section is unaffected.

---

### User Story 3 - Guard rails proven without any network (Priority: P1)

A maintainer needs automated proof (mock servers only) that the tool can never exceed the approved scope.

**Why this priority**: Real spending and credentials are involved; the guard rails must be verified before the
single real run.

**Independent Test**: Default test suite on loopback mocks.

**Acceptance Scenarios**:

1. **Given** the approved budget is used up, **When** a further plan request or listing is attempted, **Then** it
   is refused before anything is sent.
2. **Given** a model id outside the approved scope (configured or listed), **When** the tool prepares the
   request, **Then** it is refused before any plan request.
3. **Given** a non-HTTPS or non-allowlisted Claude endpoint, **When** the tool starts, **Then** it is refused
   before any connection.
4. **Given** a key file with a test key and e-mail, **When** the evidence is written, **Then** no evidence file
   contains the key or the e-mail.

### Edge Cases

- Key file missing, unreadable, empty or with malformed blocks: typed blocker, nothing sent.
- The provider's reply reaches the output cap (stop reason max_tokens): not repaired (MG-173 rule); offline
  fallback recorded honestly.
- The repair turn is needed: it is the second and last plan request.
- The listing returns several pages: only the first page of the single approved listing is read.
- Prices not configured: tokens recorded, cost "price not configured" (never zero).
- The response reports a model id different from the listed one: recorded as returned and flagged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The tool MUST load the key file only through the app's key-file loader from the configured path,
  use the first account, and never print, log, store or echo key text (masked form only, never in evidence).
- **FR-002**: The tool MUST admit only the official Claude API host over HTTPS, using the app's endpoint policy in
  approved-remote mode with exactly that host allowlisted; anything else is refused before any connection.
- **FR-003**: The tool MUST grant network consent programmatically for exactly (Claude API host, Claude provider,
  confirmed model id), for this session only, recording the owner's approval quote.
- **FR-004**: The tool MUST confirm the model id with exactly one model listing and MUST refuse any model id that
  is not the approved Opus 5.5 id (configured or listed).
- **FR-005**: The tool MUST enforce a hard budget: at most one listing and at most two plan requests (one plus one
  repair turn), output capped at 2048 tokens per request, and refuse everything afterwards.
- **FR-006**: The plan request MUST be the app's structured plan request (with the engine-id list) for the fixed
  brief, sent through the privacy filter and recorded by the session audit.
- **FR-007**: The accepted plan MUST be composed with the offline engine (or the fallback recorded honestly) and
  compared with the algorithmic baseline on conformance metrics only.
- **FR-008**: The local path MUST run the same brief and seed against the approved local model on loopback with
  the MG-128 settings.
- **FR-009**: Evidence MUST record model ids exactly as returned (listing and response), request ids, usage
  including cache and reasoning tokens when reported, stop reasons, timings, outcome, plan and MIDI SHA-256, cost
  (only from owner-entered prices, else "price not configured"), conformance, owner approvals and the source
  revision; it MUST NOT contain prompt text beyond the brief, reasoning text, keys or e-mail addresses
  ("account 1" instead).
- **FR-010**: Any failure MUST be recorded as the exact typed failure and the run MUST stop without retries
  beyond the budget and without switching accounts.
- **FR-012**: The approved model ids are exactly `claude-opus-5-5` or a dated snapshot `claude-opus-5-5-YYYYMMDD`;
  the listed id is used verbatim.
- **FR-013**: "Validated output" means the reply passed schema and semantic plan checks, composed to MIDI with the
  offline engine and has its conformance recorded next to the baseline; a fallback is never reported as validated.
- **FR-014**: The audit in the evidence directory MUST be plain and without transcript; a transcript audit is held
  in memory only to verify an offline replay of the accepted plan and is not saved.
- **FR-015**: Claude runs first, then the local model; each section records its own blocker independently.
- **FR-011**: The tool MUST NOT be part of the default test run; its guard rails MUST be covered by default tests
  using mocks only.

### Key Entities

- **Smoke scope**: approved host, model id, account index, request and listing limits, output cap, approval quotes.
- **Provider section**: listing result, sends (usage, stop reason, request id, timing), outcome, arms.
- **Smoke evidence**: timestamp, revision, brief and seed, Claude section, local section, conformance comparison.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The real run sends at most 3 requests to the Claude host (1 listing + at most 2 plan requests).
- **SC-002**: The evidence names the real model id, usage, cost line and validated outcome for each provider, or
  the precise blocker.
- **SC-003**: 0 evidence files contain key text, e-mail addresses or reasoning text (scanned).
- **SC-004**: The full default Release test suite and the core-only suite pass at 100%.

## Assumptions

- The product's offline default is unchanged: the smoke is a separate test tool outside the default CTest suite and
  the studio, and it changes no product setting (lead review amendment 2026-11-30).
- The fixed brief is "uplifting orchestral cue in C major, 90 seconds" with a fixed seed.
- The owner has not entered prices; the cost line will read "price not configured".
- Reasoning effort for the Claude request is set low so internal reasoning does not consume the 2048-token cap
  (thinking cannot be disabled on this model); this is a request parameter inside the approved scope.
- The workspace header is not sent (the key's default workspace is used).

## Non-goals

- No quality claims, listening tests, other models, other accounts, streaming, tools or retries beyond the budget.
- No change of the ledger, owner review, baseline digest or feature evidence index.
