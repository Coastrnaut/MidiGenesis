# Build Requirements Quality Checklist: Evidence build freeze

**Purpose**: Unit tests for the requirements of MG-769 (domain set: build) before tasks and implement
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)
**Audience / depth**: autonomous feature agent and the lead at merge; merge gate

Ownership note: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the
implementation is done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [ ] CHK001 - Does every user story have Given/When/Then scenarios, including negative ones? [Completeness, Spec §User Scenarios]
- [ ] CHK002 - Are all record fields the acceptance requires (freeze commit, per-configuration preset, extra flags, compiler version and flags, engine version, bin-root, fixture-set hash, holdout hash file, parser decisions, binary sha256) listed in one place? [Completeness, Spec §US1, Data model]
- [ ] CHK003 - Are the four later freeze preconditions MG-890, MG-891, MG-894 and MG-895 named with a one-line description and their amendment source? [Completeness, Spec §Freeze preconditions]
- [ ] CHK004 - Is the refusal behaviour defined for every precondition (predecessor open, later id open or absent, parser input undecided, commit not on main)? [Completeness, Spec §US1, Contract]
- [ ] CHK005 - Are the CLIs to build and check per configuration specified? [Completeness, Plan §Design 2]
- [ ] CHK006 - Is the behaviour before the freeze (no record) specified for all three checks? [Completeness, Spec §US3 scenario 6, D2]
- [ ] CHK007 - Is the re-freeze path (build-changing feature after the freeze, supersedes, deviation, rerun) specified? [Completeness, Spec §Edge Cases, Data model]

## Requirement Clarity

- [ ] CHK008 - Is "build input" defined with an exact path list, including the tests/ exception? [Clarity, Spec §US3, Plan A5]
- [ ] CHK009 - Is "freeze commit" defined (which commit, and the record field that holds it)? [Clarity, Spec §FR-012, Plan A3]
- [ ] CHK010 - Is "the generated predecessor list" defined as the full ledger list of MG-769 with its count at writing? [Clarity, Spec §Freeze preconditions]
- [ ] CHK011 - Is "merged" for a predecessor made checkable (which revision must be an ancestor of which commit)? [Clarity, Spec §FR-001, Research R5]
- [ ] CHK012 - Is the match key of a build (fields compared, fields informational) stated unambiguously? [Clarity, Spec §Clarifications, FR-006, FR-007]
- [ ] CHK013 - Are the /fp:fast and Qt splits stated as checkable values per configuration? [Clarity, Spec §US2 scenario 3, Data model]
- [ ] CHK014 - Are measurable success criteria given (counts, test names, pass condition)? [Measurability, Spec §Success Criteria]

## Requirement Consistency

- [ ] CHK015 - Do the FRs agree with the Clarifications (no sha256 matching, detached worktree, who records)? [Consistency]
- [ ] CHK016 - Do the plan Assumptions agree with the spec's reversible decisions D1-D4? [Consistency, Plan §Assumptions]
- [ ] CHK017 - Is the record field naming consistent between spec, data model, contract and the existing runner's reader (source_commit, configurations, clis)? [Consistency, Plan A3]
- [ ] CHK018 - Is the parser-input rule consistent with the current parser-inputs record (tempo branch may be merged or excluded)? [Consistency, Spec §FR-003]
- [ ] CHK019 - Is the statement that this feature's commits change no build input consistent with the chosen files (tests/ CMake only)? [Consistency, Spec §FR-012, Plan §Files]

## Error and Exit-Code Semantics

- [ ] CHK020 - Are only the R6-061 exit classes (0, 2, 3, 5) used, with no new code? [Consistency, Spec §FR-013, Contract]
- [ ] CHK021 - Are verdicts carried in the JSON `outcome` field with a defined outcome list for both commands? [Completeness, Contract]
- [ ] CHK022 - Is the `not_run: wrong_build` wording of the runner reused rather than redefined? [Consistency, Spec §FR-007]
- [ ] CHK023 - Is the behaviour defined when git history is missing (no silent pass)? [Edge Case, Spec §Edge Cases]
- [ ] CHK024 - Is the behaviour defined when one configuration's build fails part-way (no record written)? [Edge Case, Spec §Edge Cases, Contract]

## Traceability

- [ ] CHK025 - Does every acceptance item of the ledger map to a named test (governance.r6_evidence_build_record, governance.r6_evidence_build_after_products, governance.r6_evidence_build_configurations)? [Traceability, Spec §US1-US3]
- [ ] CHK026 - Is the evidence file named (.autonomy/evidence/MG-769/evidence-build-check.json) with its contents? [Traceability, Plan §Technical Context, Quickstart]
- [ ] CHK027 - Is the freeze task that waits for MG-890, MG-891, MG-894 and MG-895 required to stay open until they pass? [Traceability, Spec D1]

## Constraints

- [ ] CHK028 - Is the Qt-free core rule addressed (no core change; core-release must report no Qt)? [Constraint, Plan §Constitution Check]
- [ ] CHK029 - Is the offline default stated (no provider, no outbound connection, 0 USD)? [Constraint, Spec §FR-014]
- [ ] CHK030 - Is it stated that the sealed holdout folder and its backup are never opened, listed, read or hashed, and only the committed hash file is hashed? [Constraint, Spec §FR-011, D4]
- [ ] CHK031 - Are privacy rules for the record stated (no credentials, no machine-specific absolute paths)? [Constraint, Spec §FR-015]
- [ ] CHK032 - Is "never in a slot" stated with the place the build happens instead? [Constraint, Spec §FR-004]
- [ ] CHK033 - Are the CPU rules for the build (below-normal, -j 8, build token) stated? [Constraint, Plan A7]

## Notes

- Items generated unchecked; reviewed in step S4.1 against spec.md, plan.md, data-model.md and contracts/.
