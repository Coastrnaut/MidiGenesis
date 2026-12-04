# Build Requirements Quality Checklist: Independent oracles in C++, part 1 (MG-843, R6-267)

**Purpose**: Unit tests for the requirements of MG-843 (build domain set) before tasks and implementation
**Created**: 2026-12-04
**Audience/timing**: autonomous feature agent and the lead at merge; depth = merge gate; scope = this feature (out of scope per preamble P2)

`[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Does every behaviour of the feature (C++ value parity, independence rule, stable test names, Python deletion) have Given/When/Then acceptance scenarios? [Completeness, Spec §User Scenarios]
- [x] CHK002 Are negative scenarios specified for each detectable failure named in the input (value beyond tolerance, unnoticed product link)? [Completeness, Spec §US1-3, §US2-2]
- [x] CHK003 Is the full list of metric families the C++ oracle must cover stated? [Completeness, Spec §FR-001]
- [x] CHK004 Are the requirements for harnesses under tests/scripts/ (fold-in) addressed, including the case that none exists? [Completeness, Spec §Assumptions, Plan §A1]
- [x] CHK005 Is the parity record's content (both exit codes and defect lines, current tree and every planted case) specified? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK006 Are the comparison tolerances quantified per kind of value rather than "the tolerance the Python oracle used"? [Clarity, Spec §FR-001]
- [x] CHK007 Is "product code" defined precisely enough to be checked (library name pattern, include directory rule, header include rule)? [Clarity, Spec §FR-005]
- [x] CHK008 Is the oracle's summary line given verbatim so a pass regex can match it? [Clarity, Spec §FR-003]
- [x] CHK009 Is "the same values" measurable (value count, fixture count, mismatch count)? [Measurability, Spec §SC-001]

## Requirement Consistency

- [x] CHK010 Do the Clarifications (no reuse of mg_core metric code; offline, 0 USD) agree with FR-002, FR-005 and FR-009? [Consistency, Spec §Clarifications]
- [x] CHK011 Is "test names unchanged" consistent with adding the two named tests (diff = exactly two names)? [Consistency, Spec §FR-008, §SC-003]
- [x] CHK012 Do the plan Assumptions (no src/ change, product fixture text left as is) agree with the spec's scope and Known issues? [Consistency, Plan §A4, §K1]

## Error and Exit-Code Semantics

- [x] CHK013 Are the oracle's exit codes defined for pass, mismatches and unreadable input, without new product diagnostic codes? [Clarity, Contracts §oracle-cli]
- [x] CHK014 Is the behaviour specified when a product tool step fails or prints unparsable output (fail, never pass)? [Edge Case, Spec §FR-010]
- [x] CHK015 Is an empty oracle-target list specified as a failure? [Edge Case, Spec §US2-4]

## Traceability

- [x] CHK016 Does every acceptance scenario map to a named test (oracle.metric_families, governance.oracle_independence, governance.r6_oracle_metric_family_parity) and an evidence file? [Traceability, Contracts §CTest]
- [x] CHK017 Are the evidence files named (parity.md, test-name diff, logs with sha256 under .autonomy/evidence/MG-843/)? [Traceability, Spec §FR-007, Plan §Files]

## Constraints

- [x] CHK018 Are the portable-tooling constraints (standard C++20, CMake/CTest, no Windows-only headers or calls, no cmd/powershell) stated as requirements? [Constraint, Spec §FR-009]
- [x] CHK019 Are the Qt-free core, offline default and no-download constraints stated, with no credentials or private data in evidence? [Constraint, Spec §FR-009, §Clarifications]
- [x] CHK020 Is it stated that the planted product-linking targets are never built and do not change product binaries? [Constraint, Plan §A5]

## Notes

- Reviewed in step 4.1 (preamble S4.1) against spec.md, plan.md and contracts/.
