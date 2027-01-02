# Research

**R1 Where the note is lost.** `BatchSender::close` adds "the batch record could not be updated" to its message. `ProviderStudio::stopBatches` and `collectBatches` don't show the message of a closed batch. Decision: a separate field for the record, so that the window doesn't depend on a message text.

**R2 When to try again.** `StudioDocument::changed` calls `ProviderStudio::setSongFolder` at each change and save. Decision: try there, before each batch step, and when the window is destroyed. Alternative: a timer. Refused: it writes at moments that the person can't connect to anything.

**R3 Block new batches.** The first record of a new batch is written before it is sent, so a full disk stops it already. Another song on another disk would not. Decision: refuse while any record is unsaved. Alternative: only a warning. Refused: money rule, the careful side.

**R4 A deleted file.** The window itself tells the person that a batch no longer counts without its file. A person may delete it and then press Stop. Today the update then fails. Decision: write a new file when the song folder is there. The state is closed, so it doesn't count after a restart. A record of a batch that was just sent is written anew as well, because it holds the provider's name.

**R5 The uncertain state at the start.** `resume` turns "saved" into "uncertain" and ignores a failed write. The next start comes to the same answer. A song that is open for reading only would block every batch otherwise. Decision: unchanged.

**R6 Threads.** The sender runs on another thread while `busy` is set. Decision: the window tries again only when `busy` is not set; the sender's own tries run on the thread of the step.
