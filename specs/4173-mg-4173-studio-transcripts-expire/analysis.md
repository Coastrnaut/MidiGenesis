# Analysis: MG-4173 (2026-12-22)

| ID | Category | Severity | Location | Summary | Fix applied |
|---|---|---|---|---|---|
| C1 | Coverage | MEDIUM | spec SC-003, FR-005; tasks T009 | The store tests check the named lists, but no studio test checks that the note shows a named file | T009 now also plants a foreign `notes.json` and asserts the note names it |
| C2 | Coverage | LOW | spec FR-001 (folder change); tasks T009 | Expiry on `setTranscriptDirectory` has no assertion | T009 now points the studio at a second planted folder and asserts its expired file is gone |
| C3 | Coverage | LOW | spec FR-008, FR-009 | No task for "no musical work, no network" | Covered by construction (the store lists only its own folder; no network type in transcripts.cpp); T012 asserts files outside the folder stay; noted in tasks.md |
| F1 | Consistency | LOW | spec FR-010; tasks T005 | Refusal wording | The studio already prefixes "Transcript not written: " (provider_studio.cpp:1094); the store message only names the reason. Consistent |
| K1 | Constitution V | LOW | plan Constitution Check | No build or run in this change | Owed as T013 to the combined build (lead instruction); stated in plan, tasks and quickstart |

Coverage: FR-001..FR-010 each have at least one task (FR-008/009 by construction plus T012). SC-001 T008/T009,
SC-002 T011, SC-003 T012/T009, SC-004 T012. Tasks 14, all mapped. Ambiguities 0, duplications 0, critical 0.

## Found during implement

| ID | Category | Severity | Location | Summary | Fix applied |
|---|---|---|---|---|---|
| F2 | Inconsistency | MEDIUM | spec US2 independent test and AC-1; tasks Phase 4 | A 40-day-old file at retention 30 is already past its time, so the start-up expiry (FR-001) removes it before the person changes anything | The example now uses 2, 10 and 20 days; no FR or SC changes |
