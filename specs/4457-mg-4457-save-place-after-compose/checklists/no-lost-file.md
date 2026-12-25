# No Lost File Checklist: Save after Compose never writes over the old song's file

**Purpose**: Are the requirements about which file Save writes complete, clear and consistent?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: A ticked box means that a reader found the requirement well written, not that it is built. The boxes stay open for an independent reader.

## Requirement Completeness

- [x] CHK001 Is every way that Compose brings a song into the window named, also the later and the fallback ones? [Completeness, Spec §Words, §FR-001] (reader a718, 2026-12-24: right)
- [x] CHK002 Is it said which ways to save must ask for a place? [Completeness, Spec §FR-001] (reader a718, 2026-12-24: right)
- [x] CHK003 Is it said what happens to the file when the composed song is not put in place? [Completeness, Spec §FR-007] (reader a718, 2026-12-24: right)
- [x] CHK004 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-008] (reader a718, 2026-12-24: right)

## Requirement Clarity and Consistency

- [x] CHK005 Is "another song" told apart from "an edit of the song shown" without a doubtful case? [Clarity, Spec §Words, §FR-005] (reader a718, 2026-12-24: right)
- [x] CHK006 Do the rules for Undo and Redo agree with the rule that edits keep the file? [Consistency, Spec §FR-003, §FR-005] (reader a718, 2026-12-24: right)
- [x] CHK007 Do the requirements agree with MG-4349 (Compose asks nothing) and MG-4434 (song compared after the file was chosen)? [Consistency, Spec §FR-006, §Assumptions] (reader a718, 2026-12-24: right)
- [x] CHK008 Is the exception for a composer session's song stated with its reason and with what can still be lost? [Clarity, Spec §Assumptions] (reader a718, 2026-12-24: right)

## Scenario and Edge Case Coverage

- [x] CHK009 Are the case that the old song had unsaved changes and the case that the old file is chosen again defined? [Edge Case, Spec §Edge Cases] (reader a718, 2026-12-24: right)
- [x] CHK010 Is the song folder covered as a case that doesn't change? [Coverage, Spec §FR-005] (reader a718, 2026-12-24: right)

## Acceptance Criteria Quality

- [x] CHK011 Can "the old file is unchanged" be measured? [Measurability, Spec §SC-001] (reader a718, 2026-12-24: right)
- [x] CHK012 Is there a measure that shows that the feature doesn't ask too often? [Measurability, Spec §SC-003] (reader a718, 2026-12-24: right)
