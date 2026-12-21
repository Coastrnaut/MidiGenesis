# Quickstart: MG-2299

Build (token): `--target mg_core_tests mg_studio_tests` (or the runner that globs tests/gui).

Run: `ctest --preset agent-ninja-release -R "^(backlog\.r8_026\.ac01|test_local_request_status|core\.connection_status|test_connection_status_indicator)$"`

Expected: all pass. To see the planted failure, restore the old mapping (local Network/Timeout -> `network`, Cancelled
ignored) and rerun `backlog.r8_026.ac01`: it fails naming the collapsed states. See contracts/local-request-status.md.

## Fail check (SC-002), run 2026-12-20

- Old behaviour put back in the slot only: local "not reachable" for network and timeout, cancel ignored.
- First run: the test stopped at its first failed check, so only "unavailable" was shown to fail.
- The test now goes on after a failed check and names the state. The old behaviour was then put back for one state at a
  time. Each run ended with exit 1, and every FAIL line named only that state:
  - unavailable: 4 lines (cause, stable id, status text, announcement).
  - slow: 5 lines (cause, stable id, status text, announcement, and the change from unavailable to slow).
  - cancelled: 7 lines (no change reported, no mark, status text, no announcement, mark not cleared, text without a model).
- Source restored from the commit after each run. Nothing of the old behaviour was committed.
