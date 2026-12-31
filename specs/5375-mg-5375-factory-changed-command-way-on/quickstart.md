# Quickstart: MG-5375

Only with the stand-in program and the mock; no real send.

1. Plan and approve three songs, send the first, change the command line, run again: the run pauses with exit 4 and the texts of [contracts/texts.md](contracts/texts.md) name songs 2-3.
2. Follow the text: a pool with songs 2 and 3, a new folder, an approval, a run. The stand-in program has started three times in all, once for each song.
3. Change the kept check sums of a planned folder as an older version would have written them; run, rerun and plan there: the third text, nothing written.
4. With a limit, one refused song and one with an uncertain start: the counted sum is one worst case.

```text
ctest --preset agent-ninja-release -R "mg_5375|mg_4574|factory"
```
