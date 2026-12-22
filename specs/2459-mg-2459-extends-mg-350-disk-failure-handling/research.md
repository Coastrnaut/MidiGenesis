# Research: MG-2459

## R1 Where raw paths can reach person-facing text
- Decision: scrub at the three mg_core places that copy `Error::message` into person-facing text: the header save
  tooltip (src/shell/project_header.cpp), the header drafts text (same file) and the autosave badge text
  (src/workspace/autosave.cpp). classifyStoreFailure already uses fixed sentences.
- Rationale: store errors from the engine can carry the database file name and folder; these three places are where
  they surface in mg_core. GUI status-bar code (src/gui/mainwindow.cpp) belongs to another slot and is out of scope;
  it is named in the report.
- Alternatives: rewrite every store error message at the source (too wide, changes many pinned messages); always replace
  the raw message with the classifier sentence (breaks existing pins without a path).

## R2 Path detector
- Decision: `containsRawPath(text)`: true for a drive letter with ":\\" or ":/", a text starting with "~/", a word with two or more "/" or "\\" separators or one separator with two or more characters on each side ("I/O" stays allowed), or a word ending ".sqlite", ".mgproj", ".db", "-wal", "-shm".
- Rationale: matches the spec's clarification; simple to read; no regex.
- Alternatives: std::filesystem probing (platform dependent, can touch the disk).

## R3 Mid-save termination
- Decision: the test program re-invokes itself (`mg_qt_tests mg2459_disk_failure child <db>`) and blocks inside the
  statement hook at COMMIT; the parent kills it with QProcess::kill.
- Rationale: same technique as MG-339's crash child without touching its file (owned by MG-339's tests).

## R4 Unresolved change on reopen
- Decision: proven by the recovery scan (dirty: the latest checkpoint is a stage checkpoint, not a close checkpoint)
  plus the checkpoint draft that holds the change and differs from the head.
- Rationale: existing durable records; no new schema.
