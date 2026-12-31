# Contract: the texts of MG-5375 (they need the owner's yes)

MG-5386 joins together with this feature. It replaces the way on (a song list made by hand) with `factory plan --unsent-from`; its texts in `specs/5386-mg-5386-factory-plan-unsent-songs/contracts/command.md` are the ones that a person sees.

Numbers of songs are written as ranges: `2-4, 7`.

## The way on (one text, used at the pause and in the old folder)

```text
Approving this plan again does not help, because it keeps the old command line. Plan the unsent songs ({numbers}) in a new run folder with `factory plan --unsent-from` and approve that plan. From then on this folder doesn't send them any more. Only this run folder was looked at; songs that were sent from another one can't be seen here. If there are such songs, don't approve the new plan, because it would send them again.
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
nothing was sent now; approving this plan again does not help; plan the unsent songs in a new run folder and approve that plan (the run's message lists them)
```

## Run, rerun or plan in a folder where only the command lines differ (`factory.argv_mismatch`)

```text
this MidiGenesis builds other command lines than the plan in this folder has; nothing was written or sent. {the way on}
```

## The line in the output of `factory plan` and `factory consent`

Plan version 2:

```text
the plan sha256 covers the command lines
```

Without a plan version:

```text
the plan sha256 does not cover the command lines; each one is compared with the plan right before its song is sent
```

## Guide (docs/cli/README.md; the first part is text W1 of the list of 2026-12-30)

```text
... one argument per line. Both are pinned in `run.json`. For a pool that names `"plan_version": 2`, as `factory import` writes it, the plan hash that `factory consent` approves covers them too. For a pool without
`plan_version` the plan hash leaves them out, so that earlier approvals stay valid; there the check before each send protects them. A send with another command line is refused with `factory.argv_mismatch` (exit 4) before Claude Code
starts. Approving again does not help: make a pool with only the unsent songs, plan it in a new run folder, approve that plan and leave the old folder alone. The message lists those songs, as this run folder knows them; it can't see songs that were sent from another one. After an update of MidiGenesis that builds other command lines, `factory run`, `rerun` and
`plan` refuse the old folder with the same code.
```
