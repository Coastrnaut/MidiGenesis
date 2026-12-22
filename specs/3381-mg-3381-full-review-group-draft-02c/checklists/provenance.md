# Provenance Checklist: MG-3381 Bare tonic keeps the mode unspecified

**Purpose**: Requirements quality for mode-source recording, the announced key line and preset non-override
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text good enough; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are the inputs that count as "mode stated" listed (full mode word, "maj"/"min", joined "m")? [Completeness, Spec §FR-001, Edge Cases]
- [ ] CHK002 Is the behaviour for a prompt with several keys defined (which key's mode source is recorded)? [Gap]
- [ ] CHK003 Is the historical Round1 grammar's mode source defined, so pinned MG-286 reports stay unchanged? [Gap]
- [ ] CHK004 Are the unchanged lines (no key, `--key` override, mode stated) listed alongside the changed one? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK005 Is the exact new announced text given, including the quoted prompt words and the flat spelling? [Clarity, Spec §FR-002, US1 scenarios 2-3]
- [ ] CHK006 Is "default or unknown mode" resolved to one concrete behaviour (major kept, labelled a default)? [Clarity, Spec §Assumptions]
- [ ] CHK007 Is "preset default" defined as the preset's default key and its mode? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK008 Do FR-003 (value unchanged) and SC-003 (byte-identity oracle) describe the same measure? [Consistency, Spec §FR-003, §SC-003, Clarifications]
- [ ] CHK009 Does the draft's AC-3 (hyphenated accidental) appear as already met, with its proving tests named? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK010 Are SC-001's prompt sets named (MG-286 prompts, MG-2603 lowercase forms) so the 100% is countable? [Measurability, Spec §SC-001]
- [ ] CHK011 Is the planted fault stated with the tests expected to catch it? [Measurability, Spec §SC-004]
- [ ] CHK012 Are the amended CLI test names and their old and new texts recorded? [Traceability, Spec §FR-005]

## Non-Functional and Dependencies

- [ ] CHK013 Is "no provider contact" stated for every check? [Coverage, Spec §FR-006]
- [ ] CHK014 Is the boundary with MG-3329 (brief read-back) stated? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads this file and does not change it.
