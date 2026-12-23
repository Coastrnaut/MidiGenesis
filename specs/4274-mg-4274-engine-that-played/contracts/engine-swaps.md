# Contract: `engine_swaps`

The field is in an answer or record only when at least one part was written by another engine, or left silent.

```json
"engine_swaps": [
  {"track": "BASS", "section": "A", "from_bar": 1, "to_bar": 4,
   "asked": "bass_walking", "played": "tresillo_bass", "silent": false,
   "code": "gen.bad_range", "reason": "bass range must span at least an octave",
   "message": "BASS in section A (bars 1-4): bass_walking could not write it ([gen.bad_range] bass range must span at least an octave), so tresillo_bass played"}
]
```

- When nobody could write the section: `"silent": true`, no field `played`, and the message ends with "so it is silent".
- `from_bar` and `to_bar` are absent when they are not known.
- Tools give at most 200 entries. When there are more, `engine_swaps_total` gives their number. Commands and records give all.
- When the versions of one evolve.search have more than 200 entries together, each gene gives the first entry of each engine that played,
  and `engine_swaps_total` for the gene. `stored[]` is not shortened in this way.

| Place | Where the field is |
| --- | --- |
| workspace.open_project, workspace.create_song, workspace.revise_song, workspace.commit_song | top of the answer |
| candidate.create, edit.preview, edit.apply, generator.apply, rhythm.apply, mgl.compile_candidate | top of the answer |
| evolve.search | in each gene of a version whose edit was carried out (`individuals[].genome[]`) and in each kept version (`stored[]`) |
| `studio auto run --arm best-of-n` | in each entry of `candidates`, in the same entry of the run log, and at the top of the result for the winner; `studio auto status` repeats the winner's |
| campaign | `jobs/<id>/result.json`; staged campaign: `jobs/<id>/evolve.json` |
| offline benchmark | in the cell: the song as first composed, before the refinement of A3 |
| `studio lab arm` | top of the result |

`strategy` in the answers of generator.apply, rhythm.apply and evolve.search stays the asked engine; it repeats the call.

## For later callers (MG-4278, MG-4262)

`gen::addEngineSwaps(answer, mgl::engineSwaps(compiled))` after a compile, `gen::addEngineSwaps(answer, receipt.engineSwaps)` after an edit,
`gen::addEngineSwaps(answer, gen::engineSwaps(report))` after the song generator. `gen::engineSwapText(swap)` gives the sentence for a message.
