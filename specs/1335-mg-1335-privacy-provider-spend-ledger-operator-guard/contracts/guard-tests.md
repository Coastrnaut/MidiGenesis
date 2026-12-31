# Contract: MG-1335 acceptance tests

## `backlog.cap_0049.ac01_refuse_paid_run_wrong_dirty_build`
- Command: `cmake -DEXE=<mg_evidence> -DSTANDIN=<stand-in> -DSRC=... -DPLANT=... -DGIT=... -DWORK=... -DCASES=paid_run_build -P tests/evidence/run_preflight/run_preflight.cmake`
- Cases: `paid_version_mismatch` → exit 7, code `wrong_build`; `paid_not_frozen_folder` → 7, `wrong_build`;
  `paid_dirty_tree` → 7, `dirty_tree`; `paid_clean` → the planted runner writes exactly one line to `starts.txt`; every line of
  the spend journal from before is still there unchanged, and when new lines were added the first of them is a booking.
- Every refusal: result.json in --out has outcome `not_run` and a reason that starts with the code; `starts.txt` doesn't exist; spend
  journal SHA-256 unchanged.
- Pass: exit 0 (FATAL_ERROR on any failed case), LABELS evidence.

## `backlog.cap_0049.ac02_stop_driver_after_consecutive_zero_t`
- Command: `mg_qt_tests spend_stop_http_check`; prints `spend_stop_http_check: OK` on success.
- Cases: `all_good`, `spend_400` (data-model.md table), `credit_400`, `rate_429`, `plain_400`, `two_jobs`; each asserts the mock server request count and that
  the test key value appears in no record.
- `rate_429`: row 2 is `rate_limit`/`refused`, rows 3 and 4 have no attempt. `plain_400`: exit 5, row 2 is `other`/`failed`, rows 3 and 4 have no attempt.
- Loopback only; every record `mock: true`.

## Unchanged
`mg_evidence run`, `run-preflight`, `studio factory`, provider classes and every existing test output.
