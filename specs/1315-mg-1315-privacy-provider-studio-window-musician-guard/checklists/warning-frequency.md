# Warning Frequency and Guidance Checklist: Synchronised-folder warning on open (MG-1315)

**Purpose**: Unit tests for the requirements on how often the warning appears, which songs it covers and whether its
guidance is usable
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the item; it says nothing about implementation.

## Requirement Completeness

- [x] CHK001 - Is "once" defined with its scope (per song, per studio session) and its counting unit? [Completeness, Spec §FR-002, Clarifications] — FR-002 (same workspace, same session), Clarification Q3 (counted by posts, repeat count 1).
- [x] CHK002 - Are all ways of opening a song that must share the same once-rule listed? [Completeness, Spec §Terms] — fixed at review: Terms "Opening a song" now lists the recent list, the startup folder and new-song wizards (all attach a workspace and end in one "song opened" event); the first draft named File > Open and the library, which open classic files only; plan Summary 3 and research R4 corrected.
- [x] CHK003 - Are the song kinds covered and not covered named explicitly? [Completeness, Spec §Reading] — Reading "Song kinds covered": song workspaces yes, classic `.mgproj` no, with the reason; FR-006.
- [x] CHK004 - Is the content of the guidance (place, action name, keep live song local, way back in) specified? [Completeness, Spec §FR-004, Assumptions] — FR-004 (place, Export Portable Archive, keep local), Assumptions (the way back in, Import Portable Archive as New Workspace, is left out on purpose), research R5 exact text.
- [x] CHK005 - Is the planted defect the test must reject (warning on every open) stated with its expected count? [Completeness, Spec §Story 1 scenario 7, SC-003] — scenario 7 (2 where 1 is required), SC-003, quickstart (A, A, B gives 3 and is rejected).

## Requirement Clarity

- [x] CHK006 - Is "synchronised folder" defined by a concrete rule rather than "cloud folders"? [Clarity, Spec §Terms, FR-005] — fixed at review: Terms now give the full list `syncFolderName` uses (quickstart.cpp:70, adds iCloudDrive and Box, case-insensitive whole components); FR-005 one rule.
- [x] CHK007 - Is "same song" defined so different spellings of one path count once? [Clarity, Spec §Edge Cases, Plan R3] — Edge Case 1 (separator, trailing, case on Windows), research R3 normalisation, Key Entities (normalised path).
- [x] CHK008 - Is "usable guidance" turned into a checkable property (names a File menu action that exists)? [Clarity, Spec §SC-002, Edge Cases] — SC-002 (100% name the action that exists), Edge Case "renamed action fails the test", contract invariant (labels without `&`).
- [x] CHK009 - Is "selection" in the ledger acceptance mapped to a concrete studio event? [Ambiguity, Spec §Assumptions] — fixed at review: Assumptions now map it to opening (recent list Open, startup folder), not highlighting, and drop File > Open/library (classic files).

## Requirement Consistency

- [x] CHK010 - Do the detection rules on open and at song creation come from one rule, with creation texts unchanged? [Consistency, Spec §FR-005, Plan Summary 1] — FR-005, plan Summary 1 (`checkLocation` reads `locationRisk`, texts byte for byte), contract invariant, Assumptions (quick-start warnings unchanged).
- [x] CHK011 - Is the "one post per song" rule consistent with the notice center's merging of repeated keys? [Consistency, Spec §Clarifications, Data model] — Clarification Q3 (posts counted, repeat count stays 1), data-model Notice key `location:<path>` and `count = 1`, SC-001.
- [x] CHK012 - Is the exclusion of classic projects consistent with the archive export only existing for song workspaces? [Consistency, Spec §Reading, Plan R4] — Reading (no archive offered for classic files), research R4 (mainwindow.cpp:895-897 refuses archives for a detached document).

## Scenario and Edge Case Coverage

- [x] CHK013 - Are local folder, network share, different song and new session scenarios each covered? [Coverage, Spec §Story 1 scenarios 4, 5, 3, 8] — scenarios 4 (local 0), 5 (share 1), 3 (B again), 8 (new session warns again).
- [x] CHK014 - Is a failed open addressed (no warning)? [Edge Case, Spec §FR-006] — FR-006 and Edge Cases; research R4 (the open event is emitted only after a successful attach).
- [x] CHK015 - Is a path with both a sync component and a share prefix addressed (one warning)? [Edge Case, Spec §Edge Cases] — Edge Case 2 (one warning naming the synchronised folder); data-model `locationRisk` order (sync first).
- [x] CHK016 - Are partial-name matches (a sync word inside a longer folder name) excluded? [Edge Case, Spec §Edge Cases] — Edge Case 4 ("MyDropboxIdeas" not a synchronised folder; whole components only).
- [x] CHK017 - Is a mapped network drive letter addressed? [Edge Case, Spec §Clarifications] — Clarification Q5 (not a share; same rule as the new-song check; no OS query).

## Non-Functional and Safety

- [x] CHK018 - Is it stated that the warning never blocks or changes the open, the song or its locks? [Non-Functional, Spec §FR-007] — FR-007 (no block, delay or change of open, song, region locks or settings), Reading ("advice only").
- [x] CHK019 - Is the memory of warned songs stated to be session-only and never stored? [Non-Functional, Spec §FR-008] — FR-008, Clarification Q4, research R2 (settings storage rejected).
- [x] CHK020 - Is the notice action specified to export nothing without the musician choosing a target? [Safety, Spec §Clarifications] — Clarification Q2 and contract "Studio window" (the export action's own file dialog decides).
- [x] CHK021 - Is it stated that tests use planted folders only, with no network or sync client? [Non-Functional, Spec §FR-009] — FR-009, quickstart (planted folders under the test's temporary directory; share case Qt-free only).
- [x] CHK022 - Is the warning text required to be readable after it appears (not a fleeting status message)? [Accessibility, Spec §FR-007] — FR-007 (Warning notice in the notice center, stays readable there), Clarification Q1 (banner and notice list).

## Dependencies and Assumptions

- [x] CHK023 - Are the existing menu action names the guidance depends on identified, with a failing test if they change? [Dependency, Spec §Edge Cases, Research R5] — research R5 (actionExportArchive mainwindow.cpp:894, actionImportArchive :905), Edge Case 5, quickstart (GUI test reads the File menu texts).
- [x] CHK024 - Is the relation to region locks of classic projects (MG-3928) stated? [Dependency, Spec §Reading] — Reading (hand edits in a classic `.mgproj` skip region locks until MG-3928; nothing here changes that), plan Constitution Check.

## Notes

- Items reviewed one at a time; each tick carries a note naming the section that meets it.
