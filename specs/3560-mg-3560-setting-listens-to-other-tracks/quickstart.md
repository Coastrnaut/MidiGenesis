# Quickstart: check MG-3560

Build through the build token, then:

```text
ctest --preset agent-ninja-release -R "fair_listen|fair_ab|ab_audition|regen|variant"
```

Expected: `core.fair_listen` prints `fair_listen_check: OK`:

1. "Fits the other tracks", whole song: side A (plain) has at least one clash with Keys, side B none; the records say plain generation and fits the other tracks; the verdict is fair.
2. "...and repeats the song's motif", whole song, four sections: side A opens fewer than four sections with the motif, side B all four, with no clash.
3. Refusals: a drum track, a song where only the made track plays, a track without a two-note bar; nothing stored.
4. Verdicts: plain against motif, or an old setting against a new one, are not fair.

`fair_ab_check` passes unchanged; `test_ab_audition` shows the new settings and the whole song allowed for them.
