# Contract: usage reader (MG-3929)

- `kUsageReadTimeoutSeconds = 300`; `kUsageLockWaitSeconds = kUsageReadTimeoutSeconds + kUsageFailureHoldSeconds + 30` (390 s);
  `kUsageShareMaxAgeSeconds = 300`; `kUsageFailureHoldSeconds = 60`.
- A report with a heading line ("You are currently using your subscription to power your Claude Code usage" or "What's
  contributing to your usage?") and no weekly figure: `cli.usage.reader_failed`, reason starting "figures missing";
  retried by the factory reader (3 s, 30 s, 60 s). Other unlabelled text: `cli.usage.reader_model_reply_suspected`.
- `CliStudioRoute::readUsage()`: while waiting for the turn (at most the read limit + hold + 30 s) it looks at the
  shared file every 250 ms; a valid shared reading is returned (`shared` true, its source time) and nothing starts; a
  failure recorded within the hold is returned once per route (`cli.usage.reader_failed`, naming its reason), after
  which the route waits for the hold to end; it reads only while holding the turn and records every started failed
  read; when the wait runs out it fails without starting.
- The real program refuses (`cli.usage.test_folder_set`, naming the variable) while `MG_TEST_USAGE_LOCK_DIR` or
  `MG_TEST_USAGE_SHARE_DIR` is set; both apply to the planted stand-in only.
- `CliStudioRoute::shareReplyReading(rawStream)`: the reply event merged into the shared reading; returns the newest.
- `setUsageShareFolder(dir)`, `setUsageFailureHoldSeconds(s)`, `MG_TEST_USAGE_SHARE_DIR` and `MG_TEST_USAGE_LOCK_DIR`
  (lock only) are test seams; a planted stand-in shares only with a share folder.
- Factory: `FactoryOptions::usageFromReply` settles the receipt first; `checkUsage` refuses a shared reading older than
  300 s (`factory.usage_stale`) and stops on a weekly rejection (`cli.usage.weekly_stop`), pauses on a five-hour rejection
  (`cli.usage.five_hour_pause`) and stops on extra usage (`cli.usage.extra_usage`); allowed and allowed_warning go by the
  percentage (spec session "rate-limit statuses").
