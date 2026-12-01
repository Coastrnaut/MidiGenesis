# Post-merge check (MG-517..MG-520 branch merged with main 702ed7d)

The merge with main brought in workspace bridges MG-327..331 and provider persistence MG-485/490..493.

Conflicts resolved:
- sources/register/review inventory: main's version, with S540..S543 re-added and the S480/S300/S151 informs re-applied.
- UX inventory: regenerated.
- composer_workbench.cpp: the MG-329 `wsPreview_` reset is kept, and the MG-518 candidate-audio drop was added to both the revision path and the new workspace approval path.

`ctest-release-full.log`: 550/551 passed. The one failure is `test_keyboard_action_map`, which reports "keyboard.md lacks actionTranscriptControls". This failure comes from main, not from this branch: main's docs/round3/ux/keyboard.md has no row for the Tools > Transcripts... action that MG-491 added. Nothing in MG-517..520 touches it. It is left for the lead, because the row needs that feature's keyboard path.
