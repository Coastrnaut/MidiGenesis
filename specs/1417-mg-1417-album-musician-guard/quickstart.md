# Quickstart: check undeclared album links

Run:

```bash
cmake --build --preset <your-release-build> --target mg_core_tests
ctest --preset <your-release-test> -R "^(core\.album_links_undeclared|cli\.studio\.album_check_undeclared_links)$"
```

Expected: `album_undeclared_links_check: OK`. The program checks, on constructed albums:

1. two songs sharing an undeclared six-note figure at different transpositions: `undeclared == 1`, the pair listed;
   the same with the second song at half tempo;
2. the same figure declared in the bible (whole, or a four-note motif inside it): held out and counted as declared,
   not undeclared; a motif that only partly overlaps the figure leaves it undeclared;
3. no shared figure: `undeclared == 0`, no pair;
4. six repeated notes in two songs: one link (MG-1234 makes no exception for repeated notes);
5. one produced song: `not_applicable`, the other tracks listed as not measured;
6. the planted declared-only measurement reports 0 undeclared on album 1, and the check rejects it;
7. 15 shared figures: `undeclared == 15`, 8 listed, `pairs_complete` true;
8. refusals: `ws.album.metrics` and `ws.album.bible`;
9. the same JSON bytes twice, and the MG-695 constraint results byte-identical before and after measuring links.

`studio album check --project <dir> --json` shows `links` beside `palette`.

## Results (2026-12-21, slot 1, Release build)

- `core.album_links_undeclared` and `cli.studio.album_check_undeclared_links` pass.
- Fail check: with the undeclared count set to 0, both fail ("a song shared by two tracks gives undeclared links, not
  zero"). Restored, both pass.
