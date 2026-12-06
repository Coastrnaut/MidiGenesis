# Quickstart: MG-866

From the slot root (agent build wrapper per CLAUDE.md):

1. `cmake --preset windows-msvc-ninja`, then build `agent-ninja-release`.
2. `ctest --preset agent-ninja-release -R "^(governance\.r6_readme_status|governance\.r6_repo_check_batch_parity|docs\.r6_readme_loopback_wording|docs\.r6_engines_determinism_scope|docs\.r6_spec215_soft_tempo|governance\.r6_style_band_sources|governance\.r6_fixture_manifest|governance\.r6_critique_stored_corpus|governance\.round5_journey_record_hygiene|cli\.r6_studio_core|cli\.r6_studio_deterministic|cli\.r6_studio_core_host_parity|governance\.r6_repo_check_helpers|governance\.r6_no_python_tooling)$"` passes.
3. `ctest -N` name list equals the base commit's list (`.autonomy/evidence/MG-866/ctest-names.diff` empty).
4. `find tests/r6/claims_docs tests/r6/hardening tests/r6/holdout_sealed tests/r6/fixture_manifest tests/r6/style_bands tests/r6/critique/stored -name "*.py"` prints nothing.
5. `mg_repo_check holdout-sealed --root . --self-test` passes; never pass the real `out/r6-holdout` as `--holdout-root` during development.
