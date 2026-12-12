# Example projects

What this is: example batch configuration files for `midigenesis batch`.
How to run it: run `midigenesis batch <file>.json` with one of the files below; each item becomes one production
bundle.

Batch configs for `midigenesis batch`. Each item becomes one production bundle (MIDI, per-track MIDI,
variations, MusicXML, JSON reports, `generation_settings.json`). Batch skips the WAV preview.

| File | Items |
|---|---|
| [electronic_set.json](electronic_set.json) | full-length progressive trance (seed 2026), a short techno form, a synthwave sketch |
| [acoustic_sketches.json](acoustic_sketches.json) | jazz AABA, classical ABA (preset form), short piano solo |
| [seed_sweep.json](seed_sweep.json) | the same ambient form with seeds 1-3, plus cinematic and experimental |

```powershell
$env:PATH = "$PWD\build\windows-msvc\Release;$env:PATH"    # once per window, from the repository folder
midigenesis batch examples\electronic_set.json    --dir "$env:TEMP\mg-examples"   # batch done=3 failed=0
midigenesis batch examples\acoustic_sketches.json --dir "$env:TEMP\mg-examples"   # batch done=3 failed=0
midigenesis batch examples\seed_sweep.json        --dir "$env:TEMP\mg-examples"   # batch done=5 failed=0
midigenesis reproduce "$env:TEMP\mg-examples\Jazz AABA\generation_settings.json"  # identical: identical canonical MIDI
```

All four commands exited 0 on the reference host (0.1.0 Release).

## Format

```json
{
  "schema": "midigenesis.batch",
  "items": [
    {"name": "Jazz AABA", "preset": "jazz", "seed": 11, "form": "a1:8,a2:8,b:8,a3:8"}
  ]
}
```

| Field | Default | Meaning |
|---|---|---|
| `schema` | required | must be `midigenesis.batch`, otherwise the command exits 4 |
| `name` | `untitled` | title, and the bundle folder name. Characters like `/ \ : * ?` become `_`, so a name cannot escape `--dir` |
| `preset` | `progressive_trance` | a genre profile id (`midigenesis presets` lists them; see the [engines guide](../docs/guides/engines.md#genre-presets-and-profiles)) |
| `seed` | `1` | deterministic seed |
| `form` | preset form | `label:bars,...` |

Batch reads only these fields. Tempo and key come from the preset. For other settings, use
`midigenesis generate` (see the [tutorial](../docs/guides/quickstart.md)). If any item fails, the command
exits 6 and prints `batch done=N failed=M`. The same format is used by the CTest fixture
[tests/fixtures/cli_batch.json](../tests/fixtures/cli_batch.json).
