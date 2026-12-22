# Contract: usage reader (MG-3929)

- `kUsageReadTimeoutSeconds = 300`; `kUsageLockWaitSeconds = kUsageReadTimeoutSeconds + 30`;
  `kUsageShareMaxAgeSeconds = 300`; `kUsageFailureHoldSeconds = 60`.
- A report with a heading line ("You are currently using your subscription to power your Claude Code usage" or "What's
  contributing to your usage?") and no weekly figure: `cli.usage.reader_failed`, reason starting "figures missing";
  retried by the factory reader (3 s, 30 s, 60 s). Other unlabelled text: `cli.usage.reader_model_reply_suspected`.
- `CliStudioRoute::readUsage()`: after the turn, a valid shared reading is returned (`shared` true, its source time)
  and nothing starts; within 60 s of a report without figures it fails without starting; otherwise it reads and writes.
- `CliStudioRoute::shareReplyReading(rawStream)`: the reply event merged into the shared reading; returns the newest.
- `setUsageShareFolder(dir)` and `MG_TEST_USAGE_SHARE_DIR` (test seams); a planted stand-in shares only with one.
- Factory: `FactoryOptions::usageFromReply` settles the receipt first; `checkUsage` refuses a shared reading older than
  300 s (`factory.usage_stale`) and stops on `limitReached` (`cli.usage.weekly_stop`).
