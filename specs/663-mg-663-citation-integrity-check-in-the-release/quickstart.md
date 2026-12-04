# Quickstart: citation integrity check (MG-663)

1. Real paper, no cache (as in CI):
   `python -I scripts/r6/paper/citation_integrity.py --pdf-dir out/none`
   Expect exit 0, the summary line with `cache_hashes absent`, and reports in `out/r6/paper/citation-integrity/`.
2. Real paper with the local cache (main checkout): add `--pdf-dir C:/GIT/MidiGenesis/docs/lab/pdf`; expect
   `cache_hashes pass` unless a cached file changed.
3. Fixtures: `python -I tests/r6/paper/citations/test_citations.py recount` (and `cache`, `keys`); each prints
   `r6_citations_<group>: OK`.
4. ctest (after `cmake --preset windows-msvc`):
   `ctest --preset windows-msvc-release -R "^(governance\.r6_citations_recount|governance\.r6_citations_cache_hashes|governance\.r6_citations_keys)"`.
