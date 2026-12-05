# Quickstart: MG-849

1. `cmake --preset windows-msvc` then build `windows-msvc-release` (below-normal priority, `-j 8`).
2. Count check: `ctest --preset windows-msvc-release -N -R "^(docs\.guide_ai_composer|docs\.guide_developer_architecture|docs\.guide_privacy_security|docs\.guide_audit_facts|docs\.guide_audit_facts_negative|docs\.audit_fields|docs\.audit_fields_selftest|docs\.song_album_guide_mg640|docs\.song_album_guide_negative|governance\.r6_repo_check_batch_parity)"` -> Total Tests: 10.
3. Run them (same regex, `-j 8`): all pass; `docs.guide_facts_negative` and `governance.r6_repo_check_helpers` pass.
4. `git ls-files scripts/guide_facts_check.py scripts/guide_audit_facts_check.py scripts/audit_fields_doc_check.py scripts/song_album_guide_check.py` prints nothing.
5. `.autonomy/evidence/MG-849/ctest-names.diff` is empty; `parity.md` shows equal verdicts for every case.
