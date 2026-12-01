# Architecture Guide Requirements Checklist: MG-577

**Purpose**: Unit tests for the requirements of the developer architecture guide
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement quality satisfied, not that the work is
done. `/speckit-implement` reads this state but never changes the markers.

## Requirement Completeness

- [ ] CHK001 - Are all five scope areas (workspace service, command bus, state graphs, render backends, extension contracts) required as separate sections? [Completeness, Spec §FR-001..FR-005]
- [ ] CHK002 - Is the dependency-rules table required to cover exactly the rule file's rules? [Completeness, Spec §FR-006]
- [ ] CHK003 - Is the ADR index required to cover every ADR file in both folders? [Completeness, Spec §FR-007]
- [ ] CHK004 - Are the error codes the guide must explain listed? [Completeness, Spec §Error states]

## Requirement Clarity

- [ ] CHK005 - Are "command bus" and "state graph" defined in terms of existing components rather than new ones? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is "no competing authority" made checkable (named rules, inventory link, legacy labelling)? [Clarity, Spec §FR-010, Clarifications]

## Requirement Consistency

- [ ] CHK007 - Are the guide's layer statements required to agree with boundaries.md and the ADRs rather than restating them? [Consistency, Spec §Divergence note]
- [ ] CHK008 - Is the treatment of legacy paths consistent with ADR R3-0001's ownership table? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK009 - Can SC-002 (100% of rules and ADRs) be measured mechanically? [Measurability, Spec §SC-002]

## Scenario Coverage

- [ ] CHK010 - Are the thread and transaction boundaries (writer thread, readers, UI thread role) required? [Coverage, Spec §FR-001, FR-004]
- [ ] CHK011 - Is the render fallback scenario (context loss, remote session) covered? [Coverage, Spec §US3]
- [ ] CHK012 - Is the extension author's path for a new provider adapter or tool covered? [Coverage, Spec §US4]

## Non-Functional Requirements

- [ ] CHK013 - Are offline and no-code-change constraints stated? [Non-Functional, Spec §NFR-001]
- [ ] CHK014 - Is accessibility of rendering (hit testing and accessible note list independent of the backend) addressed? [Gap]

## Dependencies & Assumptions

- [ ] CHK015 - Is the divergence from the unrecorded predecessor chain documented? [Dependency, Spec §Divergence note]

## Additional coverage (checklist run 2026-12-01)

- [ ] CHK016 - Are lock and stale-revision invariants of the commit path required to be stated with their error codes? [Coverage, Spec §FR-001, Error states]
- [ ] CHK017 - Are durability boundaries (network and generation outside transactions; results committed before shown) required? [Gap, Spec §FR-001]
- [ ] CHK018 - Is the network boundary (only the guarded transport creates network objects; core network-free) required in the guide? [Coverage, Spec §FR-006]
- [ ] CHK019 - Is the evidence for each statement (source fact with test) required, rather than prose only? [Traceability, Spec §FR-009]
- [ ] CHK020 - Is human control in the extension contracts (no MCP tool approves, merges or changes locks) required? [Coverage, Spec §FR-005]

## Notes

- Generated 2026-12-01 at standard depth for reviewer use. All items left unchecked for the lead.
