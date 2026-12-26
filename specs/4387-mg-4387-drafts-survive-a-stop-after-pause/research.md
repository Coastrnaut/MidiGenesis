# Research: Drafts survive when the program stops after a pause

## R1. Carry the text, or search for it at the start

- **Decision**: carry it into each record of a run, and since 2026-12-25 also look further back (R7).
- **Rationale**: `latestDrafts` (`src/workspace/plan_bridge.cpp:247`) is read by the window, the plan and role views, the song library and the command line. Each reads the newest record only. When the next start writes its own first record (`startOnShownBranch`), an older text would be hidden for good.
- **Alternatives**: search back for the newest record with text (a new question to both stores, and every reader must use it); write the window's texts from the window after each pause (a pause can come into force later, without the window; and the command line has none).

## R2. For all records, or only for those of a run

- **Decision**: only for those of a run.
- **Rationale**: a command can ask for a record without text (`src/workspace/commands.cpp:181`), and MG-4350 uses "a close record with the window's texts" to find the branch that the window showed last (`src/gui/document.cpp:1402-1422`). With the text carried everywhere, a foreign close record would look like the window's.

## R3. The version

- MG-4405 carries text of the same version only, because older text "may already be part of the newer version". The window has no such rule: its text goes from record to record until the person changes it (`checkpoint_scheduler.cpp:53`). After a normal close it is there in any case. With the rule, a brief is lost as soon as one note was changed after it.

## R4. One transaction

- Pause runs in the window's thread or in that of the dispatcher (`pause_resume.cpp:222`), the window's record on its timer. If the newest text is read before the write begins, a record of the window can come in between and would be hidden by an older text. In the write transaction this can't happen.

## R5. All places that write a record without text

Read on 2026-12-25 on c4f3744e99: `pause_resume.cpp:149` (Pause), `pause_resume.cpp:309-316` (Resume: reads the newest text, then writes it), `session_controls.cpp:306` (with text of the same version only), `autonomous_mode.cpp:263`, `autonomy_loop.cpp:729`. Others give a text (`quickstart.cpp:312`, `checkpoint_scheduler.cpp:53`, `plan_bridge.cpp:261`) or are asked from outside (`commands.cpp:181`, `writer_queue.cpp:149`).

## R7. Why the reader looks back as well

- **Decision**: the newest record that has a text counts, not the newest record.
- **Rationale**: songs that were paused by an older version have an empty newest record already, and a command can still write one. The cost of the first alternative in R1 is small after all: `latestDrafts` is the one function that every reader uses, so nothing else has to change.
- An emptied text is a stored text with nothing in it. It counts; otherwise deleted text would come back.
- A text that can't be read is passed over and stays. Only errors about the content of one record are passed over; an error of the song file stays an error.

## R6. Cleaning up storage

A stored text is kept as long as a record names it (`src/workspace/store.cpp:1022`). Two records with the same text are allowed today; the window writes such records at each stage.
