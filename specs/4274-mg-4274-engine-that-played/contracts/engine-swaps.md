# Contract: `engine_swaps`

`engine_swap_count` says how many parts and sections were written by another engine, or left silent. It is there whenever the caller looked,
also as 0. When it is absent, nobody looked (a refused edit, a version that was not made, an older record), or the result is one of the
pinned ones below. The list `engine_swaps` is there only when there is at least one.

```json
"engine_swap_count": 1,
"engine_swaps": [
  {"track": "BASS", "section": "A", "from_bar": 1, "to_bar": 4,
   "asked": "bass_walking", "played": "tresillo_bass", "silent": false,
   "code": "gen.bad_range", "reason": "bass range must span at least an octave",
   "message": "BASS in section A (bars 1-4): bass_walking could not write it ([gen.bad_range] bass range must span at least an octave), so tresillo_bass played"}
]
```

- A locked part has no entry and is not counted, because its notes stayed.
- When nobody could write the section: `"silent": true`, no field `played`, and the message ends with "so it is silent".
- `from_bar` and `to_bar` are absent when they are not known.
- Tools give at most 200 entries; the number is never shortened. Commands and records give all.
- When the versions of one evolve.search have more than 200 entries together, each gene gives the first entry of each engine that played, and
  the full number for the gene. `stored[]` is not shortened in this way.

| Place | Where the two fields are | Number |
| --- | --- | --- |
| workspace.open_project, workspace.create_song, workspace.revise_song, workspace.commit_song | top of the answer | yes |
| candidate.create, edit.preview, edit.apply, generator.apply, rhythm.apply, mgl.compile_candidate | top of the answer | yes |
| song.compose_draft | top of the answer; for the version named by `proposal_branch` | yes |
| evolve.search | in each gene of a version whose edit was carried out (`individuals[].genome[]`) and in each kept version (`stored[]`) | yes |
| `studio auto run --arm best-of-n` | in each entry of `candidates` that was made, in the same entry of the run log, and at the top of the result for the winner; `studio auto status` repeats the winner's | yes |
| `studio auto run`, the other arms (MG-4262) | top of the result: the list only | no, E29 records it: absent list = none |
| campaign | `jobs/<id>/result.json`; staged campaign: `jobs/<id>/evolve.json` | no, pinned: absent list = none |
| offline benchmark | in the cell: the song as first composed, before the refinement of A3 | no, pinned: absent list = none |
| `studio lab arm` | top of the result | no, read by E57 and E63: absent list = none |

`strategy` in the answers of generator.apply, rhythm.apply and evolve.search stays the asked engine; it repeats the call.

## For later callers (MG-4278, MG-4262)

`gen::addEngineSwaps(answer, mgl::engineSwaps(compiled))` after a compile, `gen::addEngineSwaps(answer, receipt.engineSwaps)` after an edit,
`gen::addEngineSwaps(answer, gen::engineSwaps(report))` after the song generator. `gen::engineSwapText(swap)` gives the sentence for a message.
Call it only where swaps were looked for, because it writes 0 for an empty list. `gen::addEngineSwapList(record, swaps)` is for a pinned or frozen
result: the list alone, and nothing when it is empty.
