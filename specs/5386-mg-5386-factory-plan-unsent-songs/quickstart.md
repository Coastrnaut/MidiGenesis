# Quickstart: MG-5386

Only with the stand-in program, the mock and planted routes; no real send.

1. Plan and approve three songs, send the first, stop. `factory plan --unsent-from` into a new folder: the plan holds songs 2-3.
2. Before the approval, the new folder sends nothing. After it, the old folder refuses run, rerun of song 2 and interleave, and the new folder sends songs 2 and 3. Three starts in all.
3. End the program before the note, between note and approval, and after the approval. After each, start the old folder and then the new one, and the other way round: no song is started twice.
4. Make the note unwritable and unreadable: no approval, no send.
5. Plans kept in the tests: the same check sums.

```text
ctest --preset agent-ninja-release -R "mg_5386|mg_5375|factory"
```

Planted faults, kept as patches in this folder and not run: `planted-old-folder-sends.patch`, `planted-approval-before-note.patch`; the third is `planted-last-attempt-only.patch` of MG-5375.
