# Contract: the shared append step

`appendRecordLine(file, line, options)` and `appendRecordLine(file, check, options)`; result: the size of the log after the step, or an error.

1. Take the lock of the log. Not free within `lockWait` (10 s; 2 s in the window's own thread), or it can't be made: `io.lock_timeout` with a sentence for each case, nothing written.
2. Run the check. Its error is returned unchanged, nothing written. An empty text means "nothing to write": success, nothing written.
3. An existing, non-empty log whose last byte can't be read: `io.read`, nothing written.
4. Append durably: a line end first when the last byte is none, then the text and a line end. `io.open`, `io.write`, `io.flush`, `io.disk_full` as `appendDurable` gives them.
5. Give the lock back.

Rules for a check: it may read the log; it must not call this step for the same log; it returns the text without the last line end. It may return more than one line; they are written in one append.
A check must decide about a last text without a line end. When it reads as a whole line it counts, because step 4 ends it. When it doesn't, it was cut off: a log about money counts it or names it, never ignores it.
`readRecordLines(file)` gives every non-empty line with its number and `ended`, which is false only for that last text.
Not for chained logs (a line that holds the hash of the line before): the step would leave the half line in the middle for good. Such a log refuses a cut-off end in its check, or uses its own lock with the name `recordLockName(file)`.
The lock keeps apart the programs of one Windows sign-in session, or on POSIX the programs with the same temporary folder. Outside that, lines stay whole but a check no longer protects. Do not take this step while holding a lock that others give up waiting for.
The folder must exist. The step never throws and never changes bytes that are already in the log.
