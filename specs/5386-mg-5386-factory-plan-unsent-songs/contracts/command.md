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
Only the old run folder was looked at; songs that were sent from another one can't be seen here. Don't copy run folders or put a backup of one back: a copy of the old or the new folder can send the same songs again, and you pay twice. Don't lose the new folder: the old one never sends these songs again. End every run of the old folder first, also one that hangs: it could still send its next song. Don't approve or run the old folder with a MidiGenesis from before this command: it doesn't know which songs were taken.
```

## Refusals of the plan and of the approval (`factory.unsent_from`; nothing is written)

| When | Text |
|---|---|
| not a run folder | `{old} is not a factory run folder; nothing was planned` |
| the same folder | `--unsent-from names the new run folder itself; give the old one` |
| another song list | `{old} was planned with another song list; give the one it was planned with` |
| a mock plan from a real one | `a mock plan can't take songs from a real one; nothing was planned` |
| a song changed | `song {number} has another text, title or seed now than in {old}; nothing was planned` |
| in use | `{old} is in use now, or its lock can't be read. Try again when that run has ended; nothing was written` (at the approval: `; this plan is not approved`) |
| nothing unsent | `no song of {old} is surely unsent; nothing was planned` + the text about uncertain songs |
| at the approval: a song isn't unsent any more | `song {numbers} of {old} isn't surely unsent any more; this plan is not approved. Make a new plan in a new run folder` |
| at the approval: taken by another folder | `songs {numbers} of {old} are in the plan {other} already; this plan is not approved` + the hint about that plan (below) |
| at the approval: the note can't be written | `{file} could not be written ({why}), so the plan is not approved; nothing was sent{closed}` |
| at the approval: the note can't be read | `{file} can't be read; this plan is not approved. Put back its copy, {copy}` |
| at the approval: the old approval can't be moved | `the approval of {old} could not be withdrawn ({why}), so this plan is not approved; nothing was sent{closed}` |
| at the approval: the place can't be told | `the full path of the new run folder can't be read; this plan is not approved` |
| at the approval: this folder is a copy | `this plan was approved in {new} already, and that folder is still there, so this one is a copy; this plan is not approved here. Go on in that folder` |
| at the approval: another folder is at that place | `{old} isn't the run folder that these songs were taken from, or it is gone; this plan is not approved` |

An approval of such a plan also says `{old} doesn't send songs {numbers} any more. For its other songs it needs a new approval`.

`{closed}`: `. Until you approve this plan, it may be that neither folder sends these songs. Approve it again`

The hint about a plan, at the end of a refusal that names it:

- its folder is gone: `. The folder {new} isn't there any more. If you moved it, approve its plan again in its new place`
- it has no approval: `. That plan was never approved. Approve it to send them from there`

## Refusal in the new folder (`factory.take_over_lost`)

Before the first start with `; nothing was sent`, later with `; no further song was started, and the songs so far are saved` in place of {ending}:

```text
{old} doesn't name this plan any more, so it could send the same songs{ending}. Approve this plan again; then they are taken over again
{file} can't be read, so it isn't known whether that folder sends the same songs{ending}. Put back its copy, {copy}, under the name taken-over.json
the songs of this plan belong to the folder {new}, and this folder is a copy of it{ending}. Go on in that folder
songs {numbers} may have been sent from {old} all the same{ending}. Look at `factory status` of that folder for the answer
this plan was approved in {new}, and now it is in {here}, so both could send the same songs{ending}. If this folder is a copy, go on in the other one. If you moved it, approve this plan again
the old folder {old} isn't there any more, so it isn't known whether it sends the same songs{ending}. Approve this plan again to go on without it
{old} can't be looked at ({why}), so it isn't known whether it sends the same songs{ending}
```

Without the approval, the new folder refuses to send on every route, the mock included (`consent.required`):

```text
this plan took songs over from {old}, so it needs your approval first: `factory consent --run DIR --plan-sha256 SHA`; nothing was sent
```

With a song list that holds none of the plan's songs (`factory.mixed`):

```text
this run folder's plan holds no song of this song list; nothing was sent
```

An interleave with the new folder is refused as every folder that was planned outside it (`factory.mixed`, the text of MG-3690).

## Other refusals

`--unsent-from` with another command than `plan` (`cli.usage`): `--unsent-from belongs to factory plan`

The old folder is approved in the moment in which its songs are taken over (`consent.mismatch`): `another plan took songs of this folder over in this moment, so it is not approved; approve it again`

`{why}`, when the old approval can't be moved, is the reason of the system or one of these: `its copy {file} is not whole`, `it can't be removed now`, `too many are kept there already`.

## Refusal in the old folder

`factory.songs_taken_over`:

```text
songs {numbers} are in the plan {new} now, so this folder doesn't send them any more; nothing was sent{hint}
```

`factory.taken_over_unreadable`:

```text
{file} can't be read, so it isn't known which songs of this folder are in another plan; nothing was sent. Put back its copy, {copy}, under the name taken-over.json
```

`factory status` ends with this line, and `--json` has `taken_over` (a list of `run` and `songs`): `songs {numbers} are in the plan {new} now; this folder doesn't send them any more`, and for a taken song that was started here all the same `; song {number} was sent from this folder all the same; its answer is in {file}` or `; song {number} was started from this folder all the same, and it isn't known whether it was sent`. With a damaged note `--json` has `taken_over_unreadable: true`, and the line is the text of `factory.taken_over_unreadable` with `; nothing is sent from it` in place of `; nothing was sent`.

## The way on of MG-5375 (replaces its second and third sentence)

```text
Plan the unsent songs ({numbers}) in a new run folder with `factory plan --unsent-from` and approve that plan. From then on this folder doesn't send them any more. Only this run folder was looked at; songs that were sent from another one can't be seen here. If there are such songs, don't approve the new plan and don't run this folder again, because both would send them again.
```

With a note that can't be read, added:

```text
taken-over.json can't be read, so it isn't known which songs are in another plan. Put back its copy, taken-over.copy.json, under the name taken-over.json.
```

With taken songs, added:

```text
Songs {numbers} are in the plan {new} now.
```

The next step of the refused song: `nothing was sent now; approving this plan again does not help; plan the unsent songs with factory plan --unsent-from and approve that plan (the run's message lists them)`

## Next step of a song when the route doesn't say whether its program started

`it isn't known whether the song was sent; ...` in place of `nothing was sent; ...` (network mode, ended by the person, other failures).
