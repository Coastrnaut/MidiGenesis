# Privacy Checklist: Private words stay out of what is sent, also inside JSON (MG-5320)

**Purpose**: Unit tests for the wording of the requirements, before any code
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means that an outside reader found the requirement well written, in a written report. The writer ticks nothing. `/speckit-implement` reads the boxes and doesn't change them.

## Requirement Completeness

- [ ] CHK001 Is every kind of private value listed with what happens to it today? [Completeness, Spec "What is wrong today"]
- [ ] CHK002 Is every route that sends text listed, with the ones that are not affected and why? [Completeness, Spec "Every route that sends text"]
- [ ] CHK003 Is said what a person can see of the fault today, for every preview? [Completeness, Spec "What a person can see"]
- [ ] CHK004 Are the escapes that count named one by one? [Completeness, Spec FR-001]

## Requirement Clarity

- [ ] CHK005 Is it clear which texts with two backslashes and a word stay, and that every other one is replaced as a network path? [Clarity, Spec FR-004]
- [ ] CHK006 Is it clear which of two readings wins when `\n` can be a line break or a folder? [Clarity, Spec Clarifications, Edge Cases]
- [ ] CHK007 Is "the preview shows what is sent" given as characters, size and fingerprint? [Clarity, Spec FR-008]

## Requirement Consistency

- [ ] CHK008 Do FR-003 and the edge cases agree about what may be lost or changed beside a value? [Consistency]
- [ ] CHK009 Do FR-005 and SC-006 both say that nothing of the person is masked less than today, without an exception? [Consistency]
- [ ] CHK010 Does FR-008 fit the fingerprint that guards a saved request? [Consistency, Spec Clarifications]

## Acceptance Criteria Quality

- [ ] CHK011 Can SC-001 to SC-009 be measured with stand-ins only, without a live call? [Measurability]
- [ ] CHK012 Does each of the requirements FR-001 to FR-011 have a scenario or a criterion? [Traceability]

## Edge Case Coverage

- [ ] CHK013 Are JSON inside JSON, broken JSON and JSON between other text covered? [Coverage, Spec Edge Cases]
- [ ] CHK014 Is the effect on fingerprints of old requests stated? [Coverage, Spec FR-006]

## Dependencies & Assumptions

- [ ] CHK015 Is it said that nothing already sent can be called back, and that MG-4717 comes first? [Assumption, Spec Assumptions]
- [ ] CHK016 Is what stays outside (the window without a text preview, MCP answers) named as outside? [Boundary]
