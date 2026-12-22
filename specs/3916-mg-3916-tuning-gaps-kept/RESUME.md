MG-3916 in progress (2026-12-22): T001-T008 done and ticked; converge appended T009 (SC-002 same-key overlap test).
T009 draft: two overlapping key-62 notes in crowded() with a 61 holding the only channel. First build: the CHECK
"tuningGaps.size()==1 && keyTuned==1 && notKept==1" failed, so the expected counts are wrong for that layout; the draft
patch is kept outside the repo (slot 5 scratch t009-wip.patch) and the test file is back to the committed version.
Next: print the gap counts for the layout, pick a layout where one note is key-tuned and one overlaps the same key,
commit the case, run backlog.cap_0501.ac01, tick T009, delete this file.
