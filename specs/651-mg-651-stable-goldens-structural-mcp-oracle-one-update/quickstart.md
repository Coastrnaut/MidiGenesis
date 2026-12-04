# Quickstart: validate MG-651

1. Configure and build Release: `cmake --preset windows-msvc`, `cmake --build --preset windows-msvc-release -j 8`.
2. Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_mcp_interop_structural|governance\.r6_update_goldens_report|governance\.r6_pin_manifest|governance\.r6_repin_cause|governance\.r6_model_ref_single_source|cli\.mgl_compile_deterministic_midi|cli\.mgl_compile_deterministic_project|cli\.mgl_corpus_reproduce|cli\.reproduce|core\.regression_library)"` -> Total Tests: 10.
3. Run them plus `ctest --preset windows-msvc-release -R "^mcp\.stdio_|songwriter_guide"`: all pass.
4. Front end on a clean tree: `python -I scripts/update_goldens.py --class mcp --reason "check"` -> `OK 0 changed`.
5. Pins: `python -I scripts/update_goldens.py --check-pins` -> `pins: OK`.
6. Causes on the branch: `python -I scripts/repin_cause_check.py --range main..HEAD` -> exit 0.
7. Determinism fixtures: `git diff --stat main -- tests/fixtures/regression tests/fixtures/mgl/corpus/corpus.json tests/fixtures/mgl/compile/oracle.json` is empty.
