# Audit persistence requirements quality checklist: MG-490

**Purpose**: Reviewer-owned unit tests for the MG-490 requirements (restart, exact result link, privacy, append-only, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. `/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [ ] CHK001 - Is every stored field listed with its meaning, and is the absence of any transcript field stated? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 - Are all outcome values and how each provider result maps to them defined? [Completeness, Clarifications]
- [ ] CHK003 - Is the behaviour defined when the audit cannot be stored (read-only, storage error)? [Completeness, Spec §FR-007]
- [ ] CHK004 - Is the schema upgrade path from version-2 workspaces specified? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 - Is "the exact musical result" defined as a specific stored identity rather than a description? [Clarity, Clarifications]
- [ ] CHK006 - Is it unambiguous which request (before or after redaction) the request hash covers? [Clarity, Clarifications]
- [ ] CHK007 - Are bounds for labels, tool names and request ids stated? [Clarity, data-model]

## Requirement Consistency

- [ ] CHK008 - Are the persistent audit and the MG-180 in-memory audit consistent in fields and hashing? [Consistency, plan R4]
- [ ] CHK009 - Is the append-only rule consistent with the later transcript deletion feature (MG-492 must not touch audit)? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK010 - Can "survives restart" and "links the exact result" be measured by equality and re-hashing? [Measurability, Spec SC-001, SC-002]
- [ ] CHK011 - Is "no text in rows" measurable with a known marker? [Measurability, Spec SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are refused, failed and successful exchanges all covered? [Coverage, Spec US2]
- [ ] CHK013 - Are double link, missing blob, missing revision and missing candidate covered? [Edge Case, Spec Edge Cases]
- [ ] CHK014 - Is the case without a budget binding (no attempt id) covered? [Coverage, Spec FR-001]

## Non-Functional: privacy, network, integrity

- [ ] CHK015 - Are excluded data classes (prompts, answers, tool arguments, keys, e-mail, paths) enumerated? [Privacy, Spec §FR-002]
- [ ] CHK016 - Is it explicit that auditing performs no network activity and adds no requests? [Security, Gap]
- [ ] CHK017 - Are integrity limits stated honestly (append-only in the app, not tamper-proof against file edits)? [Assumption, research R3]

## Dependencies and Evidence

- [ ] CHK018 - Is the dependency on candidate creation (MG-363) documented with today's behaviour? [Dependency, Assumptions]
- [ ] CHK019 - Are mock-only tests and the required evidence logs stated? [Traceability, quickstart]

## Notes

- Generated for reviewer use; left unchecked by the agent.
