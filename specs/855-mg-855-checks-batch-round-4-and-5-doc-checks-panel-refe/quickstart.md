# Quickstart: MG-855

1. `cmake --preset windows-msvc` then build `mg_repo_check` (Release).
2. `ctest --preset windows-msvc-release -R "^(docs\.panel_reference|docs\.prompt_kit_ab|docs\.songwriter_guide_ab|docs\.round4_scripted_journeys|governance\.round4_accessibility_gate|governance\.r6_repo_check_batch_parity)"`
   lists 11 tests, all pass.
3. `mg_repo_check panel-reference --plant out/mg855/p` writes the planted roots; each fails with its defect class.
4. `.autonomy/evidence/MG-855/parity.md` shows equal verdicts; `git ls-files scripts/panel_reference.py` prints nothing.
