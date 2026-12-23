# Cost Records Requirements Checklist: Per-request cost records of a paid run (MG-1337)

**Purpose**: Unit tests for the requirements of the cost records (fixed-point arithmetic, token origin labels, charge
rule states, per-task denominator, per-key reconciliation, privacy and offline, old route, no resend or switch)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean anything is built.

## Requirement Clarity

- [x] CHK001 Is the rounding of every amount stated (which step rounds, in which direction, how often) so two readers compute the same micro-USD figure? [Clarity, Spec §FR-004] — met: FR-004 (each class rounded up once) and contracts/spend-record.md "Amounts" (classMicros = ceil(n*r/10^6), sums exact)
- [x] CHK002 Is the uncached-equivalent defined by an explicit formula naming which token classes and which rates it uses? [Clarity, Spec §FR-005, §FR-006] — met: FR-005 and contracts/spend-record.md "Amounts" (all input-side classes at the input rate plus output at the output rate)
- [x] CHK003 Is "booked" defined for every outcome, including refused, released and unresolved requests? [Clarity, Spec §Clarifications] — met after fix: Clarifications Q2 now names released requests, FR-015 gives booked for every outcome
- [x] CHK004 Is the conversion of the existing decimal prices into the fixed-point tariff specified, with what happens when a price cannot be converted exactly? [Clarity, Gap] — met after fix: FR-016 (exact conversion, at most six fraction digits, otherwise unreservable and nothing sent); research R2

## Requirement Completeness

- [x] CHK005 Are all charge outcomes (charged with reported usage, charged at worst case, held unresolved, released, unpriced, refused unsent) listed with the condition that selects each? [Completeness, Spec §FR-007] — met after fix: FR-015 lists six outcomes with their selecting condition; contracts/spend-record.md charge table
- [x] CHK006 Is the origin label rule stated for every token class, including reasoning tokens and the 1-hour cache-write share? [Completeness, Spec §FR-002, §FR-003] — met after fix: Edge Cases now state the reasoning rule and the cache-write split (1-hour share from the endpoint, 5-minute share by subtraction); FR-002, FR-003, data-model TokenCount
- [x] CHK007 Are the record fields that identify a request (request, task, role, key, lane, attempt, model, mock) all required and defined? [Completeness, Spec §FR-001] — met: FR-001 names every identifying field; data-model SpendRecord defines type and rule of each (request unique, task 1..96 chars, attempt >= 1, mock flag)
- [x] CHK008 Is it specified how the operator reads the per-task and per-key results after a run (which output, when it is written)? [Completeness, Gap] — met after fix: FR-014 (summary file beside the records, written when the run ends or stops); contract "Driver option", data-model SpendSummary
- [x] CHK009 Is the starting point of the per-key comparison defined, so spend from earlier runs is not counted as a difference? [Completeness, Gap] — met after fix: FR-009 starts from each key's amounts written at the start of the run (data-model `opening` line, research R6)

## Requirement Consistency

- [x] CHK010 Is the charge rule of the key ring and of the validation budget the same rule in the spec, the research and the contract, including for truncated answers? [Consistency, Spec §FR-007] — met after fix: FR-015, research R4 and the contract charge table now name the same rule, incl. `response.truncated` charged at the worst case (never held or released)
- [x] CHK011 Does the per-task denominator rule (attempted tasks, refused and failed included) agree between the user story, FR-008 and the clarification on rounding? [Consistency, Spec §US2, §FR-008] — met: US2 scenarios 1-2, FR-008, FR-014 and Clarifications Q4 agree (every task with a record counts, refused included; quotient rounded half up with the denominator printed); data-model TaskSummary
- [x] CHK012 Are the tariff and price source the same as MG-1336's, with no second tariff definition? [Consistency, Spec §Assumptions] — met after fix: Key Entities and Assumptions now say MG-1336's tariff form and pricing, built from the driver's prices (no second price source); plan Shared with

## Scenario and Edge Case Coverage

- [x] CHK013 Are the failure states of the record file (cannot open, already exists, write fails mid-run) specified, with what happens to the next send? [Coverage, Spec §FR-010, Edge Cases] — met after fix: FR-010 (outside the run folder, existing or unopenable file refused before the first send; a failed write stops further sends); contract "Driver option" and refusal codes
- [x] CHK014 Are overflow, negative counts and an unknown price covered with a defined result rather than 0? [Edge Case, Spec §Edge Cases] — met after fix: Edge Cases name overflow (record refused, request uncertain), negative counts (refused) and a missing price (billed absent, `unpriced`), none read as 0
- [x] CHK015 Is the rollover between keys covered in the per-key comparison, including an unresolved request on the second key? [Coverage, Spec §US3] — met: US3 scenario 1 (records on key 1, rollover, key 2 with one unresolved request), FR-009 across rollovers; data-model KeyReconciliation
- [x] CHK016 Is a mock provider's record defined so it can never count as a real model's spend? [Coverage, Spec §Edge Cases] — met: Edge Cases (mock records carry mock: true and 0 billed, never counted as a real model's); data-model `mock` field

## Non-Functional, Privacy and Safety

- [x] CHK017 Is the list of what a record must never contain (prompt, answer, key, credential, e-mail, path) explicit? [Security, Spec §FR-011] — met: FR-011 lists prompt, answer, key, credential, account e-mail and path; data-model `failure` is a code, never a message
- [x] CHK018 Is it stated that writing records never sends, retries, resends or switches a provider or key, and that reservation before send is unchanged? [Safety, Spec §FR-012] — met: FR-012 (reservation before send, no resend, no silent provider or key switch unchanged; a record never sends, retries or switches) and FR-017
- [x] CHK019 Is the old route (no record option given) defined as unchanged behaviour, with the existing ledger formats untouched? [Compatibility, Spec §FR-013] — met after fix: FR-013 now says the old route writes no record and names the one exception (FR-007/FR-017 apply to every paid run); ledger formats unchanged
- [x] CHK020 Is the place of the record file bounded (inside the run's folder, never in a repository)? [Privacy, Spec §Clarifications] — met: Clarifications Q1 (a file in the run's output folder, never in a repository) and FR-010 (a path outside the run folder is refused)

## Acceptance Criteria Quality

- [x] CHK021 Does each of the eight ledger acceptance items map to a story, a requirement and a planted failure that the spec names? [Traceability, Spec §Traceability, §SC-002] — met: Traceability maps AC-1..AC-8 to stories and FRs; SC-002 names the eight planted failures (AC-7's fixed denominator is this spec's own plant, the ledger names none)
- [x] CHK022 Is the operator-run part (paid runs, comparison with the provider's usage page) separated from the agent-doable part, with no live call planned? [Scope, Spec §Who does what] — met: "Who does what" (paid runs and the usage-page comparison are operator-run, never an agent's) and SC-004 (no provider contacted, 0 USD); quickstart "Operator use"
- [x] CHK023 Is any change in existing booking behaviour caused by the shared charge rule stated, with its direction (stricter, never looser)? [Dependency, Gap] — met after fix: FR-017 (stricter only, no booking lower, no reservation, resend or switch change); research R4 "Risk"

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
