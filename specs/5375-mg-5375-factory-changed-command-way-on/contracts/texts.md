# Contract: the texts of MG-5375 (they need the owner's yes)

Numbers of songs are written as ranges: `2-4, 7`.

## The way on (one text, used in all three places)

```text
Approving this plan again does not help, because it keeps the old command line. Make a song list with only the unsent songs ({numbers}), plan it in a new run folder and approve that plan.
```

With uncertain songs, added at the end:

```text
Not known whether these were sent: {numbers}. Look at your account before you make them again.
```

Without unsent songs, instead of the second sentence:

```text
No song of this plan is unsent.
```

## Refusal right before the start (`factory.argv_mismatch`, exit 4 as today)

```text
song {N}: the command line differs from the approved plan (planned {sha}, now {sha}); nothing was sent for it. {the way on}
```

When only options are missing that the installed Claude Code does not have (`factory.argv_mismatch`, exit 4 as today):

```text
song {N}: the command line differs from the approved plan, because the installed Claude Code does not have {options}; nothing was sent for it. A new plan would be refused in the same way. Use a version of Claude Code that has them, then run this plan again.
```

## Next step of that song in the state of the run

```text
nothing was sent for this song; plan the unsent songs in a new run folder and approve that plan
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
starts. Approving again does not help: make a pool with only the unsent songs, plan it in a new run folder and approve that plan. After an update of MidiGenesis that builds other command lines, `factory run`, `rerun` and
`plan` refuse the old folder with the same code.
```
