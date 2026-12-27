# Consent Checklist: A consent counts only for the text the person saw (MG-4437)

**Purpose**: is it specified so that no yes outlives the text it was given for, and so that nobody is asked for nothing?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [x] CHK001 Are all consents named that can outlive their text: AI verbs, Claude API, approved remote server, server on this computer, Connect Claude? [Completeness, Spec §FR-001, §FR-006] -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): the approved server on another computer of the local network has its own text and number (consent_store.h:46-49, providersettings.cpp:376-381) but was not named; now in FR-006, the clarification (four forms) and SC-003 (5 of 5, lead 2026-12-23); open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-001 names the AI verbs, FR-006 (:89-90) the question in its four forms and the statement of the connecting window: five, as SC-003 says; the numbers exist for each kind (gate 2, consent_store.h:43-49).
- [x] CHK002 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-010, §Assumptions] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-010 (spec.md:93), spec.md:117; the page says it: docs/guides/privacy-security.md:328-331
- [x] CHK003 Is it said what happens to a yes from an earlier version, for both kinds? [Completeness, Spec §FR-002, §FR-007] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-002 (AI verbs) and FR-007 (providers)
- [x] CHK004 Is it said that no word of a consent changes? [Completeness, Spec §FR-009] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-009 (spec.md:92), SC-004 (spec.md:108)

## Requirement Clarity

- [x] CHK005 Is it clear which parts of the question are no change of the text, and why? [Clarity, Spec §FR-003, §Edge Cases] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-003 (spec.md:85), edge spec.md:72
- [x] CHK006 Is it clear who is asked once more after this change, how often, and why? [Clarity, Spec §Assumptions] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): assumption spec.md:112-113: everybody, once per song, because no fingerprint was stored

## Requirement Consistency

- [x] CHK007 Do the rules for the two kinds of consent (fingerprint, number) go together, and is it explained why they differ? [Consistency, Spec §Clarifications, §Assumptions] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): clarification spec.md:31 and assumption :114
- [x] CHK008 Do FR-007 and FR-008 go together: old files read as number 1, new files byte for byte the same? [Consistency, Spec §FR-007, §FR-008] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-007 (spec.md:90), FR-008 (spec.md:91): number is stored only above 1 (spec.md:99)

## Acceptance Criteria Quality

- [x] CHK009 Can every criterion be counted without judgement? [Measurability, Spec §SC-001..004] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): SC-001 (spec.md:105) to SC-004 (spec.md:108) are counts
- [x] CHK010 Does each requirement have a scenario, a criterion or a named document? [Measurability, Spec §FR-001..011] -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-004 and FR-011 had no criterion; SC-005 added; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-001, 002, 005: US1 1-3; FR-003: edge case :72; FR-004, 011: SC-005; FR-006: SC-003; FR-007: US2-2; FR-008: US2-3; FR-009: SC-004; FR-010: the page named in :119.

## Edge Case Coverage

- [x] CHK011 Are the unreadable yes, the imported yes and the note about the server's own log covered? [Coverage, Spec §Edge Cases] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): edges spec.md:74-76
- [x] CHK012 Is the limit of the watching test stated? [Coverage, Spec §Assumptions] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): assumption spec.md:116
