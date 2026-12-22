# Contract: usage reader (usage-reader-shared)

- `kUsageReadTimeoutSeconds = 300`; `kUsageLockWaitSeconds = kUsageReadTimeoutSeconds + 30`; `kUsageShareMaxAgeSeconds = 120`.
- Report with a heading line ("You are currently using your subscription to power your Claude Code usage" or "What's
  contributing to your usage?") and no weekly figure: `cli.usage.reader_failed`, reason contains "figures missing".
- `CliStudioRoute::setUsageShareDir(QString)` (test seam; default the temporary folder) holds the lock and the shared file.
- A shared use returns the source reading (its read time) and starts no program.
