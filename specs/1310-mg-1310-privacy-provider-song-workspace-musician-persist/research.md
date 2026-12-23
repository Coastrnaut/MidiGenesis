# Research: MG-1310

## R1 What counts as the expected copies
- Decision: the occurrences of A inside `blobs` rows of kind `draft`, read through a separate read-only connection
  after close. Any other occurrence fails the test.
- Rationale: the brief panel saves the draft before it records the request (brief_panel.cpp:262-279), and MG-450 says
  draft copies remain. Counting them separately keeps the byte scan the independent side of the comparison.
- Alternatives: allow any copy outside `prompt_history`, which would let a new leak (for example, into an audit row) pass.

## R2 When to scan
- Decision: after the `StudioDocument` is destroyed (the store closes, and the last connection folds the log into the
  main file). Both `workspace.sqlite` and `workspace.sqlite-wal` are read if present.
- Rationale: the acceptance says close or checkpoint. Older log frames can still hold the pre-erase page until the fold.
- Alternatives: truncate the log by calling `checkpointJournal` first (the MG-450 test). That is not the ordinary path.

## R3 Planted faults
- Decision: two self-checks of the checker on copies of the closed files:
  (a) UI-only: the same flow, but the history entry is only hidden (the panel's filter) and never erased. The scan must
  find A more times than the drafts hold.
  (b) Skipped overwrite: a raw `UPDATE prompt_history SET prompt_text='', brief_json=''` with `PRAGMA secure_delete=OFF`
  on a copy, without the zero overwrite. The freed bytes must still be found, or the case is reported as not shown on
  this engine.
- Rationale: (a) is the ledger's planted fault. (b) shows the scan is sensitive to the store's overwrite.

## R4 Words
- Decision: A = "Quokka theremin nocturne 7741 over glass", B = "Second idea with bright brass and strings", both ASCII.
