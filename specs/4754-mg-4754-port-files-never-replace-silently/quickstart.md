# Quickstart: MG-4754

Build `midigenesis`, `mg_core_tests` and `test_planned_midi_export`, then run through the test pool:

`ctest --preset agent-ninja-release -R "^(cli\.export_ports|core\.output_files|.*planned_midi_export)" -j 8 --timeout 900`

Expected: all pass. By hand: a two-port song named `song-port1.mid`, exported with `--out song.mid --ports 2`, exits 2 and keeps
its bytes. The rules are in [the contract](contracts/output-files.md).
