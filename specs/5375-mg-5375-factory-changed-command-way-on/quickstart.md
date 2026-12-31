# Quickstart: MG-5375

Only with the stand-in program and the mock; no real send.

1. Plan and approve three songs, send the first, change the command line, run again: the run pauses with exit 4 and the texts of [contracts/texts.md](contracts/texts.md) name songs 2-3.
2. Follow the text: a pool with songs 2 and 3, a new folder, an approval, a run. The stand-in program has started three times in all, once for each song.
3. Change the kept check sums of a planned folder as an older version would have written them; run, rerun and plan there: the third text, nothing written.
4. With a limit, one refused song and one with an uncertain start: the counted sum is one worst case. With a paid first attempt and a refused second one of the same song: the amount of the first.
5. A song whose first attempt was sent and whose rerun is refused isn't in the list. The planted fault `planted-last-attempt-only.patch` (judging by the last attempt only; kept as a patch, not run) must turn `backlog.mg_5375.groups` red.
   The planted fault `planted-failure-kind-only.patch` (a failure "before sending" counts as never started; a patch too, not run) must turn the same test red.
6. Cut the last line of the start log, take the log or the state away, or hold the folder's lock: no song without a trace is listed as unsent, and with the lock held there is no list.

```text
ctest --preset agent-ninja-release -R "mg_5375|mg_4574|factory"
```
