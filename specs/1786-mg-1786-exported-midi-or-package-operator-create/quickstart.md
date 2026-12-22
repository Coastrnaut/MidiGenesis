# Quickstart: MG-1786

1. Build `mg_core_tests`, `midigenesis_ws`, `mg_oracle_smf` (agent preset, build token).
2. `ctest --preset agent-ninja-release -R "^(backlog\.cap_0299\.ac02_cli_production_midi_equals_studio|governance\.r6_cli_parity(_planted)?|cli\.r6_parity_golden)$"`
3. Expected: `export_cli_production_revision: OK`; the parity checks print their OK lines; the planted conductor drop is
   reported as a failure inside the script and the script still prints OK (negative control passed).
