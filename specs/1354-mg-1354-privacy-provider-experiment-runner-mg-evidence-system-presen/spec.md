# Feature Specification: Present bench records honestly: unverified endpoint models and replayed cells (MG-1354)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1354-mg-1354-privacy-provider-experiment-runner-mg-evidence-system-presen`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1354 (CAP-0068; units R-IDEA-23303, R-IDEA-43809; nearest MG-1109, MG-589, MG-956), experiment runner
(mg_evidence), actor system, capability present, class privacy-provider-consent-spend, started under owner decisions
311 and 323. Acceptance:

- AC-1 mark a compatible-endpoint model unverified: the served model is labelled as the endpoint's unverified claim.
  Test `backlog.cap_0068.ac01_mark_compatible_endpoint_model_unver` [fail: recording the claimed name as verified].
- AC-2 mark a replayed cell in a bench record: replayed cells are flagged; USD sums exclude them. Test
  `backlog.cap_0068.ac02_mark_replayed_cell_bench_record` [fail: replayed cells counted twice in the USD total].

The ledger notes say "corrected AC text pending"; this spec follows the acceptance text as written.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Which provider names count as "a compatible endpoint"? → A: Every provider the run summary names other than
  `claude` (today `local`: LM Studio on loopback or an approved compatible endpoint); a provider name the tool does not
  know is labelled `endpoint_claim_unverified` too, never `provider_reported`.
- Q: Is a partly replayed cell excluded whole, or split? → A: Excluded whole. The row's USD is computed from all of the
  cell's tokens and cannot be split into sent and replayed parts; the sent spend is visible in `charged_usd_wire`.
- Q: Where does the presentation read from? → A: One bench run folder: its `result.json` (command `bench`, provider,
  requested model, mock, wire-log totals) and its `cells.jsonl` rows; any other command's folder is refused.
- Q: What are the exit codes? → A: 0 presented, 7 refused input (not a bench folder, damaged row, duplicate cell, sealed
  path), 3 unreadable, 2 usage.
- Q: Does the bench change its USD or its resume behaviour? → A: No. It only adds the replay count to each row; every
  existing field, the resume rule and the result summary stay as they are.

## Background

The comparative benchmark's real-model arms write one row per cell (arm, prompt, seed, the model the provider named in
its answer, requests, tokens, USD) and a run summary. Two things in those records can mislead a reader:

1. A local or OpenAI-compatible endpoint names its model itself. That name is a claim the endpoint makes; nothing checks
   it. A report that shows it like the Claude API's model id reads as if the model were known.
2. A bench run with a checkpoint replays saved answers when it is restarted. A cell whose answers were served from the
   checkpoint was paid for by an earlier process; its row's USD is worked out from the replayed tokens, so adding up the
   rows counts that money a second time.

This feature adds a read-only presentation of a bench run in the evidence tool that labels every served model by where
the name came from and flags replayed cells, keeping them out of the USD totals; and it makes the bench write down how
many of each cell's requests were replayed, which it does not record today.

**Who runs what**: bench runs with a real model are owner- or operator-run only; no agent runs one. The presentation
reads recorded runs (planted mock-made records in the tests) and never starts a run, a provider or a connection.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The endpoint's model name is shown as its unverified claim (Priority: P1)

A researcher presents a bench run made against a local or compatible endpoint. Each cell's model is shown with the label
"endpoint claim, unverified"; the run's own requested model name is shown beside it. A Claude API run shows its model as
"reported by the provider". No label anywhere says "verified".

**Why this priority**: AC-1.

**Independent Test**: present a planted local-endpoint run and a planted Claude run; the local run's cells carry the
unverified-claim label, the Claude run's the provider-reported label, and the word "verified" appears only as
"unverified".

**Acceptance Scenarios**:

1. **Given** a bench run against a local endpoint whose answers name the model "m-x", **When** presented, **Then** each
   cell shows model "m-x" labelled `endpoint_claim_unverified` and `model_verified` false.
2. **Given** a bench run against the Claude API, **When** presented, **Then** each cell shows its model labelled
   `provider_reported`, and `model_verified` false (the tool verifies nothing).
3. **Given** a cell whose served model differs from the run's requested model, **When** presented, **Then** it is listed
   as `model_differs` without changing either name.
4. **Given** a mock run, **When** presented, **Then** every cell is labelled `mock` and never counted as a real model's
   evidence.

---

### User Story 2 - Replayed cells are flagged and kept out of the USD totals (Priority: P1)

A researcher presents a bench run that was restarted with a checkpoint. Cells whose answers were served (wholly or in
part) from the checkpoint are flagged `replayed`. The USD total of the run adds only cells that were not replayed; the
replayed cells' USD is reported on its own line, and the money the run's wire log shows as charged is reported beside it
as the spend actually sent.

**Why this priority**: AC-2.

**Independent Test**: a planted run of 4 cells, 1 replayed; the presented total is the sum of the 3 others, the replayed
USD appears only on its own line.

**Acceptance Scenarios**:

1. **Given** a bench row with 2 replayed requests, **When** presented, **Then** the cell is flagged `replayed` with the
   count 2.
2. **Given** 4 cells of 1.0 USD each with one replayed, **When** presented, **Then** `usd_total` is 3.0 and
   `usd_replayed_excluded` is 1.0 (the planted fault "replayed cell counted twice" gives 4.0 and fails).
3. **Given** a run whose wire log records 3.0 USD charged, **When** presented, **Then** `charged_usd_wire` 3.0 is
   shown beside the cell total.
4. **Given** a bench run made before replay counts were recorded, **When** presented, **Then** each cell's replay state
   is `unknown`, the totals are added as before, and the report names how many cells have an unknown replay state.

### Edge Cases

- A row whose cell has zero requests (refused before sending): not replayed, 0 USD.
- A cell repeated in the rows file (a broken resume): refused, naming the cell, rather than summing it twice.
- A run with no checkpoint: no cell is replayed (count 0).
- Damaged rows or summary: refused; nothing presented.
- The report holds labels, counts and amounts only: no prompt, answer, request id, key label, account or absolute path.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The evidence tool MUST offer a read-only presentation of a bench run folder (its run summary and cell
  rows) listing per cell: arm, prompt id, seed, served model, model label, `model_verified`, replay state and USD.
- **FR-002**: A served model from any provider other than the Claude API MUST be labelled `endpoint_claim_unverified`;
  from the Claude API `provider_reported`; from a mock run `mock`. `model_verified` MUST be false in every case.
- **FR-003**: A cell whose served model differs from the run's requested model MUST be listed as `model_differs`.
- **FR-004**: The bench MUST record, in each cell row, how many of the cell's requests were served from the checkpoint
  (0 without a checkpoint); nothing else in the row or in the run's behaviour changes.
- **FR-005**: A cell with one or more replayed requests MUST be flagged `replayed`; `usd_total` MUST add only cells
  that are not replayed, and the replayed cells' USD MUST be reported as `usd_replayed_excluded`.
- **FR-006**: The presentation MUST show the run's wire-log charged USD beside the totals when the summary holds it.
- **FR-007**: A row without the replay count (older runs) MUST take the old route: replay state `unknown`, counted in
  the totals as before, with the count of unknown cells reported.
- **FR-008**: A cell key (arm, prompt, seed) appearing twice MUST be refused.
- **FR-009**: The presentation MUST read only the named folder, write nothing but its report, start no program, read
  no credential or environment variable and open no connection; the report holds identifiers (arm, prompt id, seed),
  labels, counts and amounts only.
- **FR-010**: Tests MUST use planted mock-made records only, with zero outbound connections; mock records never count
  as real-model evidence.

### Key Entities

- **Bench run**: provider, requested model, mock flag, wire-log totals (charged USD).
- **Cell row**: arm, prompt id, seed, served model, requests, tokens, USD, replayed request count (new).
- **Presented cell**: the row plus model label, `model_verified`, replay state.
- **Presentation report**: presented cells, `usd_total`, `usd_replayed_excluded`, `charged_usd_wire`, counts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a planted local-endpoint run, 100% of cells are labelled `endpoint_claim_unverified`, and 0 cells of
  any planted run have `model_verified` true.
- **SC-002**: On a planted run of 4 cells of 1.0 USD with 1 replayed, `usd_total` is exactly 3.0 and
  `usd_replayed_excluded` exactly 1.0.
- **SC-003**: An older run without replay counts is presented with every cell `unknown` and the same total as the plain
  sum of its rows.
- **SC-004**: Tests make 0 outbound connections and start 0 provider processes.

## Traceability

- AC-1 → User Story 1, FR-001..FR-003, SC-001. AC-2 → User Story 2, FR-004..FR-008, SC-002, SC-003. Privacy, offline,
  old route → FR-007, FR-009, FR-010, SC-004.

## Assumptions

- The bench rows and run summary are those the paid client's bench command writes today; only the replay count is new.
- Verifying what model an endpoint really serves is out of scope (no probe exists that could prove it); the honest
  label is the deliverable.
- Sibling MG-1352 and MG-1351 read the same client's wire logs for other purposes; this feature reads only the bench
  summary and rows.
