# Quickstart: MG-1534

1. Build `mg_core_tests` and `midigenesis` (agent preset, through the build token).
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0179\."` runs:
   - `backlog.cap_0179.ac03_report_reads_back_written_file`: exports a planted 3-track song as a bundle, checks every
     written file is listed with programs and tempo, then repeats with the planted fault and checks the listed programs are 0.
   - `backlog.cap_0179.ac02_studio_rewrites_equal_cli.lines`: the CLI's stderr for export-planned and midi-export equals the
     shared formatter's lines for the same song (split a).
   - `backlog.cap_0179.ac02_studio_rewrites_equal_cli` (split b, tests/gui, QT_QPA_PLATFORM=offscreen).
3. Expected: each prints `export_owner_check: OK` (or the GUI test's pass line); MIDI sha256 unchanged against the run without
   the feature.
