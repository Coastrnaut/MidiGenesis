# Quickstart: MG-1022 (after the lead's go)

Build through the token, then (test token): `ctest --preset agent-ninja-release -R
"zzz|cli\.r8_explicit_inputs|governance\.r8_reader_docs_reads|cli\.r7_corpus|theory|stats_power|r6_cli_parity|zzz" -j 4 --timeout 900`.
Expected: 9/9 refusals by name, 6/6 equal outputs in a root without docs, 0 docs literals, planted literal caught.
