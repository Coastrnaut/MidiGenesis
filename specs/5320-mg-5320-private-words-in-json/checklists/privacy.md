# Privacy Checklist: Private words stay out of what is sent, also inside JSON (MG-5320)

**Purpose**: Unit tests for the wording of the requirements, before any code
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means that an outside reader found the requirement well written, in a written report. The writer ticks nothing. `/speckit-implement` reads the boxes and doesn't change them. Source of the ticks: `C:/GIT/MidiGenesis-tmp/closeout/converge-5320-spec.md`, last look of 2026-12-29 at 18bba5ad58.

## Requirement Completeness

- [x] CHK001 Is every kind of private value listed with what happens to it today? [Completeness, Spec "What is wrong today"]
- [x] CHK002 Is every route that sends text listed, with the ones that are not affected and why? [Completeness, Spec "Every route that sends text"]
- [x] CHK003 Is said what a person can see of the fault today, for every preview? [Completeness, Spec "What a person can see"]
- [x] CHK004 Are the escapes that count named one by one? [Completeness, Spec FR-001]

## Requirement Clarity

- [x] CHK005 Is it clear which texts with two backslashes and a word stay, and that every other one is replaced as a network path? [Clarity, Spec FR-004]
- [x] CHK006 Is it clear which of two readings wins when `\n` can be a line break or a folder? [Clarity, Spec Clarifications, Edge Cases]
- [x] CHK007 Is "the preview shows what is sent" given as characters, size and fingerprint? [Clarity, Spec FR-008]

## Requirement Consistency

- [x] CHK008 Do FR-003 and the edge cases agree about what may be lost or changed beside a value? [Consistency] (`C:/GIT/MidiGenesis-tmp/closeout/converge-4855-others-key.md`, 2026-12-29: not met in part 4; met in "Second look", read at 0d9d621fee after the text was mended)
- [x] CHK009 Do FR-005 and SC-006 both say that nothing of the person is masked less than today, without an exception? [Consistency] (open again 2026-12-31: both now name the one exception of ruling 522, so the question itself no longer fits; for a reader); ticked 2026-12-31: both agree, with the one exception of ruling 522; 'without an exception' is overtaken (C:/GIT/MidiGenesis-tmp/closeout/reads-low-6.fixed-705ae3b724.md, sha256 705ae3b724, independent reader, MG-5320 row of part 2, read at 0b51f0c4cf)
- [x] CHK010 Does FR-008 fit the fingerprint that guards a saved request? [Consistency, Spec Clarifications]

## Acceptance Criteria Quality

- [x] CHK011 Can SC-001 to SC-009 be measured with stand-ins only, without a live call? [Measurability]
- [x] CHK012 Does each of the requirements FR-001 to FR-011 have a scenario or a criterion? [Traceability]

## Edge Case Coverage

- [x] CHK013 Are JSON inside JSON, broken JSON and JSON between other text covered? [Coverage, Spec Edge Cases]
- [x] CHK014 Is the effect on fingerprints of old requests stated? [Coverage, Spec FR-006]

## Dependencies & Assumptions

- [x] CHK015 Is it said that nothing already sent can be called back, and that MG-4717 comes first? [Assumption, Spec Assumptions]
- [x] CHK016 Is what stays outside (the window without a text preview, MCP answers) named as outside? [Boundary]
