# Quickstart: MG-1111

From the slot root, after the Release build (token wrapper):

1. `ctest --preset agent-ninja-release -R "^(cli\.r6_auto_album_saves_album|cli\.r6_auto_album|core\.r6_auto_album_(loop|locality)|cli\.r6_studio_c57_e32_routes)$"`
   Expect all pass; the new test prints `r6_auto_album_saves_album: OK`.
2. `ctest --preset agent-ninja-release -R "^(evidence\..*|research\.r(6|7_equiv)_e32)"` (E32 replay with and without the
   album step; the research tests report Not Run when their pinned interpreter is absent).
3. Manual: `midigenesis_ws import tests/fixtures/r6/main/songs/main-01.mgl --into P --json`, then
   `midigenesis_ws studio auto album --project P --album-brief tests/r6/autonomy/album/albums/clean-4.json --provider offline --seed 1 --json`
   (result `album.number` 1), then `midigenesis_ws studio album duplicates --project P --json` (exit 0).
