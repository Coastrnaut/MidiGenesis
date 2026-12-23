# Quickstart: MG-4143

From a build that contains the change (shared drop or slot build), from the slot root:

    ctest --test-dir <build>/build/windows-msvc-ninja -C Release -R "^(cli\.(exit_names_files|chart_midi_analysis|exit_codes|cli_faults_bytes|chart_write|occurrence_lock)|mcp\.(chart_refusal_codes|chart_cli_parity))$" --timeout 900

Expected: every test passes. `cli.exit_names_files` prints `exit_names_files: OK` after it has run every row of
[contracts/exit-codes.md](contracts/exit-codes.md); `mcp.chart_refusal_codes` prints `chart_refusal_codes: OK`.

Planted-fault check: the same two scripts run against the programs of fb5dd0b012
(C:/GIT/MidiGenesis-tmp/studio-fb5dd0b012/bin) fail on their first route (melody track exits 5, not 2).
