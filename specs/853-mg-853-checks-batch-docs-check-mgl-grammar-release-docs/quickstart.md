# Quickstart: MG-853 (R6-277)

1. `cmake --preset windows-msvc` then build windows-msvc-release (below normal, `-j 8`).
2. Count check: `ctest --preset windows-msvc-release -N -R "^(docs\.check|docs\.mgl_grammar_complete|docs\.mgl_grammar_complete_negative|governance\.release_docs|governance\.release_docs_negative|docs\.online_offer_policy|governance\.r6_repo_check_batch_parity)"`
   (prefix match: also lists `docs.check_negative`; the anchored list of the 7 named tests plus docs.check_negative
   is the expected set).
3. Run them: `ctest --preset windows-msvc-release -R "<same regex>" -j 8`; all pass.
4. Planted defect by hand: edit a copy of README.md under a scratch root with a wrong documented output and run the
   driver with `MG_RC_ROOT` pointing at it; the test fails with a `DRIFT` line.
5. `git ls-files scripts/docs_check.py scripts/check_mgl_grammar_doc.py scripts/release_docs_check.py scripts/online_offer_docs_check.py tests/scripts/test_docs_check.py`
   prints nothing; `ctest -N` names equal `.autonomy/evidence/MG-853/ctest-names-before.txt`.
