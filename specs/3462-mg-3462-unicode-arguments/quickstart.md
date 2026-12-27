# Quickstart: MG-3462

1. Configure and build Release (`agent-ninja-release`).
2. `ctest -C Release -R "^cli\.unicode_paths$"` from build/windows-msvc-ninja: passes (exit 0).
3. Before the change the same test fails at step 1 with exit 2 "No mapping for the Unicode character".
4. `ctest -R "^(cli\.(generate|validate_generated|chart_diagnostics)|governance\.repo_search_selftest)$"`: unchanged.

## Evidence

2026-12-18, Windows Release, slot-7 (branch feat/mg-3462-unicode-args from main 3f243d34f):

- Before the fix (T002, slot7-targeted19.log): generate, validate and midi-export ended with exit 2 and "No mapping for
  the Unicode character"; midigenesis_mcp printed the root as `Zaz?lc ???`; the visual host ended with exit 2;
  mg_repo_check (already UTF-8, MG-3448) answered as for the ASCII folder.
- After the fix (slot7-targeted21.log): cli.unicode_paths passed with 10 of 10 checks. Generate and validate succeeded,
  the generated song was byte-identical to the ASCII twin's, and midi-export --dir wrote the same 10 files
  byte-identical to the ASCII twin's. The MCP root was printed intact, the visual host exited 3 (missing library),
  mg_repo_check matched the ASCII exit code and its manifest names the folder, and no run printed the mapping error.
- Targeted (slot7-targeted22.log): 43 of 43 passed (cli.generate, cli.validate_generated, cli.chart_diagnostics,
  cli.unicode_paths, governance.repo_search_selftest, mcp.*, visualhost.*).
- Product guards (slot7-product18.log): 2393 of 2395 passed. core.experiment_arm failed and core.chart_lossless timed
  out (300 s) under -j 8; neither touches the changed programs' arguments, and both passed when rerun alone (slot7-targeted23.log: experiment_arm 82 s, chart_lossless 193 s, close to its
  300 s limit under load, a known-flaky candidate).
