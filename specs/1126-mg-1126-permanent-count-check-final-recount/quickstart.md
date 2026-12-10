# Quickstart: MG-1126 validation (own build tree)

1. Run `ctest -R "^governance\.r8_docs_count_live_planted$"`. Expected: all 6 planted cases behave as specified.
2. Run `ctest -R "^governance\.r8_docs_count_live$"`. Expected output: `docs-count: <n> of max <m>`, with n <= m and 0 UNKNOWN.
3. After the final recount, set the ratchet file to 39 and run the same test. Expected: pass, and `--record` on the final record prints 0 lines.
