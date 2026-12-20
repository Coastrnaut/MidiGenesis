# Data Model: usage reader diagnostics (MG-3773)

- `usage-raw-<at>.txt` (`<at>` = `YYYYMMDDTHHMMSSZ`, `-2`, `-3`... if taken): the received standard output, masked,
  at most 65536 bytes, then `\n[cut at 64 KiB]\n` when longer.
- usage-log line (`mg.cli_usage_reading/1`), failure form, gains `raw_file` (the file name only) when text was saved.
- `UsageReading.failureNote` (in memory): "the usage report could not be read (cli.usage.reader_failed: REASON); its
  text is kept in usage-raw-<at>.txt"; the reading has time 0, so it is never valid.
