# Quickstart: MG-4253

Needs a Release build. No provider and no key.

1. Write a made-up chart with a snare row of 36 steps in 4/4 (see `tests/cli/chart_filled_row.cmake`), and a copy with 12 dots more.
2. `midigenesis midi-export row36.mgchart --dialect funk --out a.mid` prints the warning of [contracts/filled-row.md](contracts/filled-row.md)
   and exits 0. The copy exports without a warning. Both MIDI files have the same SHA-256.
3. The same with `--strict-warnings` exits 5 and writes no file.
4. `midigenesis factory record init S --header H.json`, then `factory post row36.mgchart --dialect funk --song S --number 001` prints the
   remark. `S/attempt-1/post.json` has `remarks`.
5. `midigenesis factory reprove` over that folder reports `reproved`.
6. Tests: `ctest -R "^mgl\.chart_filled_row$|^cli\.chart_filled_row$|^core\.factory_run|^core\.factory_songs$|filled_row"`.
