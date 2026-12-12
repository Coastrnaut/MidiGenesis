# Quickstart: validating MG-1192

1. Before and after: `ctest --preset windows-msvc-release -N` (same count and sorted names) and `cmake --list-presets`
   (same preset names).
2. For each ctest regex and test list in the four areas, `ctest -N -R "<regex>"` selects the same names (mapped by
   MG-1165 where renamed).
3. The integration review tests pass, including the case that writes `mg.r8.integration/1`.
4. `mg_repo_check round-wording --summary`: 0 live lines in cmake, .github, CMakePresets.json and CMakeLists.txt
   (once MG-1165 has landed; before that only kind 2/3 lines remain).
5. windows-ci, linux-ci and macos-ci green on the branch.
