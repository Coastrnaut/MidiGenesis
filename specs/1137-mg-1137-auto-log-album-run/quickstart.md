# Quickstart: MG-1137

1. Build Release (token wrapper).
2. `ctest --preset agent-ninja-release -R "^(cli\.r6_auto_log_album_run|cli\.r6_auto_(run|exit_codes|batch|no_promote|album)|core\.r6_auto_album_loop)$"`
   (all pass; the new test prints `r6_auto_log_album_run: OK`).
3. Manual: import a song into P, `studio auto album --project P --album-brief tests/r6/autonomy/album/albums/clean-4.json --provider offline --seed 1 --json`
   (result `run` 1), then `studio auto log --project P --album-run 1 --json` (exit 0, `album_check` records).
