# Quickstart: validate MG-895

1. `midigenesis generate --preset techno --seed 7 --project song.mgproj --out song.mid`
2. `midigenesis analyze song.mgproj` → note `composite`.
3. `midigenesis_ws studio analyze --composite --input song.mgproj --json` → `composite` equals step 2 (profile, score, coverage, basis, source).
4. `ctest --preset agent-ninja-release -R "^(cli\.r6_studio_analyze_composite|cli\.r6_studio_analyze|governance\.r6_studio_catalog_docs|governance\.r6_cli_parity|governance\.r6_cli_reference_.*)$"` all pass.
