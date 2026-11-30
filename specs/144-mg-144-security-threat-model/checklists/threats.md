# Threat Model Requirements Quality Checklist: MG-144 Security threat model

**Purpose**: Validate that the threat-model requirements are complete, precise and honest before implementation
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean implementation is complete.

## Threat Coverage

- [x] CHK001 Are all entry points named in the input (prompts, model output, tool requests/responses, provider redirects, secrets, filesystem, extensions) listed as required register areas? [Completeness, Spec §FR-001]
- [x] CHK002 Is a minimum count and category spread for entries stated so coverage is measurable? [Measurability, Spec §SC-001]
- [x] CHK003 Are malformed project/MIDI/JSON input and supply-chain/model download threats in scope rather than implied? [Coverage, Spec §FR-001]
- [x] CHK004 Is operating-system hardening explicitly excluded so scope is bounded? [Clarity, Spec §Assumptions]

## Mitigation Traceability

- [x] CHK005 Is "registered automated test" defined precisely enough (by CTest name, registered in build definitions) that existence can be checked mechanically? [Clarity, Spec §Clarifications, §Edge Cases]
- [x] CHK006 Is the rule for entries with several mitigations of mixed status (weakest status wins) stated? [Consistency, Spec §Edge Cases]
- [x] CHK007 Is the valid range for planned feature identifiers specified? [Clarity, Spec §FR-003]
- [x] CHK008 Are required entry fields listed completely and consistently between FR-002 and Key Entities? [Consistency, Spec §FR-002, §Key Entities]

## Surface Policy Precision

- [x] CHK009 Are the scanned code paths enumerated rather than described loosely? [Clarity, Spec §Clarifications]
- [x] CHK010 Are the three forbidden surface classes (shell, unallowlisted process launch, raw socket outside guarded transport) each defined and each given a seeded detection criterion? [Measurability, Spec §FR-005, §SC-003]
- [x] CHK011 Is the allowlist required to name file, call and justification, so legitimate launches cannot be allowlisted silently? [Completeness, Spec §Edge Cases, §Key Entities]

## Honesty of Open Risks

- [x] CHK012 Does the spec require that unimplemented protections are recorded as planned with the closing feature, not as implemented? [Completeness, Spec §FR-006]
- [x] CHK013 Are the known future mitigations (credentials, SSRF/DNS, consent, MCP permissions, tool fuzzing) named as planned dependencies? [Dependency, Spec §Assumptions]
- [x] CHK014 Is the likelihood/impact scale defined and explicitly not a quantitative risk score, avoiding false precision? [Clarity, Spec §Clarifications]

## Document Integrity

- [x] CHK015 Is the human-readable model required to be generated from the register with a staleness check, so it cannot drift? [Measurability, Spec §US3, §SC-004]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
