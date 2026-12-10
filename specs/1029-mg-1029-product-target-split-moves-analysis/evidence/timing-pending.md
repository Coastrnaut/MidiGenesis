# Timing: pending (MG-1029 T024, FR-012)

No timing is measured on this branch: the owner rule keeps timing measurements out until after Sat Dec 12 23:59 EST
(RC1 paid runs and quiet windows). Planned once that window closes, in a quiet window with nothing else on the machine:
MG-1008 timing samples of a clean Release build and of an incremental rebuild after touching one analysis and one ai
source, at the base commit b7b298880 and at this branch's head, compared with `mg_repo_check timing-summary` (MG-1009).
The expected effect is neutral: the same 484 objects are compiled with the same commands; only the object folders and
the archive step's inputs (OBJECT units) changed.
