# Quickstart: MG-752 (after MG-740 is on main)

1. Build `agent-ninja-release` (midigenesis_ws, midigenesis_studio_core).
2. `ctest --preset agent-ninja-release -R "^(governance\.r6_studio_client_catalog|governance\.r6_studio_client_schema|governance\.r6_experiment_scaffold|governance\.r6_experiment_freeze|governance\.r6_experiment_script_lint|cli\.r6_studio_client_smoke|cli\.r6_operator_authored_replay|cli\.r6_studio_client_cli_parity)$"`.
3. By hand in a scratch root: `op new-experiment demo --root <scratch>`, edit, `op freeze demo --root <scratch>`, then the runner with `--entry`.
