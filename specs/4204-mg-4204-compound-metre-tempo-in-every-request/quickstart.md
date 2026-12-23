# Quickstart: check the feature by hand

Needs the `midigenesis` program of this branch. Nothing here sends anything. Expected lines: [contracts/factory-tempo.md](contracts/factory-tempo.md).

1. New request: `midigenesis factory brief --profile funk --seed 7 --tempo 88 --metre 12/8 --out b.json`, then
   `midigenesis factory prompt --sheet funk-harness-used-001-200@1 --brief b.json --out-dir p`. `p/user.txt` has
   `Write TEMPO 132`.
2. Same bytes in 4/4: make a brief with `--metre 4/4` on this and on an older build; the files and both `user.txt` are
   equal.
3. Old pool: `midigenesis factory plan` over a pool from an older build with a 12/8 brief. The plan sha256 is the one of
   the older build, and the note tells how to get the new text.
4. Remark: put a 12/8 chart with TEMPO 88 as `reply.txt` beside the request as `request.txt`, make a song record and run
   `midigenesis factory post reply.txt --dialect funk --song DIR`. The remark is printed; without `request.txt` it isn't,
   and both `song.mid` are equal.

Tests: `ctest -R "^core\.factory_(brief|prompt)|^cli\.factory_"`.
