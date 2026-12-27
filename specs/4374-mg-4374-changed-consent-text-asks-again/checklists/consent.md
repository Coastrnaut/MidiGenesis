# Consent Checklist: A changed consent text asks again (MG-4374)

**Purpose**: is it written clearly when an old yes counts, when the person is asked again and what a refusal does?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [x] CHK001 Are all conditions named under which a stored consent counts? [Completeness, Spec §FR-001, §FR-002, §FR-007] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-001, FR-002, FR-007; hasConsent checks exactly these.)
- [x] CHK002 Is it specified what a refusal starts, sends and stores? [Completeness, Spec §FR-004] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-004.)
- [x] CHK003 Is every place named that checks the consent before a send? [Completeness, Spec §FR-003, §FR-006] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Window and send; code: pressSend, `facts` (:530) and the provider's own check (:750).)
- [x] CHK004 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-009, §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: docs/guides/privacy-security.md, "Your consent": "When an update of the studio changes the text of the question, you are asked again." True.)

## Requirement Clarity

- [x] CHK005 Is "today's text" defined, with the version and model that fill it? [Clarity, Spec §FR-001, §Clarifications] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Clarification 1.)
- [x] CHK006 Is it clear that the question comes before any program start, the usage report included? [Clarity, Spec §FR-003] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Requirement Consistency

- [x] CHK007 Do "asks again" and "doesn't ask again" leave no case in between? [Consistency, Spec §FR-001, §FR-005] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Another spelling of the same version is the only middle case and is decided.)
- [x] CHK008 Do the rule of the window and the rule of the send agree? [Consistency, Spec §FR-003, §FR-006] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: One rule, contract table with both columns.)

## Acceptance Criteria Quality

- [x] CHK009 Can each criterion be counted with a stand-in program? [Measurability, Spec §SC-001..003, §FR-011] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK010 Does each requirement have a scenario, a criterion or a named document? [Measurability, Spec §FR-001..012] -> wrong, reader QQ at 0d91772b89 (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-qq-verdicts.md): FR-008 and FR-011 had no scenario, criterion or named document; SC-004 added in QQ's words; open for a second look -> second look right, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): SC-004 covers FR-008 and FR-011; FR-009/FR-012 the guide, FR-010 research.md, FR-007 the edge cases and the contract table

## Scenario and Edge Case Coverage

- [x] CHK011 Are a missing, a damaged and a withdrawn entry covered? [Coverage, Spec §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK012 Is it stated what happens when the text returns to an earlier wording? [Coverage, Spec §Clarifications] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Clarification 4, last-but-one edge case.)
- [x] CHK013 Are several songs with their own entries covered? [Coverage, Spec §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: "replaces the entry of that song only"; tested with proj-2.)

## Dependencies and Assumptions

- [x] CHK014 Is the scope over the other stored consents clear, and where the findings go? [Assumption, Spec §FR-010] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-010; research section 3 (8 rows, two gaps reported).)
- [x] CHK015 Is it stated why the approval of a song batch is not part of this? [Assumption, Spec §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK016 Is it stated that the person isn't told why the question returns, and why? [Assumption, Spec §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
