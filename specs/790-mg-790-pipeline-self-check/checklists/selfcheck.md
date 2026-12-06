# Self-check Checklist: Pipeline self-check

**Purpose**: Unit tests for the requirements of MG-790 (preflight, postflight, planted defects, offline safety)
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the
implementation is done. `/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [ ] CHK001 - Are all eight checks named with their phase and pass condition? [Completeness, Spec §Definitions]
- [ ] CHK002 - Are all eight planted defects listed, each mapped to the check that must fail? [Completeness, Spec §US3]
- [ ] CHK003 - Is the behaviour of run-all on a failed preflight and a failed postflight specified? [Completeness, Spec §Clarifications, FR-005]
- [ ] CHK004 - Are the declared run-folder outputs enumerated? [Completeness, Spec §Clarifications]
- [ ] CHK005 - Is the replacement of the retired offline_probe.py secondary check stated with a reason? [Completeness, Spec §Divergence note]

## Requirement Clarity

- [ ] CHK006 - Is "outbound attempt" defined by observable endpoint properties (remote non-loopback, non-loopback bind)? [Clarity, Spec §Definitions]
- [ ] CHK007 - Is "a result with outcome, interval and MDE" defined for census and contrast entries? [Clarity, Spec §Clarifications]
- [ ] CHK008 - Is the comparison basis of the fixture and binary checks stated for registered and development runs? [Clarity, Spec §Definitions]
- [ ] CHK009 - Is the probe command and the polling interval stated? [Clarity, Spec §Definitions, Clarifications]

## Requirement Consistency

- [ ] CHK010 - Are exit codes consistent with R6-061 and MG-786 (verdicts in `outcome`, no new code)? [Consistency, Spec §FR-006]
- [ ] CHK011 - Is the command naming consistent with the divergence note (evidence.py selfcheck, not selfcheck.py)? [Consistency, Spec §Divergence note]
- [ ] CHK012 - Is the split between selfcheck.json (content) and selfcheck-probe.json (environment) consistent with MG-791? [Consistency, Spec §Definitions]

## Acceptance Criteria Quality

- [ ] CHK013 - Is each named test tied to its scenarios and is the planted report's content specified? [Measurability, Spec §US1-US3, Key Entities]
- [ ] CHK014 - Is "exactly the expected check fails" measurable (failed-check set per defect)? [Measurability, Spec §US3]

## Edge Cases and Safety

- [ ] CHK015 - Are a missing summary, a poller failure and non-run entry statuses covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Is it stated that the planted outbound attempt never leaves the host? [Non-Functional, Spec §FR-007, Clarifications]
- [ ] CHK017 - Is the pre-MG-769 divergence and the open run of record stated? [Dependency, Spec §Divergence note]
