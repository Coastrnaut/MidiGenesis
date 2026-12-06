# Experiment Requirements Checklist: E05 validator error rates

**Purpose**: requirements quality of MG-771 before tasks (reviewer: slot-7 agent)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean the work is done.

## Registration fidelity

- [ ] CHK001 Is the entry named with its frozen sha256, weight, claim family and moves, and stated to run unchanged? [Traceability, Spec §Input]
- [ ] CHK002 Does the plan's registered analysis match E05's primary, secondaries, test, methods, fallback, support predicate, falsifier and exclusions? [Consistency, Plan §Registered analysis]
- [ ] CHK003 Is the outcome order (not_estimable, support on raw p, contrary on the Wilson falsifier, null) defined without overlap? [Clarity, Spec §FR-005, Clarifications]
- [ ] CHK004 Is the raw p recorded only (no adjusted p) with Holm left to R6-090? [Consistency, Spec §FR-003]

## Units and data

- [ ] CHK005 Are the 18 classes and their edit rules defined precisely enough to regenerate identical items? [Clarity, Contract e05-classes, Spec §FR-002]
- [ ] CHK006 Is the item draw (song order, seed formula, skip rule) stated? [Clarity, Spec §Clarifications]
- [ ] CHK007 Are pass, reject, internal-error reject and technical failure defined by exit code? [Measurability, Spec §Clarifications]
- [ ] CHK008 Is patch-path visibility defined with its command, population and visible condition? [Clarity, Spec §Clarifications]
- [ ] CHK009 Is the MDE definition stated at the achieved n? [Clarity, Spec §FR-005, Clarifications]
- [ ] CHK010 Are the related-by-construction song pairs named with their treatment? [Coverage, Spec §Clarifications]

## Offline and privacy

- [ ] CHK011 Is it stated that no provider is contacted, 0 USD, and no product change is made? [Security, Spec §FR-007]

## Dependencies

- [ ] CHK012 Is the MG-721 dependency (method gate, `binomial_exact`) and the not_run behaviour until it lands stated? [Dependency, Spec §Divergence note]
- [ ] CHK013 Is the divergence note present with the pass condition and the open run-of-record task? [Traceability, Spec §Divergence note]
- [ ] CHK014 Is the METER 4/0 internal-error finding recorded as a finding for the lead and not fixed here? [Assumption, Spec §Assumptions]

## Acceptance

- [ ] CHK015 Is each success criterion tied to a named test or count, with the anchored ctest line? [Measurability, Spec §SC]
- [ ] CHK016 Are evidence file paths named (result.md, per-class.json, items.json, manifest under results/E-05/)? [Traceability, Spec §Divergence note, Plan]
