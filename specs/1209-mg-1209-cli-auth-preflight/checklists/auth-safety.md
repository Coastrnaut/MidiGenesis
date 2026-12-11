# Auth Safety Checklist: MG-1209 CLI auth preflight

**Purpose**: Requirements-quality review of the auth preflight against owner rulings Q2, Q4 and Q6
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item; it does not mean code is done.

## Requirement Completeness

- [ ] CHK001 Is the full list of API-key variables written out, including the routing switches and the name pattern? [Completeness, Spec §Names]
- [ ] CHK002 Is name comparison (case rule) defined? [Completeness, Spec §Names]
- [ ] CHK003 Are both environment inputs (parent and caller extras) named as preflight inputs? [Completeness, Spec §FR-001]
- [ ] CHK004 Is the refusal code, kind and message content defined? [Completeness, Spec §FR-002, Contract]
- [ ] CHK005 Is the preflight log line format defined field by field? [Completeness, Spec §Names]

## Requirement Clarity

- [ ] CHK006 Is "set" defined for empty values? [Clarity, Spec §US1-4]
- [ ] CHK007 Is the order of the preflight relative to argument checks, folder creation and start stated? [Clarity, Contract]
- [ ] CHK008 Is the binary hash caching rule (keys) stated? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK009 Is the preflight consistent with the MG-1206 child filter (preflight refuses; filter stays as second guard)? [Consistency, Spec §Clarifications]
- [ ] CHK010 Is the auth mode text the same in spec, data model and the MG-1208 record? [Consistency]
- [ ] CHK011 Is apiKeyHelper handling consistent with MG-1207's apiKeySource rule? [Consistency, Spec §Edge Cases]

## Scenario Coverage

- [ ] CHK012 Are the single-variable, multi-variable and clean cases each covered? [Coverage, Spec §US1, §US2]
- [ ] CHK013 Is the unreadable-executable case covered? [Coverage, Spec §Edge Cases]
- [ ] CHK014 Is a refusal defined as "not started", never a switch to another key or backend (Q4)? [Coverage, Spec §Clarifications]

## Non-Functional (privacy)

- [ ] CHK015 Is "names only, never values" required for every output, record and message (Q6)? [Privacy, Spec §US3-2, §FR-001]
- [ ] CHK016 Is the prohibition on credential files and the credential store stated and guarded by a test? [Privacy, Spec §FR-007]
- [ ] CHK017 Is the auth mode required on every cell record (Q2)? [Evidence, Spec §FR-006]

## Dependencies & Assumptions

- [ ] CHK018 Is the source of the CLI version text (lane's `claude --version`, no-send) stated? [Assumption, Spec §Assumptions]
- [ ] CHK019 Is the dependency on MG-1206 (invoker runs the preflight first) stated? [Dependency, Spec §FR-002]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
