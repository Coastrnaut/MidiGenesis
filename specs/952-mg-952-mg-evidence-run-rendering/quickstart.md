# Quickstart: MG-952 validation

Prerequisites: a Release build with mg_evidence and the studio CLIs; MG-951 and MG-915 on the branch. Planted inputs
only.

1. `ctest --preset windows-msvc-release -R "^evidence\.r7_run_rendering$"`. Expected: every render branch and run
   folder gives byte-identical result.md and deviations.md, manifests differ only in declared fields, each banned
   wording gives the same finding, and the guard agrees with MG-915's lint on the repository's result.md files. The
   test prints `r7_run_rendering: OK`.
2. Read specs/952-mg-952-mg-evidence-run-rendering/equivalence.md and the path-map rows.
