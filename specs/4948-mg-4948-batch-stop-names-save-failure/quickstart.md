# Quickstart

Build the test programs through the build token, then run through the test pool:

```text
ctest --preset agent-ninja-release -R "^(backlog\.cap_0044\..*|test_batch_stop|test_batch_resume)$" --timeout 900
```

Expected: all pass. The rows of this feature are `unsavedRecords` in `batch_route_check`, `unsavedRecordIsNamedAndSavedLater` in `test_batch_stop`, and `recordFileOfAStoppedBatch` in `test_batch_resume`.

By hand, with the stand-in only: there is no way to make a paid batch for this check.
