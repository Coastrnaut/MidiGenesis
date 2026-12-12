# Quickstart: located passages

1. `ctest --preset agent-ninja-release -R "^core\.screen_passage$"` - reference bars 9-10 quoted at song bars 17-18:
   passage song bars [17, 18], reference bars [9, 10]; two equal-score sources each get their own spans, also with
   their labels swapped.
2. `ctest --preset agent-ninja-release -R "^cli\.screen_passage$"` - quote_song.mgl against refs_long.json twice:
   identical bytes, passage song bars [3, 4], reference bars [9, 10].
3. MG-669 tests pass with the regenerated golden.
