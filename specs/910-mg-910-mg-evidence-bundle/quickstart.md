# Quickstart: MG-910

From the slot root after a Release build (agent-ninja-release):

1. `ctest --preset agent-ninja-release -R "^(evidence\.r7_bundle|evidence\.r7_lineage)$" --timeout 900`
   Expected: both pass; logs under build/windows-msvc-ninja/Release/evidence/r7_bundle and r7_lineage list each
   planted case with `same` for C++ and Python.
2. Manual check on a planted folder:
   `mg_evidence bundle write <dir> --json` then `mg_evidence bundle verify <dir>/bundle.zip --json` gives
   `verified`; editing one byte inside the zip gives `bundle_mismatch` naming the entry.
3. `mg_evidence bundle compare --reference a.zip --candidate a.zip --report-dir <tmp>` gives `identical` and writes
   cleanroom-report.json and .md.
