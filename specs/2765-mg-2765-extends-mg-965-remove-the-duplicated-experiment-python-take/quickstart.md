# Quickstart: MG-2765

1. `ctest --preset agent-ninja-release -R "^backlog\.r8_492\.ac01$"` (through the test token) prints
   `mg965 wording note: OK (4 facts, 5 planted rejected)`.
2. Planted check by hand: run the driver with `-DNOTE=` a copy lacking `fa57165b3`; it ends `FAILED` naming
   `MISSING F2 in note`.

## Converge (2026-12-12, by reading only; no test or check program was run)

NOT converged: FR-002 and SC-001 are unmet on this branch, because the ledger note was dropped when integ/build-1000
was merged (feature branches make no ledger edits). T002 and T004 already cover the gaps, so no task is appended.
The lead records the note with this command, then runs `mg_ledger --root . validate`:

```
mg_ledger --root . wording MG-965 --note "MG-2765 wording note: amendment 003 says studio.py stays byte-unchanged before MG-769; untrue since fa57165b3 (2026-12-08 19:03 EST, regen after C57-C59, before the MG-769 pass): api block only (album add-track compile_seed/song, auto album guard); the call-and-record runtime lines 60-503 unchanged and every existing call unchanged; no FR or SC id changes (specs/2765-*/mg-965-wording-note.md)"
```
