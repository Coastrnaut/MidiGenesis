# Contract: who tells a swap (MG-4278)

The two fields and one entry of the list are those of
[MG-4274](../../4274-mg-4274-engine-that-played/contracts/engine-swaps.md). This page says where they are now, and what the window and the lines of text say.

## The window

Notice: one sentence for each of the first three swaps, each as in MG-4274, then the number of the others.

```text
BASS in section A (bars 1-4): bass_walking could not write it ([gen.bad_range] bass range must span at least an octave), so tresillo_bass played. And 2 more.
```

| Place | Where the notice is |
|---|---|
| plan editor, after Apply | end of the message |
| composer workbench, after loading a plan | end of the message; the diagnostics box holds all |
| composer workbench, comparing a proposal | one line `engine: ...` per swap in the comparison |
| plan editor, Preview fix | one line engine: ... per swap in the preview text |
| composer session | behind the status, for the plan the session started from, until another session starts |
| composer session, line of a proposal | behind the summary, for the notes that the proposal would write |

A session that is opened again from the song folder only to look at it shows the stored summaries without the notice: the session record in the song
folder has never held swaps. A session that is resumed plays its plan again, so the notice of that plan stands behind the status.

## Answers in JSON

| Command | Where | Number |
|---|---|---|
| `studio plan diff`, `studio plan apply` | top of the result | yes |
| `studio song create` | top of the result once the notes are made, also on later calls; each made entry of `attempts.list` | yes |
| `studio song status` | top of the result when the flow recorded it | yes |
| `studio analyze --seeds`, `studio metrics --seeds` | `engine_swaps_by_seed`: for each listed seed `seed` and the two fields, always; without `--seeds` nothing | yes, also 0 |
| `studio album add-track`, `midigenesis_ws album add-track` | see MG-4262 | - |
| `midigenesis_ws compose --json` | top, beside `title` | yes |
| `midigenesis mgl patch`, `mgl fill` | receipt | yes |
| `midigenesis mgl patch --dry-run` | none: a dry run makes no notes | - |
| `mgl fix-preview --json` | top, for the corrected plan when it can be played | yes |
| `mgl contrast --json`, `mgl effects --json` | top, for the measured plan | yes |
| `song.check_draft`, `song.propose_change` (tools of a role) | top of the answer when the draft is accepted | yes |
| the same under the statistics-only scope | the same, each entry only with track, section, from_bar, to_bar, asked, played, silent | yes |
| report of a running session (the one of the role coordinator, not the session record in the song folder) | in an entry of `proposals` | no: absent = none |
| `studio lab critique-loop` | top for the song before the loop; each entry of `iteration.rounds` | no: absent = none |
| `studio lab plant`, `detect`, `critic-ablation`, `qd` | top, for the song that was read | no: absent = none |
| `studio lab rank` | each entry of `pool.members` | no: absent = none |
| `studio lab seam-table` | the record of a seed | no: absent = none |
| `studio critique consistency`, `studio analyze seeds` | `engine_swaps_by_seed`, only seeds with a swap; its description says that a missing field means no swap | no: absent = none |
| studio analyze seeds-compare | engine_swaps_by_seed with spec and against, each only seeds with a swap; its description says that a missing field means no swap | no: absent = none |
| revision arm | each entry of `rounds`; the arm that writes a part again names only that part | no: absent = none |
| album arm with a shared bible | each entry of `songs` | no: absent = none |

An answer that refuses or that made no notes has neither field. A plan given with `--input` to any other `studio` command is told as before: one line
`input: ...` for each swap among the warnings.

## Lines of text

- `midigenesis batch`: `item '<name>': <sentence>` for each swap.
- `midigenesis reproduce`: `engine: <sentence>` for each swap, after the result.
- `midigenesis_ws compose`, `mgl contrast`, `mgl effects`, `mgl fix-preview`: `engine: <sentence>` for each swap.
- text of a staged register fix: the notice, behind the text of before.
- `midigenesis generate --strategy`: `track bass strategy=bass_walking played=tresillo_bass,silent notes=48`. `played=` is there only when another engine
  played in at least one section. It names each engine once, in the order of the sections, and the asked engine too when it played in some of them.
  `silent` stands last, when nobody could write one of the sections.

## The stored engine

`engine` of a track, `engine.<part>` and `engines.bars.<number>` are the asked engine. Descriptions say so and point to `engine_swaps`.
`engines` in the manifest of an exported package is the asked engine too; the public page says so.

## The table of callers

`tests/mgl/engine_callers.txt`, checked by `mgl.engine_callers`. A call is one of `compile`, `composeSong`, `loadPlan`, `compilePlan`, `applyTransaction`,
`runWithFallback`, `readLegacy`, `composeRouted`, `runBatchExport`, in a file under `src` or `tools`, outside comments and quoted texts. The definition
of such a function counts as one. `tools/repo_check` is left out: its `compile` makes search patterns.

Failures name the file: a call in a file that is not listed, another number of calls, a listed file that is gone, a file listed as
`tells` without a word of the shared list, `told by` a file that does not tell. The kinds are in [the data model](../data-model.md).
