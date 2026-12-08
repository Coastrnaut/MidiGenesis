# Review Checklist: Migrate E56 and E58 to the CLI with their equivalence proofs (MG-944)

**Purpose**: Requirements-quality review of the equivalence, I-input no-outcome, pinned-behaviour, failure-path, no-peek
and safety requirements before tasks and implementation
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is
done. `/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [x] CHK001 - Are all ten common conditions of the equivalence checklist traced to at least one requirement? [Completeness, Spec §FR-006..010, §FR-013..015]
- [x] CHK002 - Is row O10 (same calls with old argv, order and count per unit; recorded files listed with sha256; refusal records; extra or reordered call reported) required for both entries, including the two declared corpus calls? [Completeness, Spec §FR-004, §FR-007]
- [x] CHK003 - Is section 5.5 (fixtures only from D, S, P or I intermediates; refusal of recorded files without a same-run listing) required? [Completeness, Spec §FR-007, §FR-013]
- [x] CHK004 - Are B1 requirements complete: constants via describe, the overridable set stated (none), registered-mode refusal and result-check rejection? [Completeness, Spec §FR-011, Clarifications]
- [x] CHK005 - Is B2 (old test load-path-only diff to the --old-rev export) required for both old tests? [Completeness, Spec §FR-012]
- [x] CHK006 - Is the E56 pinned behaviour (descriptive only: no test, no p, Claude and local never pooled) required with its own test? [Completeness, Spec §US3-2, §FR-015]
- [x] CHK007 - Is the E58 pinned behaviour (funnel counts every cell, failed ones included, with the named fields) required with its own test? [Completeness, Spec §US3-3, §FR-015]
- [x] CHK008 - Is the equivalence report content (inputs and classes, per-field verdicts, constants census, silent-default census, failure-path records, path-map proposals) fully listed? [Completeness, Spec §FR-014]
- [x] CHK009 - Are all old run files of each entry named so byte-identity can be checked file by file? [Completeness, Spec §US1-2, §FR-002, §FR-003]

## Requirement Clarity

- [x] CHK010 - Is "intermediates" on I inputs defined by an explicit list (recorded studio calls, realised SMF hashes, per-cell statuses, verdict rows) and the excluded quantities named? [Clarity, Spec §US2-2, §FR-013]
- [x] CHK011 - Is the key-verdict rule source unambiguous (MG-923 rule in process, no new studio call)? [Clarity, Clarifications]
- [x] CHK012 - Is the realised SMF hash source stated (snapshot result sha256 and written, with citation) rather than left to re-hashing? [Clarity, Clarifications]
- [x] CHK013 - Is the rounding rule for 6 and 9 places defined as Python-compatible and tied to a boundary test? [Clarity, Clarifications]
- [x] CHK014 - Is "within tolerance" tied to a named tolerance source, with the exactly-equal fields listed? [Clarity, Clarifications]
- [x] CHK015 - Are required vs optional key classes defined by the emitter with a file:line citation rather than by migrator choice? [Clarity, Spec §FR-008]
- [x] CHK016 - Is the E58 cause regex and its quoted-string exclusion stated exactly? [Clarity, Spec §FR-003]
- [x] CHK017 - Is the source of E58's engine seeds (and of N_SEEDS) stated so step list and analysis agree? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK018 - Are the input classes consistent across US2, FR-013, SC-002 and Clarifications (P all fields, I intermediates only, no D/S where unused)? [Consistency]
- [x] CHK019 - Is the statement "no new studio call" consistent with FR-004's recorded call list (snapshot, adherence, metrics, critique-loop plus two corpus calls)? [Consistency, Spec §FR-004, Clarifications]
- [x] CHK020 - Are the exclusion texts and order consistent between Edge Cases and the exclusion clarification (plan-hash mismatches first, then call order)? [Consistency, Edge Cases, Clarifications]
- [x] CHK021 - Are the timeouts in FR-015 the same as the old CTests' timeouts? [Consistency, Spec §FR-015]

## Acceptance Criteria Quality

- [x] CHK022 - Are SC-002..SC-006 measurable with explicit counts or percentages? [Measurability]
- [x] CHK023 - Does every verdict CTest requirement name the OK-only-on-ok or FAIL_REGULAR_EXPRESSION rule and a planted failing verdict? [Acceptance Criteria, Spec §FR-015, §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK024 - Are failure-path cases (technical failure, not_estimable, not_run) required per entry with the same unit class? [Coverage, Spec §US2-3, §FR-010]
- [x] CHK025 - Is the analysis_error path covered by a planted case, not only stated? [Coverage, Exception Flow, Spec §FR-010]
- [x] CHK026 - Are recorded-source-absent, plan-hash-mismatch, A4 not_refinable, no accepted plan, X8 mismatch, unrealised plan, fewer-than-two-plans and uncaused-mismatch cases each specified with their texts? [Coverage, Edge Cases]
- [x] CHK027 - Is the behaviour defined when the real MG-286 corpus is absent from the checkout (P only, report says so)? [Edge Case, Assumptions]

## Non-Functional, No-Peek and Safety

- [x] CHK028 - Is it required that no statistic or outcome computed on I inputs is written into a report, and is the handling of the I run folders themselves (location, not committed, not read for outcomes) specified? [No-peek, Spec §FR-013, Gap]
- [x] CHK029 - Are the holdout rules stated (never out/r6-holdout, its backup or sealed briefs; prune before any find/grep under out/ or the repository root)? [Security, Spec §FR-013]
- [x] CHK030 - Are zero provider calls, Qt-free mg_core, no attribution lines and no home paths stated (temp folder only as file names)? [Security, Spec §FR-005, §FR-016]
- [x] CHK031 - Is "Python stays a short step script" bounded (50-120 lines, no listed logic kinds)? [Clarity, Spec §FR-001, §SC-001]

## Dependencies and Assumptions

- [x] CHK032 - Are the predecessors (M1, MG-942 R1/R8/R12, MG-943 inputs_read, MG-913, MG-923, G7a/G7b, G1, G6, G4) listed with the behaviour when one is missing? [Dependency, Assumptions]
- [x] CHK033 - Is the condition-7 prerequisite (stats validated on MG-721 fixtures before use) stated? [Dependency, Spec §FR-006]

## Notes

- Items are evaluated against spec.md, plan.md, research.md and the contracts right after generation; failures are fixed
  in the spec or plan before tasks.
