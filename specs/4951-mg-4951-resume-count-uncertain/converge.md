# Converge: MG-4951

2026-12-25, by the author, from the code (nothing built yet). An outside reader converges after the shared build.

| Item | Code | Test | Gap |
|------|------|------|-----|
| FR-001 to FR-004, SC-001, SC-002 | src/gui/resume_choice.cpp resumeCountText, counted by markFor | test_resume_choice countsWhatContinues, thumbnailsFollowTheSavedTasks | not run |
| FR-005, AC 4 | no change to SessionControlsBar::resume or SessionControls::resume | test_resume_choice resumeSendsNothingAgain | not run |

Product caller: ResumeChoiceDialog, opened by SessionControlsBar::resume. Findings by reading: 0. The sentence waits for the owner (T006).
