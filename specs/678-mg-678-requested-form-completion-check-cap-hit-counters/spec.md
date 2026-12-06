# Feature Specification: Requested-form completion check, cap-hit counters and retry alignment

**Feature Branch**: `feat/mg-674-755-checks-and-bench`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-678 (R6-045), preamble S1. Requested-form completion check, cap-hit counters and retry alignment. Why: theme T9 (Telemetry and budget); informs paper reasons C12-R1, C12-R2, C12-R3, C12-R4 (moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: budget behaviour is measurable (C12). Acceptance scenarios: Counters increment on mock cap hits; precheck refuses an over-share plan; incomplete form flagged. Failure that must be detectable: Any counter or check missing."

**Ledger scope**: Count cap hits per call class; check a whole multi-call plan against the role's share up front; after a normally ended plan compare delivered sections, length and tempo with the brief. Retry alignment is already merged on main (merge dde52f17: 5xx and timeouts are held for the person, automatic resend only for rate limits), so this feature adds a regression test for it and no retry change. Acceptance: `ctest --preset windows-msvc-release -R "^(core\.r6_cap_hits|core\.r6_plan_budget_precheck|core\.r6_requested_form)"` passes. Predecessor MG-668 (pass).

## Clarifications

### Session 2026-12-05

- Q: Are uncertain requests ever resent automatically? → A: Never for uncertain requests; unchanged (FR-006, regression test only).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Cap hits are counted per call class (Priority: P1)

An experiment runner wants to know how often each kind of call ran into a budget cap. Every time an attempt would cross a cap (requests, input tokens, output tokens, total tokens, cost, duration), the budget records one cap hit for the attempt's call class and the crossed dimension, and whether it was refused or approved.

**Why this priority**: C12 claims that budget behaviour is measurable; today only refusals in the attempt list exist, not counts per call class.

**Independent Test**: `core.r6_cap_hits` drives a budgeted mock provider into its caps with labelled requests and reads the counters; it also holds the retry regression test.

**Acceptance Scenarios**:

1. **Given** a request limit of 2 and three mock requests of call class `lead_composer`, **When** they are sent without an approver, **Then** the third is refused and the counters show `lead_composer / requests`: 1 hit, 1 refused, 0 approved.
2. **Given** an output-token limit crossed by a request of class `critic` with an approver that allows it, **When** it is sent, **Then** the counters show `critic / output_tokens`: 1 hit, 0 refused, 1 approved.
3. **Given** a request with no class label, **When** it hits a cap, **Then** it is counted under `unlabelled`.
4. **Given** attempts that cross no cap, **When** they are sent, **Then** no counter changes.
5. **Given** the merged retry rule (regression), **When** a mock call fails with 500, 502, 503, 529, 408, 504 or a timeout, **Then** it is sent exactly once and handed back (held for the person); **When** it fails with 429, **Then** it is resent automatically within the retry limit.

---

### User Story 2 - A multi-call plan is checked against the role's share before anything is sent (Priority: P1)

Before a role starts a plan of several calls, the whole plan's worst-case usage (one request each, input estimate, maximum output, cost) is compared with the role's share of what remains of the session budget. A plan over the share is refused up front naming the dimension; nothing is sent.

**Why this priority**: C12 (budget fairness); a role must not spend the remaining budget call by call.

**Independent Test**: `core.r6_plan_budget_precheck`.

**Acceptance Scenarios**:

1. **Given** a session with 10 requests left shared by 2 roles (share 5) and a plan of 6 calls, **When** the plan is prechecked, **Then** it is refused with `budget.plan_over_share` naming `requests` (share 5, plan 6) and the mock provider received nothing.
2. **Given** the same session and a plan of 5 calls within every other limit, **When** prechecked, **Then** it is admitted and the result lists the share and the plan's worst case per dimension.
3. **Given** an output-token limit whose share is smaller than the sum of the plan's maximum outputs, **When** prechecked, **Then** it is refused naming `output_tokens`.
4. **Given** unlimited dimensions (limit 0), **When** prechecked, **Then** they never refuse.
5. **Given** a share computed from remaining = limit - used, **When** earlier attempts already used part of the budget, **Then** the share shrinks accordingly (remaining divided by the roles, rounded up).

---

### User Story 3 - The delivered form is compared with the requested form after a normally ended plan (Priority: P1)

After a plan ended normally (not stopped by a budget, failure or cancellation), the delivered song's sections, length and tempo are compared with the brief. Any of the three not delivered is flagged as incomplete with the requested and delivered values.

**Why this priority**: C12-R3/R4: a budget-limited run must not pass silently as a complete song.

**Independent Test**: `core.r6_requested_form`.

**Acceptance Scenarios**:

1. **Given** a brief of 4 sections (32 bars, 100 BPM) and a delivered song with all four, **When** checked, **Then** the form is complete (sections, length, tempo each `delivered`).
2. **Given** a delivered song with only the first two sections (16 bars), **When** checked, **Then** the form is `incomplete` with `sections` and `length` flagged and the requested and delivered values shown.
3. **Given** a delivered tempo of 120 BPM for a brief of 100, **When** checked, **Then** `tempo` is flagged.
4. **Given** a plan that did not end normally, **When** checked, **Then** the result is `not_checked` with the stop reason, never `complete`.
5. **Given** a brief that states no tempo, **When** checked, **Then** tempo is `not_stated` and does not make the form incomplete.

### Edge Cases

- An attempt crossing two caps counts one hit in each dimension.
- A pace wait (requests per minute) waits instead of refusing and is not a cap hit.
- A plan of zero calls is admitted.
- Roles sharing = 0 or less is refused as an invalid request (`budget.plan_invalid`).
- The delivered song with more sections than requested is incomplete on `sections` (count differs) but not on length if within one bar.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every attempt that crosses a cap MUST increment, per crossed dimension, the cap-hit counter of its call class (the request's role label; `unlabelled` when empty) with `hits`, and `refused` or `approved`.
- **FR-002**: The counters MUST be readable from the budget ledger and as JSON (`{class: {dimension: {hits, refused, approved}}}`, sorted keys) and contain class labels and counts only.
- **FR-003**: A plan precheck MUST take the planned requests, the number of roles sharing the remaining budget and the session's limits, used totals and prices, compute the share per limited dimension as ceil(remaining / roles) for the count dimensions (requests, input_tokens, output_tokens, total_tokens) and remaining / roles for cost, sum the plan's worst case (1 request per call; input estimate; maximum output; their sum; preflight cost, where an unknown cost under a cost limit counts as over) and refuse with `budget.plan_over_share` naming every dimension over the share; it MUST send nothing. Duration is not prechecked (a plan has no worst-case duration before it runs); it is still counted as a cap hit when crossed (FR-001).
- **FR-004**: The precheck MUST be offered by the budgeted provider for its own session (limits, totals, prices) and as a pure function.
- **FR-005**: The requested-form check MUST compare, after a normally ended plan, the delivered song with the brief on sections (count and bars per section), length (within one bar) and tempo (within 0.5 BPM) using the MG-668 adherence instrument rules, and return `complete`, `incomplete` (with flagged fields, requested and delivered values) or `not_checked` (with the stop reason) when the plan did not end normally.
- **FR-006**: The retry behaviour MUST stay as merged (dde52f17): only rate limits are resent automatically; 5xx, 529, timeouts are not; a regression test pins it; no retry code changes.
- **FR-007**: All of this is in the Qt-free core, offline; tests use mock providers; reports hold labels, numbers and field values only (no prompt text, no credentials, no absolute paths); no CLI command or exit code is added.

### Key Entities

- **Call class**: the label of the role that makes a request (`unlabelled` when none).
- **Cap-hit counter**: per call class and dimension: hits, refused, approved.
- **Plan precheck**: per dimension: limit, used, remaining, roles, share, plan worst case, over.
- **Requested-form result**: status and per field (sections, length, tempo) requested, delivered, status (`delivered` | `missing` | `not_stated`).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Counters equal the planted cap hits exactly in every scenario of US1 (0 extra, 0 missing).
- **SC-002**: The over-share plan is refused before any send (mock call count 0); the within-share plan is admitted.
- **SC-003**: The incomplete deliveries are flagged on exactly the planted fields; the complete one on none.
- **SC-004**: The retry regression holds for each listed failure kind (1 send for held failures; up to the limit for 429).
- **SC-005**: The three named tests pass.

## Assumptions

- "Call class" is the MG-833 request role label (the audit's provider class is a different notion: the kind of provider, not of call).
- "Role's share" follows the coordinator's fair-share rule (remaining divided by the roles that may still use the provider, rounded up), applied per limited budget dimension.
- "Normally ended" means the caller states the plan ended without a budget, failure or cancel stop; the check does not infer it.
- Offline only, zero outbound connections, 0 USD. Evidence: the three test logs under `.autonomy/evidence/MG-678/`.
