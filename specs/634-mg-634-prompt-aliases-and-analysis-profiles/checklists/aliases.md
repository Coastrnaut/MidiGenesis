# Requirements Quality Checklist: MG-634 Prompt aliases and analysis profiles

**Purpose**: Reviewer-owned "unit tests for English" over spec.md, plan.md and contracts before and after implementation
**Created**: 2026-12-03
**Audience / depth**: PR reviewer (lead), standard depth (defaults: no interactive answers available)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is done. Generated unchecked.

## Requirement Completeness

- [x] CHK001 - Are the three acceptance words ("lofi", "boom bap", "pop") each tied to a named expected preset or an explicit announced fallback? [Completeness, Spec §SC-001, §US1]
- [x] CHK002 - Is the content of the fallback announcement specified (what it names: fallback preset, that no genre word matched)? [Completeness, Spec §FR-004, Clarifications]
- [x] CHK003 - Are all offline prompt entry points that must carry the resolution enumerated (command line, simple studio flow, planner fallback report, lead composer, benchmark)? [Completeness, Spec §FR-005]
- [x] CHK004 - Is "every preset has analysis weights" defined against a single authoritative preset list and count (57)? [Completeness, Spec §FR-007, §SC-003]
- [x] CHK005 - Is the basis vocabulary (authored, derived:<profile>, neutral) fully defined, including the rule choosing the derived profile? [Completeness, Spec §FR-007, Plan research R7]
- [x] CHK006 - Are requirements stated for listing the alias table and inspecting a resolution without generating? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK007 - Is the normalisation rule (case, hyphen, underscore, punctuation, "&", spacing, non-ASCII) stated precisely enough to decide every test input? [Clarity, Spec §FR-002, Research R2]
- [x] CHK008 - Is "whole word" matching defined so that "popular", "rockets" and "trapped" unambiguously do not match? [Clarity, Spec §US3]
- [x] CHK009 - Is the tie-break for several matches (earliest start, then longest) unambiguous, including overlapping phrases? [Clarity, Spec §FR-003]
- [x] CHK010 - Is "also matched" defined (distinct presets, order, exclusion of the winner and of phrases inside the winning span)? [Clarity, Spec §FR-003, Data model]
- [x] CHK011 - Is the analysis "source" (explicit, project, default) defined for every input combination, including a recorded preset that is not catalogued? [Clarity, Clarifications, Gap]

## Requirement Consistency

- [x] CHK012 - Is the fallback preset consistent across spec assumptions, research R5, contracts and the announcement text? [Consistency]
- [x] CHK013 - Are the behaviour changes ("rock" -> rock, "waltz" -> folk_waltz, "hip hop" -> boom_bap) consistent between assumptions, research and edge cases, and flagged as intended changes? [Consistency, Spec §Assumptions]
- [x] CHK014 - Is the requirement that authored weight profiles stay unchanged consistent with appending derived profiles and the new basis field? [Consistency, Spec §FR-008]
- [x] CHK015 - Does the explicit-style override in the studio flow agree with the "nothing hidden" rule for an explicit --preset on the command line? [Consistency, Spec §Edge Cases, Clarifications]

## Acceptance Criteria Quality

- [x] CHK016 - Can SC-002 "0 silent fallbacks" be measured on a defined prompt test set (which prompts, which outputs)? [Measurability, Spec §SC-002]
- [x] CHK017 - Can SC-004 (every preset reachable by its own id or name) be checked mechanically against the catalogue? [Measurability, Spec §SC-004]
- [x] CHK018 - Is SC-005 specific about which fixtures/hashes may change and how a change is justified? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK019 - Are empty, whitespace-only and punctuation-only prompts covered with an expected outcome? [Coverage, Spec §US2, §Edge Cases]
- [x] CHK020 - Is a prompt naming a genre with no preset (e.g. "reggaeton") covered and distinguished from a prompt with no genre at all? [Coverage, Spec §US2]
- [x] CHK021 - Is the table self-consistency failure (alias to an unknown preset, phrase mapped to two presets) specified as a detectable defect? [Coverage, Spec §Edge Cases]
- [x] CHK022 - Is the unknown explicit weights name an error state with defined output and exit status? [Coverage, Spec §US4, Clarifications]

## Non-Functional, Safety and Invariants

- [x] CHK023 - Is "no network" stated for the resolver and analysis profiles, consistent with the offline-first rule? [Non-Functional, Spec §FR-010]
- [x] CHK024 - Is privacy addressed (prompt text not logged, persisted or sent)? [Non-Functional, Spec §NFR-003]
- [x] CHK025 - Is it stated that the feature adds no mutation path, so lock, revision, durability and approval invariants are unaffected? [Coverage, Gap]
- [x] CHK026 - Is human control preserved (explicit --preset / chosen style always wins over prompt words)? [Coverage, Spec §Edge Cases, Clarifications]
- [x] CHK027 - Are keyboard/accessibility implications for the studio surface stated (no new dialog; text in an existing accessible surface)? [Coverage, Research R6]
- [x] CHK028 - Is the performance bound for resolution quantified? [Clarity, Spec §NFR-002, Plan]

## Dependencies, Assumptions and Evidence

- [x] CHK029 - Is the predecessor divergence (MG-633 not started; base MG-635 unmerged) recorded? [Dependency, Spec §Background]
- [x] CHK030 - Are the research sources (EP-13, F1/F2, paper X2) cited with their limits? [Traceability, Research]
- [x] CHK031 - Are derived and neutral weights explicitly labelled as uncalibrated guards rather than quality judgements? [Assumption, Spec §Assumptions]
- [x] CHK032 - Is the evidence required (red-phase log, raw test logs, source revision) named? [Traceability, Gap]

## Notes

- `/speckit-implement` reads this file but does not change its markers. Left unchecked for the lead.
