# Quickstart: MG-723
1. Build the Release tree (agent-ninja-release preset).
2. `ctest --preset windows-msvc-release -R "^(core\.r6_critique_splitter|core\.r6_critique_splitter_real_recall)"`
3. Read tests/r6/critique/splitter/real-text-recall.json (or the skip line when the recorded sources are absent).
