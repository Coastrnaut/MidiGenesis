# Quickstart: MG-3724 round 2

1. Build (`--target mg_core_tests midigenesis`) and run `ctest -R "^analysis\.(chart_credited_families|fault_)"`.
2. `midigenesis target check P P --rules lock/<genre file> --genre <g> --json`: `v4.graded` equals `v1.graded`.
3. Rerun from MidiGenesis-tmp/chart2/remedy2-<sha>/scripts: run.py (rows), analyse.py (bars), v1_and_census.py
   (identity, headroom), report.py (md, json, SHA256SUMS).
4. `sha256sum -c SHA256SUMS` in chart2/lock.
