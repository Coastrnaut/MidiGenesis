# Quickstart: MG-2299

Build (token): `--target mg_core_tests mg_studio_tests` (or the runner that globs tests/gui).

Run: `ctest --preset agent-ninja-release -R "^(backlog\.r8_026\.ac01|test_local_request_status|core\.connection_status|test_connection_status_indicator)$"`

Expected: all pass. To see the planted failure, restore the old mapping (local Network/Timeout -> `network`, Cancelled
ignored) and rerun `backlog.r8_026.ac01`: it fails naming the collapsed states. See contracts/local-request-status.md.

## Fail check (SC-002), run 2026-12-20

- Old behaviour put back in the slot only: local "not reachable" for network and timeout, cancel ignored.
- `backlog.r8_026.ac01` then failed: exit 1, local_request_status_check.cpp line 38 (state and cause of an unavailable local model). The test stops at its first failed check, so the timeout and cancel parts were not shown to fail one by one.
- Change removed, rebuilt: `backlog.r8_026.ac01` passed. Nothing of the old behaviour was committed.
