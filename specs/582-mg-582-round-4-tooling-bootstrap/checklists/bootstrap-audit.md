# Bootstrap Audit Checklist: MG-582 Round 4 tooling bootstrap

**Purpose**: Reviewer-owned requirements-quality review of the Round 4 bootstrap (archive, active plan, ledger extend, audits, round-scoped reports)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer (lead) judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. Generated unchecked; `/speckit-implement` reads but never sets these markers.
Depth: standard. Audience: lead reviewer at merge time. Focus (from the request): preservation of prior records,
new pending records, green governance in both ledger states, lead-only write, atomicity, offline, privacy, evidence.

## Requirement Completeness

- [x] CHK001 Is the exact source revision of the byte-identical Round 3 archive named? [Completeness, Spec §FR-001]
- [x] CHK002 Are all sections the Round 4 active plan must carry (rules in force, index, entries, prompts, post-gate) listed? [Completeness, Spec §FR-002]
- [x] CHK003 Are all refusal conditions of the extend command enumerated, including re-append and uncommitted repository ledger? [Completeness, Spec §FR-007]
- [x] CHK004 Is every field of the `round4` block specified with its value or derivation? [Completeness, Spec §FR-009, data-model]
- [x] CHK005 Are the provenance manifest's header fields and its regeneration/check mode specified? [Completeness, Spec §FR-010]
- [x] CHK006 Are all consumers that read Round 3 text from `autocreator.md` or assume 581 identified (FR-012..FR-017)? [Completeness, Gap]
- [x] CHK007 Are negative tests required for every changed rule, not only for the extend? [Completeness, Spec §FR-018]

## Requirement Clarity

- [x] CHK008 Is "unchanged" for the 581 prior records defined as canonical-JSON equality with a defined serialization? [Clarity, Spec §FR-008, data-model]
- [x] CHK009 Is "declared total" defined unambiguously when several round blocks exist? [Clarity, Spec §FR-005]
- [x] CHK010 Is the heading-separator normalization stated precisely enough that entry equality can be checked? [Clarity, Spec §FR-003, research R3]
- [x] CHK011 Are the defaults of an appended record (next_action, real-validation scopes) stated? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK012 Are the Round 3 audit's allowance rules and the Round 4 audit's post-extend rules consistent? [Consistency, Spec §FR-011, §FR-012]
- [x] CHK013 Do the owner-review and evidence-index switching rules agree with the "no generated file changes before the extend" clarification? [Consistency, Spec §FR-016, Clarifications]
- [x] CHK014 Are the spec path rules of the binding tool and of the extend identical? [Consistency, Spec §FR-006, §FR-013]
- [x] CHK015 Is the lead-only ledger write consistent across spec, plan, quickstart and non-goals? [Consistency, Spec §Non-Goals, NFR-002]

## Acceptance Criteria Quality

- [x] CHK016 Are SC-001..SC-005 each measurable by a count or byte comparison? [Measurability, Spec §SC]
- [x] CHK017 Is "every governance check green" bounded to a named CTest selection and a named list of checkers for the post-extend state? [Measurability, Spec §SC-003, US3]

## Scenario Coverage

- [x] CHK018 Are pre-extend, extended and invalid mixed ledger states each covered by requirements? [Coverage, Spec §US3, data-model States]
- [x] CHK019 Is the dry-run scenario specified to write nothing? [Coverage, Spec §US2]
- [x] CHK020 Is the lead's full command sequence, including regeneration after the extend, documented? [Coverage, Clarifications]

## Edge Case Coverage

- [x] CHK021 Are lead ledger changes between merge and extend addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK022 Is shallow-clone / missing-revision behaviour (no silent pass) required for both audits? [Edge Case, Spec §Edge Cases]
- [x] CHK023 Are later owner wording edits to Round 4 entries addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK024 Is the Round 3 handoff's treatment of pending Round 4 records specified? [Edge Case, Spec §FR-015]

## Non-Functional Requirements

- [x] CHK025 Is atomic replacement of the ledger file required, with no partial write on refusal? [Durability, Spec §FR-008, §FR-007]
- [x] CHK026 Is "no network, no provider call" stated for every new or changed tool? [Offline, Spec §NFR-001]
- [x] CHK027 Are privacy constraints (no personal paths, keys or e-mail addresses in new files) covered? [Privacy, Gap]
- [x] CHK028 Are time bounds for the new checks stated? [Performance, Spec §NFR-003]

## Dependencies and Assumptions

- [x] CHK029 Is the dependency on full git history (baseline revisions) documented? [Dependency, plan Technical Context]
- [x] CHK030 Are the chosen Round 4 real-validation sub-gates marked as reversible lead defaults rather than owner decisions? [Assumption, research R5]
- [x] CHK031 Is the evidence expected for MG-582 (red-phase log, checker logs, simulated extend run) specified? [Evidence, Gap]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; tooling bootstrap verified by the extend simulation and the round4 migration audit
