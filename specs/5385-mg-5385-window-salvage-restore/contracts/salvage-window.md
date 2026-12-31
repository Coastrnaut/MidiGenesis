# Contract: salvage restore in the window (MG-5385)

- `restoreInteractive(folder, target)`: the strict restore and its message. Offers salvage when the code begins with `ws.backup.` (not
  `ws.backup.io`), `ws.migration.`, `ws.blob.`, `ws.envelope.` or `ws.health.`, or is `ws.restore.content`, and the folder has a song file.
- `actionSalvageSong` (File > Salvage Damaged Song...): folder, new folder, question, report.
- `actionSalvageReport` (File > Salvage Report...): the stored report of the open song.

Question (`salvageQuestion`): the refusal, or "A backup that can be restored is the better way, because it holds every version."; then "Salvage
restore makes a new song from the versions that can still be read, and lists what was lost. The damaged song isn't changed." Buttons
Salvage restore (`salvageYes`) and Close (default, Esc).

Report (`salvageReportDialog`, text `salvageReportText`):

```text
Versions of the damaged song: 7
Saved in the new song: 5
The same as the version before, so not saved again: 0
Lost: 2

The song file is not the one that the backup recorded.                       only then

Lost versions:
Version 3 of main, saved TIME: it can't be read (CODE)
Version 7 of draft, saved TIME: the new song did not take it (CODE)

The same as the version before:                                              only when there are some
Version 4 of main

Branches that start elsewhere, because the version they started from is lost:
draft starts from an earlier version
draft starts from an empty first version

Merges that no longer name the branch they took from: N                      only when N > 0

Not carried over: sessions, proposals, named versions, checkpoints
```

TIME is local, in the short form of the computer's settings. Right after a salvage two sentences follow: how to go on and where the list is.
