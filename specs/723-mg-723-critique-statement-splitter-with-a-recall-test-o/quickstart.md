# Quickstart: MG-723
1. Build the Release tree (agent-ninja-release preset).
2. `ctest --preset windows-msvc-release -R "^(core\.r6_critique_splitter|core\.r6_critique_splitter_real_recall)"`
3. Read tests/r6/critique/splitter/real-text-recall.json (or the skip line when the recorded sources are absent).

Expected: `r6_critique_splitter_check: OK (600/600 statements, 24 paragraphs, byte-identical)`; the real-recall check
prints `items 6, references n, matched m, recall r` and its OK line, or `skip: recorded critique sources not
available (...)` and its OK line on a machine without the local MG-642 evidence.
