# Feature Specification: MG-2357 Record the run setup and compare providers under one task contract (extends MG-180)

**Feature Branch**: `feat/spec-ahead-3` (spec directory `2357-mg-2357-extends-mg-180-session-audit-and-replay-privacy-provider-con`)

**Created**: 2026-12-22

**Status**: Implemented on `feat/r7-g012-privacy`; corrected against the code of 2026-12-22 before it was built

**Input**: User description: "MG-2357 extends MG-180 session audit and replay (R8-084, R-IDEA-41649). AC-1: Compare providers
under one task contract (same prompt, tools, budget) and record the full setup per run (prompt format, ...). Test
backlog.r8_084.ac01 [fail: planted: MG-180 behaviour reverted to its passed state, so this ask fails]."

**Extends**: MG-180 (pass). Today a session audit records, per provider exchange, hashes of the request and its tool
schema, provider and model identity, usage, stop reason, latency and failure. It does not record the run's setup as one
object (prompt format, tool set, budget caps, model parameters), so two runs on different providers cannot be shown to
share one task contract, and a comparison between them can silently compare unlike runs. (The ledger's acceptance text is
cut after "prompt format,"; the fields below are this spec's documented reading of "the full setup".)

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: Where is the run setup taken from: what the host intended, or what was actually sent? → A: What was sent: it is
  stamped by the recording wrapper from the first request of the run (hashes, tools, model parameters) plus the run's
  declared budget caps; a later request in the same run with a different system-prompt or tool-schema hash is recorded as
  a contract change in the setup (`contract_changed: true`), and such a run is never comparable.
- Q: What of a follow-up request with another brief? → A: The brief is the first user message. A run that later starts
  from another brief is not one task: `contract_changed` is set for that too. Follow-up turns after the same first
  message are not a change.
- Q: A request the recorder refuses itself (a wrong pinned model, an unsupported setting) was never sent; does it set the
  setup? → A: No, only a request handed to the provider does.
- Q: Temperature: no request carries one, but the local route sends one. → A: The route declares it and the setup records
  it; "absent" would be untrue for a local run. No declaration is recorded as absent.
- Q: Can someone edit the setup in the file? → A: The fingerprint is checked when the audit is read; a setup that does
  not match it is refused as a damaged audit.
- Q: Does a comparable result say which provider is better? → A: No; it lists recorded facts side by side and makes no
  quality judgement (metrics are guards, not quality).
- Q: Can the comparison read audits with transcripts? → A: Yes, but it never prints transcript text; it reads only the
  setup and record fields.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every run records its full setup (Priority: P1)

An operator or researcher runs the same task on a local model and on Claude (mocks in tests). Each run's audit carries one
run-setup record: the prompt format and template version, a hash of the system prompt and of the brief (never their text),
the tool set (names and schema hash), the output schema hash, the budget caps (tokens, cost, time, calls), the model
parameters actually sent (model id requested, effort, temperature when set, maximum output tokens), and the provider class.

**Why this priority**: Without the setup, a comparison has nothing to compare against.

**Independent Test**: Record a mock run; the audit contains a run-setup record with every field above; the record contains
no prompt or brief text; an old audit without it reads as "setup unknown".

**Acceptance Scenarios**:

1. **Given** a recorded mock run, **When** its audit is written, **Then** it contains a run-setup record with every listed
   field and its contract fingerprint.
2. **Given** an audit written before this feature, **When** it is read, **Then** it reads with setup "unknown" and is not
   rewritten.

---

### User Story 2 - Compare two runs only under one task contract (Priority: P1)

The operator compares two audits. The comparison first checks the task contract (prompt hash, tool set, output schema,
budget caps). When they match, it reports the per-provider facts side by side (model, usage, latency, outcome, accepted
score hash). When any contract field differs, it says "not comparable" and names every differing field; it never reports a
like-for-like comparison.

**Why this priority**: This is the AC's comparison; comparing unlike runs as equal is the planted failure.

**Independent Test**: Two mock audits with one contract compare as comparable; changing only the budget cap, or only one
tool, gives "not comparable" naming that field; an audit with setup unknown gives "not comparable: setup unknown".

**Acceptance Scenarios**:

1. **Given** two mock runs with the same contract on two providers, **When** compared, **Then** the result is comparable
   and lists both providers' facts.
2. **Given** two runs whose budget caps differ, **When** compared, **Then** the result is not comparable and names
   `budget`.
3. **Given** an old audit without a setup, **When** compared, **Then** the result is not comparable, reason setup unknown.

### Edge Cases

- Model parameters (effort, temperature) differ but the contract matches: comparable, with the differing parameters listed
  as run facts (the contract is the task, the parameters are part of each provider's setup).
- Two audits of the same provider: compared the same way.
- A replay audit: its setup is the recorded run's setup; replay class is shown.
- More than two audits: out of scope (pairwise only).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each recorded run MUST store one run-setup record: prompt format and template version, system-prompt hash,
  brief hash, tool names and tool schema hash, output schema hash, budget caps (tokens, cost, time, calls), requested
  model id, the model parameters sent (effort, temperature when set, maximum output tokens), provider class. Undeclared host values (prompt format, budget caps) are recorded as unknown, and parameters the request does not carry are recorded as absent.
- **FR-002**: The run-setup record MUST NOT contain prompt, brief or answer text, credentials or file paths; identity
  values pass the existing redaction rules.
- **FR-003**: The task contract MUST be the subset {system-prompt hash, brief hash, prompt format and version, tool
  hash, output schema hash, budget caps}; its fingerprint MUST be a stable hash of those fields.
- **FR-004**: A comparison of two audits MUST report comparable only when both contract fingerprints exist and are equal;
  otherwise it MUST report not comparable and name each differing contract field (or "setup unknown"). A contract field recorded as unknown on either side (undeclared prompt format or budget caps) MUST make the pair not comparable, naming that field.
- **FR-005**: A comparable result MUST list, per run, provider, provider class, mock or not, model asked for, models
  served, model parameters, calls and failures, usage with the number of calls that reported none, latency (unknown when
  any call's is unknown), outcome and accepted score hash. A result that is not comparable MUST list no run facts, so it
  can not be read as a comparison.
- **FR-006**: Audits written before this feature MUST read unchanged, with setup unknown, and MUST NOT be rewritten.
- **FR-007**: The comparison MUST be available from the studio CLI as a read-only command over two audit files, with JSON
  output; it sends nothing.
- **FR-008**: The acceptance test `backlog.r8_084.ac01` MUST fail when the setup is not recorded or when two runs with
  different contracts are reported comparable.
- **FR-009**: Tests MUST use mock and replay providers only; no provider call or spend; mocks MUST NOT count as real
  models (a comparison of mock runs is labelled mock).
- **FR-010**: The run setup MUST be stamped from what was actually sent on the run's first request plus the declared budget caps; a later request with a different system prompt, brief, tool set or output schema MUST set `contract_changed`, and such a run MUST be reported not comparable.
- **FR-011**: The comparison MUST NOT print transcript text or rank providers.
- **FR-012**: The caps recorded MUST be the ones the shared provider pipeline enforces for that run, declared by the
  pipeline itself, not by the caller.
- **FR-013**: The tool hash of the contract MUST cover each tool's name, description and input schema (the description is
  part of what the model is told); it is separate from the output schema hash.

### Key Entities

- **Run setup**: the fields of FR-001.
- **Task contract**: the subset of FR-003 and its fingerprint.
- **Comparison result**: comparable or not, differing fields, per-run facts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of runs recorded after this feature carry a run setup with every FR-001 field.
- **SC-002**: Changing any single contract field between two runs makes the comparison report not comparable and name
  exactly that field (one case per field).
- **SC-003**: 0 prompt or brief characters appear in any audit's run-setup record.

## Assumptions

- The audit format version stays 2; the run setup is a new optional audit-level object.
- What the product does today: the pipeline stamps the setup and the caps in every audit it records. No product route
  declares a prompt format yet, so audits of studio runs compare as "not comparable: prompt_format" until one does. That
  is the honest answer (the format is unknown), and it is proposed as a new id.
- No metric registry or CHART change; the comparison shows recorded facts only, it does not score.

## Notes

- Size: about 3 hours (setup record, contract, comparison, CLI command, test). Proposed split if long: MG-2357a (record
  the setup, US1) and MG-2357b (the comparison command, US2).
