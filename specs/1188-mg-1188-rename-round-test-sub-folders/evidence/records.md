# Records (MG-1188)

- `ctest -N`: 2342 tests before and after; sorted names identical.
- No record file in the diff (specs/ only this feature's folder, no .autonomy/, no docs/lab record).
- `mg_ledger validate`: ledger valid. `mg_ledger registration-unchanged --base origin/round8/specs`: OK.
- Path map: 159 rows `old_path new_path MG-1188`, sorted by old path; pinned files get no row.
- Ratchet lowered with `--lower-ratchet` (tests/governance 2420 -> 2308 lines, 121 -> 2 paths; tests/journeys 17 -> 16,
  4 -> 0 paths; tests/ledger_cpp paths 50 -> 44; tools 2227 -> 2212; tests/repo_check 712 -> 684 and a few others whose
  comments named the moved paths). The kept old folder is not given a test-selection row (its line would raise the
  cmake area); a change to the five kept files runs the full gate tier.
