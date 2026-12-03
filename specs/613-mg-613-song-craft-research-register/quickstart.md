# Quickstart: MG-613 validation

From the repository root (warm slot 7), offline:

1. `python -I scripts/round5_research_check.py` → `round5 research MG-613: 32/32 features, ... 0 defects`, exit 0.
2. `python -I scripts/round5_research_check.py --self-test` → `round5 research negative: N/N mutations rejected, 0 failures`.
3. `python -I scripts/research_check.py` → `OK: ... sources, 165/165 features covered ...`, exit 0.
4. `cmake --preset windows-msvc` (registers the new tests), then
   `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 16` → all pass.

Expected failure (red phase): before the note exists, step 1 exits 2 (`cannot read`), recorded in
`.autonomy/evidence/MG-613/red-phase.log`.
