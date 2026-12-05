# Quickstart: MG-862 (R6-280)

1. `cmake --preset windows-msvc` then build windows-msvc-release (below-normal, -j 8).
2. Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_metric_validity_table|core\.role_toolsets_doc|governance\.daw_reaper_reports|governance\.daw_ableton_reports|governance\.r6_repo_check_batch_parity)"` -> Total Tests: 5.
3. Run them; all pass. `governance.r6_repo_check_helpers` runs the new planted cases.
4. Parity evidence: `.autonomy/evidence/MG-862/parity.md` (all cases equal), `tests/repo_check/parity/r6-280.json`.
5. `git ls-files scripts/metric_validity_table.py scripts/role_toolsets_doc.py scripts/daw/reaper_report_compare.py scripts/daw/ableton_report_compare.py tests/oracles/smf_reader_independent.py` prints nothing.
