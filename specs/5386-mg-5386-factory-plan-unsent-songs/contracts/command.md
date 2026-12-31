# Contract: command and texts of MG-5386 (the texts need the owner's yes)

## Command

```text
factory plan --arm ARM.json --pool POOL.json --run NEW_DIR --unsent-from OLD_DIR [the other options of plan]
```

`POOL.json` is the song list of the old folder. `--unsent-from` belongs to `factory plan` only.

## Output of the plan, added

```text
taken from {old}: songs {numbers}. Approving this plan stops {old} from sending them.
not taken, because it isn't known whether they were sent: {numbers}. Look at your account before you make them again.
```

## Refusals of the plan and of the approval (`factory.unsent_from`; nothing is written)

| When | Text |
|---|---|
| not a run folder | `{old} is not a factory run folder; nothing was planned` |
| the same folder | `--unsent-from names the new run folder itself; give the old one` |
| another song list | `{old} was planned with another song list; give the one it was planned with` |
| in use | `{old} is in use now, or its lock can't be read. Try again when that run has ended; nothing was written` |
| nothing unsent | `no song of {old} is surely unsent; nothing was planned` + the text about uncertain songs |
| at the approval: a song isn't unsent any more | `song {numbers} of {old} isn't surely unsent any more; this plan is not approved. Make a new plan in a new run folder` |
| at the approval: taken by another folder | `songs {numbers} of {old} are in the plan {other} already; this plan is not approved` |
| at the approval: the note can't be written | `{file} could not be written ({why}), so the plan is not approved; nothing was sent` |

| at the approval: another folder is at that place | `{old} isn't the run folder that these songs were taken from, or it is gone; this plan is not approved` |

An approval that takes songs over ends with `{old} doesn't send songs {numbers} any more`.

Without the approval, the new folder refuses to send on every route, the mock included (`consent.required`).

## Refusal in the old folder

`factory.songs_taken_over`:

```text
songs {numbers} are in the plan {new} now, so this folder doesn't send them any more; nothing was sent
```

`factory.taken_over_unreadable`:

```text
{file} can't be read, so it isn't known which songs of this folder are in another plan; nothing was sent. Put back a copy of the file
```

`factory status` ends with this line, and `--json` has `taken_over` (a list of `run` and `songs`): `songs {numbers} are in the plan {new} now; this folder doesn't send them any more`.

## The way on of MG-5375 (replaces its second and third sentence)

```text
Plan the unsent songs ({numbers}) in a new run folder with `factory plan --unsent-from` and approve that plan. From then on this folder doesn't send them any more. Only this run folder was looked at; songs that were sent from another one can't be seen here. If there are such songs, make a song list without them instead.
```

With taken songs, added:

```text
Songs {numbers} are in the plan {new} now.
```

The next step of the refused song: `nothing was sent now; approving this plan again does not help; plan the unsent songs with factory plan --unsent-from and approve that plan (the run's message lists them)`
