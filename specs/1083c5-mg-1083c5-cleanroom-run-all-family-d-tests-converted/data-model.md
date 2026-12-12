# Data Model: MG-1083c5

- **Clean-room case**: label, arguments, wanted exit (optional), root (commit mode) or none (compare mode); compared:
  exits, normalized report bytes, error line.
- **Run-all pair**: name, arguments; compared: exit, stdout document, plan.json, summary.json (manifest_sha256 blanked),
  bundle content entries, content root.
- **Journal case**: torn, damaged, unlisted; tuple (exit, outcome, torn, deviations, first_rerun, reused, rerun).
- **Assertion id**: CR-001.. (clean room), RA-001.. (run all); one per old `expect`.
- **Mutant**: oracle copy name, literal replaced in evidence.py, tests expected to fail.
