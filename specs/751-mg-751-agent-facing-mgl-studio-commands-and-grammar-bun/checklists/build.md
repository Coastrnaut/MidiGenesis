# Build Checklist: Agent-facing MGL studio commands and grammar bundle

**Purpose**: Requirements quality for the studio `mgl` commands and the MCP grammar tool (reviewer, before implement)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.
`/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [x] CHK001 Are the options, result fields and refusal codes specified for each of the six verbs? [Completeness, Spec §FR-001, Contract]
- [x] CHK002 Is the source of truth for "byte-identical to the committed grammar files" stated (which files, which formats)? [Completeness, Spec §FR-002]
- [x] CHK003 Are the fields compared for "same case results" of the byte fuzz named? [Completeness, Spec §FR-004]
- [x] CHK004 Are the repairer's permitted edits defined for every information level? [Completeness, Spec §Clarifications, §FR-007]
- [x] CHK005 Is the repair score defined with every outcome value? [Completeness, Spec §Clarifications]
- [x] CHK006 Is the MCP tool's input, output and error behaviour specified? [Completeness, Spec §FR-010, Contract]

## Requirement Clarity

- [x] CHK007 Is "every registered code" bound to a named registry (the MG-735 registry and its committed JSON)? [Clarity, Spec §FR-003]
- [x] CHK008 Is the fuzz case-count bound and its default quantified? [Clarity, Spec §FR-004]
- [x] CHK009 Is it clear which diagnostic is repaired when a plan has several errors? [Clarity, Spec §Clarifications]
- [x] CHK010 Is "within the 20-tool role subsets" stated unambiguously (added to a subset or not)? [Clarity, Spec §FR-010]

## Requirement Consistency

- [x] CHK011 Are the exit classes in FR-008 consistent with the refusal codes of the contract (no class outside the list)? [Consistency, Spec §FR-008]
- [x] CHK012 Is the default output of `validate` without `--fixes` consistent with MG-750's additive rule? [Consistency, Spec §FR-006]
- [x] CHK013 Do grammar/uniform fuzz semantics of `--cases` agree between spec and plan? [Consistency, Plan §Design 3]

## Scenario and Edge Case Coverage

- [x] CHK014 Are negative scenarios given for every verb (bad format, unknown code, bound exceeded, unreadable file, non-mock provider)? [Coverage, Spec §Edge Cases]
- [x] CHK015 Is the behaviour for a plan without errors in repair specified? [Edge Case, Spec §US3-4]
- [x] CHK016 Is the batch (`studio run --script`) requirement backed by an acceptance scenario and a named test? [Coverage, Spec §FR-009]

## Non-Functional

- [x] CHK017 Are offline, 0 USD and no-provider-call requirements stated for repair, including the refusal path? [Non-functional, Spec §FR-012, SC-004]
- [x] CHK018 Are mock labelling requirements (provider class, cost) stated so mock output is never counted as a real model? [Non-functional, Gap]

## Traceability

- [x] CHK019 Does every user story name its ctest and every FR map to a test in the plan's traceability table? [Traceability, Plan §Traceability]
- [x] CHK020 Are evidence log locations named? [Traceability, Plan §Traceability]

## Notes

- Review 2026-12-06: CHK003 (fields compared for the byte fuzz; US2-1 and FR-004 asked for per-case codes the legacy command never prints), CHK010 (MCP tool not added to role subsets), CHK013 (`--cases` for grammar/uniform) and CHK018 (mock label and 0 USD in FR-007) were fixed in spec.md before ticking; the others were met as written.
