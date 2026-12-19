# Research: MG-1596

- Decision: live updates by reading committed decision records on a 250 ms timer through the screen's store connection,
  while the loop writes through a second connection on a worker thread. Rationale: every record is committed in its own
  transaction (DecisionLog::append), so the reader sees each record as it lands; no change to the album loop.
  Alternative: an observer callback in AlbumRunOptions (rejected: crosses threads and changes the core contract).
- Decision: the view is one function shared by the CLI and the panel, so they agree by construction; the test still
  compares both outputs.
