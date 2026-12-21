# Contract: `studio export --format wav`

```text
midigenesis_ws studio export --project DIR --format wav --out DIR [--branch NAME | --revision ID] [--overwrite] [--dry-run]
```

Writes `song.wav` (16 bit, stereo, 44,100 Hz) and `song.wav.manifest.json`.

| Case | Answer |
|---|---|
| done | exit 0; `outcome` exported, `format` wav, `revision.id`, `files`, `manifest`, `render` |
| `--revision` malformed | `studio.usage.revision` |
| `--revision` unknown | the workspace's error for an unknown version, as for the other formats |
| `song.wav` or the manifest exists | `studio.output.exists`; unchanged unless `--overwrite` |
| `--exclude-muted`, `--song-marks`, `--export-report`, `--licence`, `--ai-provenance`, `--chord-symbols`, production options | their existing usage errors |
| the renderer refuses (too long) | `studio.export.wav` with the renderer's code and reason |

`render`, in the result and in the manifest:

```json
{"instrument_set": "midigenesis-osc-v1", "sample_rate": 44100, "seconds": 12.5, "peak_dbfs": -3.1, "clipped_samples": 0}
```

A silent song has `peak_dbfs` null. The other formats' results and manifests do not have `render`.
