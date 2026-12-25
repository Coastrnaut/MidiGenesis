# Contract: the shared append step

`appendRecordLine(file, line, options)` and `appendRecordLine(file, check, options)`; result: the size of the log after the step, or an error.

1. Take the lock of the log. Not free within `lockWait` (10 s), or it can't be made: `io.lock_timeout`, nothing written.
2. Run the check. Its error is returned unchanged, nothing written. An empty text means "nothing to write": success, nothing written.
3. An existing, non-empty log whose last byte can't be read: `io.read`, nothing written.
4. Append durably: a line end first when the last byte is none, then the text and a line end. `io.open`, `io.write`, `io.flush`, `io.disk_full` as `appendDurable` gives them.
5. Give the lock back.

Rules for a check: it may read the log; it must not call this step for the same log; it returns the text without the last line end. It may return more than one line; they are written in one append.
The folder must exist. The step never throws and never changes bytes that are already in the log.
