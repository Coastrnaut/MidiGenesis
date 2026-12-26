# Research: MG-4757

## R1. Which lock

**Decision**: `platform::NamedProcessLock`, tried without waiting every 10 ms up to the limit.
**Rationale**: it exists, is used by the budget journal, the bundle export and the experiment lease, leaves no file on Windows, and ends with its holder: Windows hands an abandoned mutex to the next program, the
POSIX lock is released by the kernel.
**Alternatives**: a lock file beside the log (a stray file in the song folder that `record check` would report, and it would stay after a crash); the project lock (Qt, and a song folder of the factory has no project).
**Limits**: Windows names the lock per user session; POSIX per user and temporary folder. A second lock taken by the same thread on Windows succeeds at once, so the test's second writer is another thread or program.

## R2. Two names of one folder

**Decision**: `weakly_canonical` of the absolute folder, letters A to Z in lower case, as for the budget journal. Two folders that differ only in letter case share a lock on Linux, which only makes one wait for the other.

## R3. Writing and cutting

**Decision**: `platform::appendDurable`, which reports how many bytes it wrote and whether it made the file, then `resize_file` on a failure when exactly those bytes are the end of the file.
**Rationale**: `ofstream` with `flush` hands the bytes to the system but does not tell which part arrived. `appendDurable` reports a full disk and has a test switch for a half write.
**Cost**: the line goes to the device before the call returns. A post step adds fewer than ten lines.
**Power loss**: a power cut in the middle of a write can still leave half a line. No program runs then that could cut it; the record is refused as broken, as today. Reported to the owner as a proposal, not repaired.

## R4. Older programs

A program without this feature takes no lock. The length check just before the write finds its line if it was written before. A gap of an instant remains.

## R5. New wording for the owner

1. `another program is writing this record; this entry was not added, try again in a moment` (`factory.record_busy`)
2. `the record changed while this entry was being prepared; this entry was not added, try again` (`factory.record_busy`)
3. `…; the entry was not added` after the reason of the failed write (`io.write`, `io.disk_full`, `io.flush`)
4. `…; the entry was not added, but an unfinished line could not be removed from <file>`
5. `this record could not be reserved for writing; this entry was not added` (`factory.record_busy`), when the system gives no lock at all

## R6. The call identity log and MG-4774

`CallIdentityLog::appendNext` has the same order: named lock with a bounded wait, read, number, durable append, all under the lock. This feature follows it, so that the shared helper of MG-4774 can replace the
private lock and append code later. One difference stays: that log starts a fresh line after a cut-off one. A chained record never does; it is refused as broken (FR-008).
