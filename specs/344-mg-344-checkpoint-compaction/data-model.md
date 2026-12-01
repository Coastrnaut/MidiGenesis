# Data model: MG-344 Checkpoint compaction

No schema change. Connection setting: `journal_size_limit = 67108864` (read back at writable open).

| Entity | Fields |
|---|---|
| JournalStatus | supported (bool), journalMode ("wal"/"delete"/...), walBytes, journalSizeLimit (bytes, -1 = none), autoCheckpointPages |
| JournalCheckpointResult | supported, mode (passive/truncate), busy, logFrames (-1 unknown), foldedFrames (-1 unknown), walBytesBefore, walBytesAfter |
| JournalPolicy | passiveAtBytes 4 MiB, truncateAtBytes 64 MiB, warnAtBytes 256 MiB, minIntervalMs 30000 (0 < passive <= truncate <= warn; 1000..3600000) |
| MaintenanceReport | before, action none/passive/truncate, result, deferred, journalLarge, walBytesAfter |

```text
decide: unsupported or not wal -> none; ran < minInterval ago -> none; wal >= truncateAt -> truncate;
        wal >= passiveAt -> passive; else none
result: busy or folded < log -> deferred; store busy error -> deferred; other error -> report error (save status untouched)
```
