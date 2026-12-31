# Contract: the texts of MG-5375 (they need the owner's yes)

MG-5386 joins together with this feature. It replaces the way on (a song list made by hand) with `factory plan --unsent-from`; its texts in `specs/5386-mg-5386-factory-plan-unsent-songs/contracts/command.md` are the ones that a person sees.

Numbers of songs are written as ranges: `2-4, 7`.

## The way on (one text, used at the pause and in the old folder)

```text
Approving this plan again does not help, because it keeps the old command line. Plan the unsent songs ({numbers}) in a new run folder with `factory plan --unsent-from` and approve that plan. From then on this folder doesn't send them any more. Only this run folder was looked at; songs that were sent from another one can't be seen here. If there are such songs, don't approve the new plan and don't run this folder again, because both would send them again.
```

With uncertain songs, added at the end:

```text
Not known whether these were sent: {numbers}. Look at your account before you make them again.
```

Without unsent songs, instead of the second and third sentence:

```text
No song of this plan is surely unsent. Only this run folder was looked at; songs that were sent from another one can't be seen here.
```

While another run holds the folder, instead of everything after the first sentence:

```text
This run folder is in use now, so its unsent songs can't be listed. Give the command again when that run has ended.
```

In a study, added at the end:

```text
A new plan of a study needs its own protocol record.
```

## Refusal right before the start (`factory.argv_mismatch`, exit 4 as today)

```text
cell {N}: the command line differs from the approved plan (planned {sha}, now {sha}); nothing was sent now. {the way on}
```

The word "now" matters: an earlier attempt of the same song may have been sent.

## Next step of that song in the state of the run

```text
nothing was sent now; approving this plan again does not help; plan the unsent songs with factory plan --unsent-from and approve that plan (the run's message lists them)
```

`factory status` ends its line `run paused factory.argv_mismatch` with `: {the way on}`, made from the folder as it is at that moment. While a run is alive in the folder, the line has no way on.

## Run, rerun or plan in a folder where only the command lines differ (`factory.argv_mismatch`)

```text
this MidiGenesis builds other command lines than the plan in this folder has; nothing was written or sent. {the way on}
```

## The line in the output of `factory plan` and `factory consent`

Plan version 2:

```text
your approval of this plan covers the command lines too
```

Without a plan version:

```text
your approval doesn't cover the command lines; each one is compared with the plan right before its song is sent
```

## Guide (docs/cli/README.md)

The paragraph "The plan shows the command-line hash of every call (MG-4574)" says what `factory plan` prints, which plans the approval covers, that a send with another command line is refused with `factory.argv_mismatch` (exit 4) before Claude Code starts, and that approving again does not help. It then gives the command:

```text
factory plan --arm ARM.json --pool POOL.json --run NEW_DIR --unsent-from OLD_DIR
```

with the limits of MG-5386 in the words of its contract. After an update of MidiGenesis that builds other command lines, `factory run`, `rerun` and `plan` refuse the old folder with the same code.
