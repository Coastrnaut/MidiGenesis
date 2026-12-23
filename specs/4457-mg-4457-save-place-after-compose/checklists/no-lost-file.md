# No Lost File Checklist: Save after Compose never writes over the old song's file

**Purpose**: Are the requirements about which file Save writes complete, clear and consistent?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: A ticked box means that a reader found the requirement well written, not that it is built. The boxes stay open for an independent reader.

## Requirement Completeness

- [ ] CHK001 Is every way that Compose brings a song into the window named, also the later and the fallback ones? [Completeness, Spec §Words, §FR-001]
- [ ] CHK002 Is it said which ways to save must ask for a place? [Completeness, Spec §FR-001]
- [ ] CHK003 Is it said what happens to the file when the composed song is not put in place? [Completeness, Spec §FR-007]
- [ ] CHK004 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-008]

## Requirement Clarity and Consistency

- [ ] CHK005 Is "another song" told apart from "an edit of the song shown" without a doubtful case? [Clarity, Spec §Words, §FR-005]
- [ ] CHK006 Do the rules for Undo and Redo agree with the rule that edits keep the file? [Consistency, Spec §FR-003, §FR-005]
- [ ] CHK007 Do the requirements agree with MG-4349 (Compose asks nothing) and MG-4434 (song compared after the file was chosen)? [Consistency, Spec §FR-006, §Assumptions]
- [ ] CHK008 Is the exception for a composer session's song stated with its reason and with what can still be lost? [Clarity, Spec §Assumptions]

## Scenario and Edge Case Coverage

- [ ] CHK009 Are the case that the old song had unsaved changes and the case that the old file is chosen again defined? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 Is the song folder covered as a case that doesn't change? [Coverage, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK011 Can "the old file is unchanged" be measured? [Measurability, Spec §SC-001]
- [ ] CHK012 Is there a measure that shows that the feature doesn't ask too often? [Measurability, Spec §SC-003]
