# Research Quality Checklist: RP-164 (X8) recorded LLM plans on the pinned build

**Purpose**: Unit tests for the requirements of the X8 study (preregistration order, measures, analysis sets, not_estimable rules, provenance, spend/network, honest reporting)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirements-quality criterion satisfied in spec/plan/contracts; it does not mean the work is done. `/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [ ] CHK001 - Is the ordering "analysis plan committed before the first measurement command" stated as a requirement with a verifiable criterion? [Completeness, Spec §FR-001, §SC-002]
- [ ] CHK002 - Are all six measures defined with their unit (plan file, cell, prompt) and their output fields? [Completeness, Spec §FR-004..FR-010, data-model.md]
- [ ] CHK003 - Is the exact input set (run directories, number of plan files per arm, recorded report) enumerated? [Completeness, Plan §Summary]
- [ ] CHK004 - Are the evidence logs (command log with full stderr, raw rows, manifest) named with their locations? [Completeness, Plan §Project Structure]
- [ ] CHK005 - Is the content of the analysis plan itself specified (design, measures, sets, scoring rules, not_estimable rules)? [Completeness, Spec §FR-001]

## Requirement Clarity

- [ ] CHK006 - Is "stated attribute" defined per attribute (tempo hint, stated key with mode rules, stated metre) with the satisfying tolerance? [Clarity, Spec §Clarifications, §FR-008]
- [ ] CHK007 - Is "declared key" defined as the project key field rather than an analyser estimate? [Clarity, Spec §US2 scenario 1]
- [ ] CHK008 - Are intention-to-treat and per-protocol defined with what counts as failure in each? [Clarity, Spec §US2, Plan D7]
- [ ] CHK009 - Are the census categories (identical, drift, not comparable) defined, including the export-version rule? [Clarity, Spec §Edge Cases, §Clarifications]
- [ ] CHK010 - Are the parser-only proxy arms defined precisely enough to be rerun (exact command options)? [Clarity, Spec §Assumptions, Plan D5]

## Requirement Consistency

- [ ] CHK011 - Is the primary/sensitivity seed split consistent between FR-008, Clarifications and the plan? [Consistency]
- [ ] CHK012 - Is the "counts, not Bernoulli intervals" rule consistent with the McNemar statistic chosen for measure 5? [Consistency, Spec §FR-011, §Clarifications]
- [ ] CHK013 - Is the plan-file count (183) consistent across spec, plan and success criteria? [Consistency, Spec §SC-001]

## Acceptance Criteria Quality

- [ ] CHK014 - Can every success criterion be checked from the committed JSON and git history alone? [Measurability, Spec §SC-001..SC-005]
- [ ] CHK015 - Is reconciliation between the markdown summary and the JSON required? [Measurability, Contract x8-results]

## Scenario and Edge Case Coverage

- [ ] CHK016 - Are rejected plans, failed LLM cells, unstated mode, unstated metre, A4 and genre covered by explicit rules? [Coverage, Spec §Edge Cases]
- [ ] CHK017 - Is behaviour specified when a pinned binary hash differs (stop, no rebuild)? [Exception Flow, Spec §FR-002]
- [ ] CHK018 - Is behaviour specified when the version-1 re-encoder self-check fails? [Exception Flow, Spec §Clarifications]
- [ ] CHK019 - Is the cross-provider contrast explicitly excluded? [Coverage, Spec §US2 scenario 3]

## Non-Functional: Spend, Network, Privacy, Provenance

- [ ] CHK020 - Are 0 USD, zero outbound connections, no provider and no reading of the API key file stated as requirements? [Spec §FR-003]
- [ ] CHK021 - Are binary, script and input hashes required in the outputs? [Provenance, Spec §FR-012, Contract]
- [ ] CHK022 - Are the files the feature must not edit listed? [Spec §FR-013]

## Honest Reporting, Dependencies and Assumptions

- [ ] CHK023 - Are the design limits stated (descriptive, one LLM sample per cell, plans from an earlier build, tuning prompts not held out)? [Assumption, Spec §Assumptions, §FR-001]
- [ ] CHK024 - Is the requirement to report nulls, drift and not_estimable plainly (never hidden) stated? [Spec §FR-007, §FR-011, §SC-004]
- [ ] CHK025 - Is the dependency on the CLI compile path's engine-fallback default (vs the benchmark's) documented as an assumption with its effect on the census? [Assumption, Spec §Assumptions, research.md R3]
- [ ] CHK026 - Is the reason A0-A3 cannot be realised documented with evidence? [Dependency, research.md R1, Spec §FR-009]

## Notes

- Items are evaluated by the reviewer after generation; unmet items are fixed in spec/plan before `/speckit-analyze`.
