# Quickstart: MG-850 (R6-274)

1. `cmake --preset windows-msvc` then build Release (`cmake --build --preset windows-msvc-release -j 8`).
2. Count check: `ctest --preset windows-msvc-release -N -R "^(research\.round3_mg304|docs\.round4_research_mg583|docs\.round5_research_mg613|docs\.round5_research_negative|docs\.round4_guide_mg604|governance\.r6_repo_check_batch_parity)"` gives Total Tests: 6.
3. All batch names: `ctest --preset windows-msvc-release -R "round3_mg30|round3_negative|round3_guide|round4_guide|round3_guides_negative|round4_research|round5_research|r6_repo_check" -j 8` passes.
4. Manual: `build/windows-msvc/tools/repo_check/Release/mg_repo_check round5-research --root .` prints the MG-613 line.
5. Evidence: `.autonomy/evidence/MG-850/parity.md` all cases identical; `ctest-names.diff` empty.
