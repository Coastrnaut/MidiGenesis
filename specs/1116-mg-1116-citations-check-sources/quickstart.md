# Quickstart: MG-1116 validation (on the change's commit, own build tree)

1. `ctest -R "^governance\.r8_citations_rule_parity$"` -> pass (C++ rule equals the baseline and every planted fixture; 10 written paths unchanged).
2. `ctest -R "^governance\.r6_citations_(recount|keys|cache_hashes|source_pins)$"` -> pass.
3. `ctest -R "^governance\.r8_citations_readers$"` -> pass (no reader of `tools/integrate.py` or `SOURCES.md`).
4. `git log --follow docs/lab/paper/sources.md` shows the two rename steps.
