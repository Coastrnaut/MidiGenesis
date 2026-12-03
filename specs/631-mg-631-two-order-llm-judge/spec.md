# Feature Specification: MG-631 Two-order LLM judge

**Feature Branch**: `feat/mg-631-two-order-judge` (spec directory `631-mg-631-two-order-llm-judge`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "MG-631 Two-order LLM judge: Run every Claude or Qwen pairwise A/B in both orders, turn disagreement into a tie or an escalation and record the flip rate (research EP-10). Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Mocked judges produce a tie on disagreement; the flip rate is reported per provider on a fixed set; no real spend without an owner cap. Preserve existing functionality and approved Round 4 decisions."

## Background

The research lead's production strategy chooses between two candidates of the same song at stage S7 (select) with a
language-model judge before the owner's blind A/B listening (docs/lab/production-strategy.md, S7: "Qwen judge (both
orders) -> owner"; Claude only as a tie-break). LLM judges show position bias: the verdict can depend on which version
is shown first, and the bias is strongest when the candidates are close (song-craft register, MG-631 row: S1117,
S1118, S1119). The research proposal EP-10 (docs/lab/engineering-plan.md) and the prompt kit K7
(docs/lab/prompt-kit/07-pairwise-judge.md) therefore ask that every pairwise judgement runs twice with the order
swapped and fresh labels, that disagreement becomes a tie (or is escalated) and that the flip rate is recorded per
provider. No music-judge flip rate has been measured yet; this feature provides the machinery and the measuring
command, measured on mocks only (no provider spend is approved for it).

## Clarifications

### Session 2026-12-03

Autonomous run (lead rule): documented reversible defaults, not owner approvals. The only owner blocker is outside
this feature's scope: measuring a real Claude or Qwen flip rate needs a new owner-approved cap (none is assumed).

- Q: Where are judge requests and verdicts kept durably? → A: In the song workspace event log (same store transaction pattern as the MG-593 planner): one `judge.pair.request` event per order before sending and one `judge.pair.result` event per pair; raw replies are never stored, only a reply hash and the parsed verdict.
- Q: Does a pair with an unusable reply count as a flip? → A: No. It is counted "invalid", decided as a tie (or escalation) and excluded from the flip-rate denominator; flips are counted only when both replies were valid and differ (one candidate vs the other, or a candidate vs "tie").
- Q: What does the flip-rate command take as input? → A: A fixed-set file (`mg.judge.set/1`) plus either built-in deterministic mock judges (`consistent`, `first_position`, `second_position`, `mixed`, `malformed`) or a recorded verdict file (`mg.judge.verdicts/1` JSON lines: provider, mock flag, pair, order, reply text); output is one JSON report `mg.judge.flip/1` with a row per provider.
- Q: How are the fresh labels chosen? → A: Deterministically from the pair id, the order and an optional seed (FNV-1a), as letter+digit tags excluding the letters A and B; the two labels of one order differ and the second order's labels differ from the first's, so recorded runs are reproducible.
- Q: How does a real judge reach Claude or Qwen? → A: Through the existing provider factory chain under a new `pairwise_judge` entry point (validation, audit, privacy, budget, consent layers); the core judge only receives a provider and never builds one. No real call is made in this feature.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A pairwise verdict that does not depend on the order (Priority: P1)

A song session (or an agent) asks a connected judge model to choose between two candidate versions of a song. The
judge is asked twice, once with each version first, each time with fresh arbitrary labels. If both answers pick the
same version, that version wins. If they disagree (or one answer is unusable), the result is a tie, or, when the
caller chose escalation, an escalation that names who should decide next (another judge or the owner). The person
sees the decision, both underlying verdicts and whether the pair flipped.

**Why this priority**: It is the core of EP-10; without it a position-biased verdict can silently choose a song.

**Independent Test**: With scripted mock judges: a judge that always prefers the first-shown version yields a tie and
a flip for every pair; a judge that always prefers the same candidate yields that candidate as winner and no flip.

**Acceptance Scenarios**:

1. **Given** a mock judge that always picks the version shown first, **When** a pair is judged, **Then** the outcome is a tie, the pair is marked flipped and both verdicts are kept.
2. **Given** a mock judge that always picks candidate B whatever its position, **When** a pair is judged, **Then** B wins and the pair is not flipped.
3. **Given** the escalation policy and a disagreeing judge, **When** a pair is judged, **Then** the outcome is "escalate" with the named escalation target, and nothing is sent to the escalation target automatically.
4. **Given** a reply that is not the required verdict object, **When** it is checked, **Then** that order counts as unusable, the pair becomes a tie (or escalation) and the reason is recorded; the verdict is never repaired by guessing.

---

### User Story 2 - The flip rate per provider on a fixed set (Priority: P1)

An engineer or the research lead runs one command over a fixed evaluation set of candidate pairs and gets, for each
judge provider, the number of pairs, consistent pairs, flips, ties, unusable answers, the flip rate, the
first-position win rate and whether the judge stays usable for selection (flip rate at most 0.3, K7 guard 3). Mock
judges are labelled mock in the report and never presented as real model results.

**Why this priority**: The flip rate is the acceptance measure of EP-10 and decides whether a judge may be used.

**Independent Test**: Run the command on the fixed set with the built-in mock judges; the report lists one row per
provider with the expected deterministic flip rates and the label "mock".

**Acceptance Scenarios**:

1. **Given** the fixed set and the built-in mock judges (`consistent`, `first_position`, `second_position`, `mixed`, `malformed`), **When** the command runs on the 8-pair fixture, **Then** each mock reports its exact expected result (`first_position` and `second_position`: flip rate 1.0 with 8 ties; `consistent`: 0.0; `mixed`: 0.5; `malformed`: 8 invalid pairs and flip rate unknown) and every row is labelled mock.
2. **Given** a recorded verdict file (verdicts per provider, pair and order), **When** the command runs on it, **Then** the report is computed from those verdicts without contacting any model.
3. **Given** a provider with a flip rate above 0.3, **When** the report is produced, **Then** that provider is marked not usable for selection.

---

### User Story 3 - Judging through the common provider pipeline, durably (Priority: P2)

When a real judge is used later (outside this feature's tests), each of the two requests is recorded before it is
sent (write-ahead, with the request digest and provider label), goes through the studio's common provider chain
(validation, audit, privacy, budget reservation, consent) and its verdict is recorded before it is shown. A request
without a recorded result after a crash is shown as uncertain and is never resent automatically.

**Why this priority**: Required by the Round 3 durability rules and the offline/consent rules; it protects spend.

**Independent Test**: With a mock provider and a workspace store: the request event exists before the provider is
called; a request without a result is reported uncertain by the history and a new judgement of the same pair does
not resend it; a chain built for the judge entry point carries the consent, budget, privacy and audit layers.

**Acceptance Scenarios**:

1. **Given** a judge run, **When** the provider receives the first request, **Then** a request event for it is already committed.
2. **Given** a stored request with no result, **When** history is read, **Then** the attempt is "uncertain" and is not resent.
3. **Given** a provider failure on the first order, **When** the pair is judged, **Then** no second request is sent, the pair outcome is "provider_failed" and nothing is retried automatically.

---

### Edge Cases

- Both orders answer "tie": the outcome is a tie and the pair is consistent (not a flip).
- One order picks a candidate and the other answers "tie": inconsistent, counts as a flip, outcome tie/escalate.
- An unusable reply (malformed JSON, unknown label, schema mismatch, oversized): the pair is counted "invalid", outcome tie/escalate; invalid pairs are reported separately and excluded from the flip-rate denominator.
- A provider failure or refusal: the pair is "provider_failed", excluded from flip statistics, never retried automatically.
- A fixed-set file with duplicate pair ids, missing facts or identical candidate ids: refused with a named error.
- Oversized input: a set holds 1..500 pairs, a brief is 1..300 bytes and each candidate's facts are 1..8192 bytes; anything larger refuses the whole set (`orch.judge.set.too_many` / `orch.judge.set.field`) before any request. A recorded verdict reply over 16 KiB refuses the verdict file (`orch.judge.verdicts.too_large`, with the line number); the command reads input files of at most 16 MiB.
- An empty set or a provider with zero usable pairs: flip rate reported as unknown, never as 0.
- Labels: the two labels of one order differ, and the second order uses labels different from the first.
- A read-only workspace: nothing is sent (refused before any request).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every pairwise judgement MUST run in both orders (A first, then B first) with distinct fresh labels per order (deterministic letter+digit tags from pair id, order and seed; never A or B); a caller cannot request a single-order judgement.
- **FR-002**: The judge request MUST contain only the brief line and the precomputed facts of both versions (K7), state that labels and order are arbitrary and that the judge has not heard the music, and ask for the `mg.lab.judge/1` verdict object.
- **FR-003**: A reply MUST be checked against the verdict contract (schema, verdict is one of the two labels or "tie", confidence low/medium/high, evidence lists of 1..5 items per label with each item 1..120 bytes, decisive fact at most 120 bytes, whole reply at most 16 KiB); anything else is "invalid" with a reason code (`orch.judge.reply.*`, an over-16-KiB reply is `orch.judge.reply.too_large`), never guessed.
- **FR-004**: Both orders picking the same candidate (or both "tie") MUST give that result; any other combination MUST give a tie (default policy) or an escalation (escalate policy) and MUST be counted as a flip when both replies were valid; an invalid reply makes the pair invalid.
- **FR-005**: An escalation MUST name its target (owner or a named second judge) and MUST NOT contact anything by itself.
- **FR-006**: Flip statistics per provider MUST report pairs, valid pairs, consistent, flips, ties, invalid, provider-failed, flip rate (flips / valid pairs, unknown when 0), first-position win rate over decisive verdicts, a usable-for-selection flag (flip rate <= 0.3 by default) and whether the provider is a mock.
- **FR-007**: A fixed evaluation set of candidate pairs MUST be provided as a versioned fixture and loaded with validation.
- **FR-008**: A command MUST report the flip rate per provider on a set (`mg.judge.set/1`), from built-in mock judges (`consistent`, `first_position`, `second_position`, `mixed`, `malformed`) or from a recorded verdict file (`mg.judge.verdicts/1`), as one JSON report (`mg.judge.flip/1`); it MUST never contact a model.
- **FR-009**: The durable judge MUST record each request (attempt, pair, order, request digest, provider label, mock flag) before it is returned for sending and each result before it is returned for display; raw replies are not stored (only hashes and the parsed verdict).
- **FR-010**: A request without a result MUST be reported uncertain and MUST NOT be resent automatically; a provider failure ends the pair without a second request.
- **FR-011**: Real provider calls MUST go through the existing provider factory chain under a dedicated judge entry point, so consent, budget reservation, privacy and audit apply; the core decision logic MUST NOT construct providers or open connections. Both orders of a pair MUST be sent to the one provider the caller passed in: there is no silent switch to another provider or model (and no fallback from a remote to a local judge or back) within a pair or a set; a provider failure ends the pair as `provider_failed` and an escalation only names its target.
- **FR-012**: Mock results MUST carry the mock label everywhere they are reported and MUST never be counted as real model results.
- **FR-013**: The judge MUST NOT change the song: it creates no revision, candidate or proposal and ignores no lock; it only appends its own judge events (append-only, same workspace transaction rules), so lock and stale-revision invariants are untouched.
- **FR-014**: Report output MUST be plain JSON text usable from the keyboard-only command line; this feature adds no studio UI, so no new keyboard or screen-reader surface exists (a later UI must reuse the core report).
- **FR-015**: Evidence for acceptance MUST come from mock judges and recorded synthetic verdicts only, labelled as such; a real flip rate is recorded only after an owner-approved cap (optional real validation, outside this feature).

### Non-goals

- No real Claude or Qwen judgement is run in this feature (no owner cap for it); real flip rates remain unmeasured.
- No automatic Claude tie-break call; escalation only names the target.
- No change to the owner's Bradley-Terry preference tally (K7 guard 4; MG-632 owns the owner loop).
- No studio UI panel; the judge is a core service plus a command.

### Key Entities

- **Judge pair**: id, one-line brief, two candidates (id + facts text).
- **Order verdict**: order (A-first or B-first), labels shown, parsed verdict (candidate, tie or invalid), confidence, decisive fact, reason code when invalid.
- **Pair decision**: outcome (winner A, winner B, tie, escalate, provider_failed), flipped, invalid, both order verdicts, escalation target.
- **Flip statistics**: per provider counts and rates, mock flag, usable flag.
- **Judge events**: write-ahead `judge.pair.request` (per order) and `judge.pair.result` (per pair) records in the song workspace event log.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the fixed set, a mock judge that always prefers the first-shown version produces a tie on 100% of pairs and a flip rate of 1.0.
- **SC-002**: On the fixed set, a mock judge that always prefers the same candidate produces 0 ties from disagreement and a flip rate of 0.0.
- **SC-003**: The command reports one row per provider with flip rate, first-position rate, counts, usable flag and mock label for 100% of providers in the input.
- **SC-004**: 0 network connections and 0 real provider requests are made by the feature's tests and command.
- **SC-005**: 100% of judge requests in the durable path have a committed request record before the provider sees them; 0 uncertain requests are resent.

## Assumptions

- The judge sees computed facts, not raw notes (K7, L2); producing those facts is the caller's job; the fixed set ships synthetic facts written for this fixture (no copied music).
- Default disagreement policy is tie; escalate is opt-in; the default escalation target is the owner (production strategy S7).
- Usability threshold 0.3 comes from K7 guard 3 and is configurable.
- Predecessor MG-630 may not be recorded yet; this feature does not depend on its files (divergence note).
