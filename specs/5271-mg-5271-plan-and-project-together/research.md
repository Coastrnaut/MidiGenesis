# Research

**R1 Two files, one change.** No system replaces two files in one step. Decision: a note first, then both files, then the note
goes (a journal, as databases do it). Rejected: only the other order (the split is the other way round); old copies beside both
files (two more files, and going back loses the person's change); one new file for both (every other program reads two).

**R2 Forward after a stop, back after a failure.** After a stop the person's command was right and the content is complete, so it
is finished. After a failure the program still runs and the cause is likely still there, so the plan is put back.

**R3 What is in the note.** The project has to be there in full; the plan is already in place whenever the note is needed, so its
fingerprint is enough. The note is written before anything else, so a full disk is noticed while both files are untouched.

**R4 When it is followed.** Only if the plan is what the save wanted and the project is what it was. Every other state is "nothing
had begun", "all done", "somebody changed it" or "can't be told".

**R5 Reading commands.** A dry run promises to write nothing (MG-161). They read the new project out of the note.

**R6 Two programs.** The lock of MG-4774 by the project's place (`recordLockName`, `waitForLock`). Held from before the reading until after the saving. If it can't be had, nothing is saved.

**R7 The existing helper `writeReportThenMusic`** (MG-3540) puts a report back after a failure, but knows no stop. Not changed.
