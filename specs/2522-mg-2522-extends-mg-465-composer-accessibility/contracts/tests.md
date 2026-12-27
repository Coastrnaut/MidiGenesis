# Contract: backlog.r8_249 tests (mg_studio_tests test_composer_accessibility_ext <slot>)

| CTest | slot | passes when |
|---|---|---|
| backlog.r8_249.ac01 | lockStateNames | full region, time region, note/track lock, unlocked: names and read-only state as FR-001..FR-003 |
| backlog.r8_249.ac01_planted | lockStateNamesPlanted | names without region words (MG-465) fail the oracle for the region-locked note |
| backlog.r8_249.ac02 | refusalAnnounced | 1 assertive Edit alert per refused Up, with note words and next step; focus, selection, cursor unchanged; the next step for a locked track, a locked note and a region lock (both region codes) |
| backlog.r8_249.ac02_planted | refusalAnnouncedPlanted | a roll wired to the status bar only posts no alert; the oracle fails |
| backlog.r8_249.ac03 | approvalAndNarrowTabs | the Right arrow on the focused tab bar reaches every composer tab at 320 px, visible; refused approval: 1 assertive alert with next step, focus in the inbox; end to end in the studio window: waiting plan in its workspace, 320 px inbox, row by arrow keys, Alt+A, the studio wiring announces it |
| backlog.r8_249.ac03_planted | approvalAndNarrowTabsPlanted | an inbox whose refusal is not connected posts no alert; the oracle fails |
