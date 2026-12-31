# Settings Requirements Checklist: A settings page changes only what the person changed there

**Purpose**: Validate that the requirements say exactly what each save changes and what it leaves alone
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means that an independent reader found the requirement well written. It does not mean that code is done. The boxes
are open for that reader.

## Requirement Completeness

- [x] CHK001 - Is every place in the studio that stores provider settings listed, with whether it holds an old copy? [Completeness, Research, Table] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK002 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d) - Is it stated for every control which settings its save changes? [Completeness, Contract, Spec §FR-002 to §FR-005] -> wrong (small) on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md), as reader GG; repaired in db45888f9f with the same words; open for a second look -> wrong, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): the two grammar boxes of AI settings (ai_settings_page.cpp:123-134, :284-297) were not named, and the contract's MG-4430 reset sentence was out of date (providersettings.cpp:144); FR-002 and the contract now name the boxes, the sentence says the values stay; open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 17): repaired with its sentence; open until a reader has seen the repair
- [x] CHK003 - Is a place with an old copy that is not repaired named, with the reason? [Completeness, Research, Spec §Assumptions] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)

## Requirement Clarity

- [x] CHK004 - Is "changed by the person" defined for a page with several fields and one button? [Clarity, Spec §Clarifications] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK005 - Is "the last press wins" limited to the one setting without a doubt? [Clarity, Spec §FR-006] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK006 - Is it clear when a limit of the Models panel follows a provider parameter and when it does not? [Clarity, Spec §FR-004] -> wrong on reader NN (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md): Apply and Reset reach the limits only while that provider is chosen (provider_parameters.cpp:101, :107-113); FR-004, US3 sc. 3 and the two contract rows in NN's words; the test (Offline, Reset, the 3 limits unchanged) waits for a builder; open for a second look -> wrong, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): FR-004 did not allow the MG-4430 lowering of a limit set elsewhere (provider_parameters.cpp:126-128); the exception is now in FR-004 and named as a known limit (MG-4354, MG-4452); open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-004 (spec.md:180-185) gives the rule, its one exception and the condition "the chosen provider"; provider_parameters.cpp (write, selected, MG-4430 lines) does the same.
- [x] CHK007 - Is it clear what happens to the output limit when a detected model is used? [Clarity, Spec §FR-002] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)

## Requirement Consistency

- [x] CHK008 - Do "Reset sets all" and "a limit set elsewhere stays" fit together? [Consistency, Spec §FR-004, §US3] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK009 - Do the edge cases about Connect AI and the local offer fit FR-001? [Consistency, Spec §Edge Cases] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK010 - Do the contract and FR-002 to FR-005 name the same controls? [Consistency, Contract] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)

## Acceptance Criteria Quality

- [x] CHK011 - Can "differs only in the settings of that step" be measured without looking at the code? [Measurability, Spec §SC-002] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK012 - Is there a scenario or a criterion for each of the 4 pages? [Acceptance Criteria, Spec §US1 to §US4] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)

## Scenario and Edge Case Coverage

- [x] CHK013 - Are a second page and a second program both covered as the "other place"? [Coverage, Spec §US2, §US4] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK014 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d) - Is it defined what happens to text the person typed and has not saved? [Edge Case, Spec §FR-007] -> wrong on reader NN (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md): Remove local connection and Use detected model show the stored values (ai_settings_page.cpp:222-227, :343, :397); FR-007 and the edge case in NN's words; open for a second look -> wrong, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): FR-007 kept all unsaved text, but a refused model id is replaced (ai_settings_page.cpp:271), the key is emptied (:301) and a refused Apply shows the values in effect; now in FR-007 and as known limits; open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 19): repaired with its sentence; open until a reader has seen the repair
- [x] CHK015 - Is a changed list of hosts or servers covered when an entry is removed? [Edge Case, Spec §Edge Cases] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK016 - Is a refused save covered? [Coverage, Exception, Spec §Edge Cases] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK017 - Is the case covered that the provider was changed elsewhere while a model is typed? [Edge Case, Spec §Edge Cases] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)

## Non-Functional Requirements

- [x] CHK018 - Is it required that a save sends no request and shows no key? [Security, Spec §FR-009] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)

## Dependencies & Assumptions

- [x] CHK019 - Is the limit of the promise for two saves in the same instant stated? [Assumption, Spec §Assumptions] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK020 - Which public page names this behaviour, and does it change with this feature? [Documentation, Plan §Public pages] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)

## Notes

- `/speckit-implement` reads the state of the boxes and does not change it.
