# Build + GUI Requirements Quality Checklist: Provider cancel and timeouts (MG-832)

**Purpose**: Unit tests for the requirements of MG-832 (merge gate; audience: the feature agent and the lead at merge)
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met, not that implementation is done.

## Requirement Completeness

- [ ] CHK001 - Does every functional requirement (FR-001..FR-010) map to at least one Given/When/Then acceptance scenario? [Completeness, Spec §Requirements]
- [ ] CHK002 - Are negative scenarios written for each failure named in the spec's failure line (request after cancel refused, close waits for the provider timeout, late ok answer dropped)? [Completeness, Spec §User Stories 1-3]
- [ ] CHK003 - Is the behaviour of a cancel issued while no request is in flight specified? [Completeness, Edge Case, Spec §Edge Cases]
- [ ] CHK004 - Is the behaviour of a cancel arriving after the provider already answered specified? [Completeness, Edge Case]
- [ ] CHK005 - Are tool-loop turns covered by the late-answer requirement as well as single requests? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK006 - Is "within 2 s" defined with the condition under which it applies (provider honours cancellation)? [Clarity, Spec §FR-003/FR-004]
- [ ] CHK007 - Is "uncertain request" defined (sent, stopped before its answer, outcome unknown, may be charged)? [Clarity, Spec §Assumptions]
- [ ] CHK008 - Is "late result" defined with the data it keeps (arrival time, tokens, cost)? [Clarity, Spec §Key Entities]
- [ ] CHK009 - Are the provider timeouts the deadline is compared with named with values (120 s Claude, 300 s local)? [Clarity, Spec §FR-006]
- [ ] CHK010 - Is the 90 s answer time in the acceptance scenarios stated as simulated (no real waiting) so it is measurable in a test? [Clarity, Measurability, Plan §Test design]

## Requirement Consistency

- [ ] CHK011 - Do the requirements agree with the Clarifications (no resend, scripted only, offline, 0 USD)? [Consistency, Spec §Clarifications]
- [ ] CHK012 - Do plan Assumptions (idle cancel consumed by the next request) agree with spec Edge Cases and Assumptions? [Consistency]
- [ ] CHK013 - Is the plan's file list consistent with the prompt's listed files, with a reason for each listed file left unchanged? [Consistency, Plan §Project Structure]

## Error and exit-code semantics

- [ ] CHK014 - Are failure codes reused (budget.cancelled, provider.cancelled) rather than new ones invented, and are no new CLI exit codes introduced? [Consistency, Plan §Contract]
- [ ] CHK015 - Is the status text after an in-flight cancel specified with its required content (unknown outcome, may be charged, not resent)? [Completeness, Spec §FR-005]

## Traceability

- [ ] CHK016 - Does each acceptance scenario map to one of the three named tests? [Traceability, Plan §Test design]
- [ ] CHK017 - Is the evidence file named (.autonomy/evidence/MG-832/provider-cancel.md) with command, exit code, log sha256 and revision? [Traceability, Spec §Assumptions]
- [ ] CHK018 - Is the red-before requirement (each named test fails on pre-feature behaviour) stated? [Traceability, Spec §SC-005]

## Constraints

- [ ] CHK019 - Is the Qt-free core constraint stated for the ai and orchestration changes? [Constraint, Spec §FR-010, Plan §Constitution Check]
- [ ] CHK020 - Are offline default, zero outbound connections and no credentials in evidence stated? [Constraint, Spec §FR-008/FR-010]
- [ ] CHK021 - Are privacy limits on what provenance or status may contain (no prompt text, no credentials) stated? [Constraint, Plan §Constitution Check]

## GUI accessibility

- [ ] CHK022 - Is a keyboard path to Cancel specified? [Accessibility, Spec §User Story 2 scenario 5]
- [ ] CHK023 - Is the uncertain-request status required as text (non-colour cue)? [Accessibility, Spec §User Story 2 scenario 5]
- [ ] CHK024 - Are screen-reader names required for any new or changed UI controls (none added; Cancel keeps its name)? [Accessibility, Gap]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
