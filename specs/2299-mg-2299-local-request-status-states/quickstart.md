# Quickstart: MG-2299

Build (token): `--target mg_core_tests mg_studio_tests` (or the runner that globs tests/gui).

Run: `ctest --preset agent-ninja-release -R "^(backlog\.r8_026\.ac01|test_local_request_status|core\.connection_status|test_connection_status_indicator)$"`

Expected: all pass. To see the planted failure, restore the old mapping (local Network/Timeout -> `network`, Cancelled
ignored) and rerun `backlog.r8_026.ac01`: it fails naming the collapsed states. See contracts/local-request-status.md.
