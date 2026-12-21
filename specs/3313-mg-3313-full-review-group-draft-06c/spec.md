# Feature Specification: MG-3313 A request whose usage is unknown is recorded as unknown, not zero

**Feature Branch**: `feat/g-runs-3`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-3313 Full-review group DRAFT-06c. AC-1: request recorded as usage unknown, not zero [pg codex-wave-010:56]."

**Source**: full review trace pg codex-wave-010:56 (reader row on `exploratory-closeouts-deviation-002.md`): keep observed
usage apart from missing usage in the raw generation event; a registered count can be zero while the evidence of what the
model used stays unknown.

**What exists**: the workspace provider audit (MG-1182 family) already stores `usage_known` with empty counts, the budget
settlement keeps `usageKnown`, the usage table (`usage.tsv`) writes `-` for unreported values, and the song-plan
provenance keeps `usageReported`. **The gap**: the raw request rows of a fullsong run (`wire.jsonl` in the run's
`records/` folder, MG-1134) hold plain token counts that start at zero, so a request whose provider reported no usage
is written as `input_tokens 0, output_tokens 0`, the same bytes as a request that really used nothing.

## Clarifications

### Session 2026-12-21

Autonomous run (group-agent rules): documented reversible defaults, no owner questions.

- Q: Should an unknown count be left out of the row or written as null? → A: Written as null, with `usage.reported`
  false, so every row has the same keys and a reader that looks for the number finds "no value", not a missing key.
- Q: Does a provider usage report with only one of the two counts count as reported? → A: No; the request path's
  usage flag is all-or-nothing (`reported`), so such a request is recorded as usage not reported.
- Q: Is the usage table (`usage.tsv`) or the provider audit changed? → A: No; both already write unknown usage as
  unknown (`-` and `usage_known 0`). Only `wire.jsonl` changes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader of the run records can tell unknown usage from zero (Priority: P1)

A researcher or engineer reads the raw request rows of a fullsong run to count what the model used. A request whose
provider sent no usage report shows as usage unknown, with no token numbers; a request that reported zero shows zero.

**Why this priority**: it is the whole ask; a zero that means "not reported" biases every usage and reached-model count.

**Independent Test**: write the records of a planted run with three requests (usage reported with counts, usage
reported as zero, usage not reported) and read `wire.jsonl` back.

**Acceptance Scenarios**:

1. **Given** a request whose provider reported 10 input and 2 output tokens, **When** the records are written,
   **Then** its row says usage reported, input 10, output 2.
2. **Given** a request whose provider reported 0 and 0, **When** the records are written, **Then** its row says usage
   reported, input 0, output 0.
3. **Given** a request whose provider reported no usage, **When** the records are written, **Then** its row says usage
   not reported and carries no token numbers (null), never 0.
4. **Given** a planted writer that puts 0 for an unknown request, **When** the oracle reads its rows, **Then** the
   oracle refuses it (the test must reject).

### Edge Cases

- Only one of the two counts known: the row is usage not reported for both (a half report is not a usage report);
  the known number is not invented into the other.
- A request answered from a checkpoint (no new send): its usage is whatever the checkpoint recorded; unknown stays
  unknown.
- Old run folders written before this feature keep their bytes; nothing rewrites them.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A request record of a fullsong run MUST keep whether the provider reported usage, separately from the
  token counts.
- **FR-002**: Each `wire.jsonl` row MUST carry `usage.reported` (true or false). When true, `usage.input_tokens` and
  `usage.output_tokens` are the reported whole numbers (zero allowed). When false, both are null.
- **FR-003**: A request record built without a usage report MUST default to usage not reported (never a silent zero).
- **FR-004**: Usage MUST change only the `usage` object of `wire.jsonl` rows (and so the hash of `wire.jsonl` in
  `manifest.json`); every other file of the records folder has the same bytes whether usage is reported or not.
- **FR-005**: A named test MUST pass on the real writer for the three cases of User Story 1 and MUST reject a planted
  row set where an unknown request carries 0.

### Key Entities

- **Request record**: one provider request of a window: ids, hashes, stop reason, success, source, wall time, and its
  usage (reported or not; input and output tokens when reported).
- **Wire row**: the line of `wire.jsonl` written from one request record.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted run, 3 of 3 rows match their case exactly (reported counts, reported zero, unknown null).
- **SC-002**: The planted zero-for-unknown row set is refused by the oracle 1 time out of 1.
- **SC-003**: Writing the planted run once with every request's usage reported and once with every request's usage
  not reported gives byte-equal files except `wire.jsonl` and `manifest.json` (which holds the hash of `wire.jsonl`);
  the existing checks of `core.fullsong_records` stay green.

## Assumptions

- The field name `reported` matches `ai::TokenUsage::reported`, the provider-side flag the request path already has.
- No reader of `wire.jsonl` in the product sums its token numbers; the corpus reader copies them through, so null
  passes as null.
- No provider and no real model are used: the test runs on planted records only.
- Mock and replay requests follow the same rule (their usage is whatever the mock reported).
