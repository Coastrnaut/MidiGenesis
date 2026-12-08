# Quickstart: validating MG-955

Prerequisites: a Release build with mg_evidence and midigenesis_ws (agent preset), Python for the oracle.

1. Old vs new on the planted root (S/P inputs only):
   `ctest --preset agent-ninja-release -R "^(evidence\.r7_release)$"` — expect the OK line only after: manifest, README and
   every output identical apart from the declared fields; 4 of 4 planted assemble failures and 6 of 6 planted check
   cases equal; refs before equal refs after; the planted failing verdict reported as a failure.
2. The existing scenarios on both tools:
   `ctest --preset agent-ninja-release -R "^governance\.r6_release_(complete|verify|reuse)$"`.
3. Never run on the repository's results, the committed evidence release, out/r6-holdout, its backup or the sealed
   briefs; the harness refuses the repository root for `--bin-root`.
