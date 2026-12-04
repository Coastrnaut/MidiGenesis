# Quickstart: MG-652

1. `python -I scripts/premerge_check.py check --branch d119dc5bfe^ --base 8c9fb5a5^` → exit 1, `STALE MG-202 .../spec.md`.
2. In a slot before merging: `scripts/agent_slot.ps1 -Slot N -Check` → exit 0 on a clean branch.
3. `python -I scripts/premerge_check.py order feat/a feat/b ...` → golden-touching branches last.
4. After a ledger write: `python -I scripts/ledger.py lint` → exit 0.
5. `python -I scripts/generated_files.py check` → exit 0; after a merge conflict on a generated file run the listed
   regeneration command (`generated_files.py list`).
6. `ctest --preset windows-msvc-release -R "^governance\.r6_"` → the six named tests pass.
