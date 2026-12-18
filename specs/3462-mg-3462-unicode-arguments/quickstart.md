# Quickstart: MG-3462

1. Configure and build Release (`agent-ninja-release`).
2. `ctest -C Release -R "^cli\.unicode_paths$"` from build/windows-msvc-ninja: passes (exit 0).
3. Before the change the same test fails at step 1 with exit 2 "No mapping for the Unicode character".
4. `ctest -R "^(cli\.(generate|validate_generated|chart_diagnostics)|governance\.repo_search_selftest)$"`: unchanged.

## Evidence

(filled in at implement)
