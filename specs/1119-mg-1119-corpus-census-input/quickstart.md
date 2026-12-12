# Quickstart: MG-1119 validation (own build tree)

1. `ctest -R "^governance\.r6_corpus_census$"` -> pass (CC-001..CC-024 plus CC-002b and the planted count case), or the unchanged skip line when local corpus sources are absent.
2. `cmake -E sha256sum tests/fixtures/r6_corpus_census/x8-results.md` equals `kX8Sha256`.
