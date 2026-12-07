# Portability and Build Configuration Checklist: Linux presets (MG-983)

**Purpose**: Requirements-quality review of the Linux preset, determinism-flag and Windows-identity requirements
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item; it does not mean the
implementation is done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [ ] CHK001 - Are all required preset names listed for both compiler families (configure, build and test)? [Completeness, Spec §FR-001, §FR-004]
- [ ] CHK002 - Is the set of forbidden floating-point and code-generation flags enumerated exactly? [Completeness, Spec §FR-007]
- [ ] CHK003 - Is the set of files scanned for forbidden flags bounded explicitly? [Completeness, Spec §FR-007]
- [ ] CHK004 - Are the planted negative cases of each governance test enumerated with their count? [Completeness, Spec §FR-009, §FR-010, §SC-002, §SC-003]
- [ ] CHK005 - Is the Qt discovery behaviour on Linux specified, including the no-download rule? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK006 - Is "no version pin" defined precisely enough to judge a compiler name (plain names only)? [Clarity, Spec §FR-002]
- [ ] CHK007 - Is it clear that `-fno-fast-math` is permitted while `-ffast-math` is forbidden, and that comments are not scanned? [Clarity, Spec §Edge Cases]
- [ ] CHK008 - Is "refuses MinGW" defined as an observable configure outcome? [Clarity, Spec §FR-008, Clarifications]
- [ ] CHK009 - Is the warnings-as-errors setting for Linux stated with its end condition and owner feature? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK010 - Do the preset names in the spec match those already assumed by the L2 scripts (host rule, gate, slot)? [Consistency, Spec §Assumptions, contracts/linux-presets.md]
- [ ] CHK011 - Is the preset count in SC-002 consistent with FR-001 and FR-004 (2 x (2 + 5 + 4) = 22)? [Consistency, Spec §SC-002]
- [ ] CHK012 - Are the Linux test-preset execution settings consistent with the Windows test presets? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [ ] CHK013 - Is Windows byte-identity measurable (append-only preset diff, unchanged MSVC branch, full Release ctest)? [Measurability, Spec §FR-012, §SC-004]
- [ ] CHK014 - Is each success criterion verifiable on the Windows host available to this feature? [Measurability, Spec §SC-001..§SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK015 - Is the behaviour for a Linux host without Qt 6 specified for both full and core presets? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Is the out-of-scope status of the fp-fast-probe experiment arm stated with its reason? [Coverage, Spec §Edge Cases]

## Honesty and Dependencies

- [ ] CHK017 - Are the Linux results this feature cannot verify listed explicitly, with the feature that first verifies them? [Honesty, Spec §Verification limit, §SC-005, §FR-011]
- [ ] CHK018 - Is the dependency on the L2 preset family names and the L4 CI job documented? [Dependency, Spec header, §FR-005]
- [ ] CHK019 - Is the Qt-free core requirement on Linux stated without claiming a Linux run? [Consistency, Spec §FR-011]

## Notes

- Evaluated by the feature agent right after generation (CLAUDE.md "Review checklists before implement").
