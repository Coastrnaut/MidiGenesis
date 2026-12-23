# MG-1874 run evidence (slot 6, 2026-12-22, at e963a3f199)

Commands `mg_evidence brief generate` and `brief check` (grammar v3, sha256 6ae567c4...feafb, at 7986c1190 on research/paper).
Test evidence.brief_grammar: passed. Zero seed, k = 1 gives the grammar's test vector (all five digests, indexes and
values: P1, 112, B, minor, dark; also recomputed independently with Python hashlib); two generations byte-identical and
equal to the grammar section 6 template; refusals exit 7: grammar_unknown, seed, k, out_exists. Planted briefs caught,
each with exactly its rule id: V1 (order swap; CRLF line ends), V2, V3, V4, V5, V6, V7 (with --seed/--k), V8 (four
sentences; 61 words). V9, copying and artist imitation are listed as reading checks not run.
governance.interface_index and governance.r6_test_honesty passed. Shared files: tools/evidence/commands.cpp,
tools/evidence/CMakeLists.txt, tests/evidence/CMakeLists.txt.
