# Contract: MG-2664 album, export, analyze and metrics checks

Commands read (unchanged): `studio analyze --all`, `studio export --format F --out DIR`, `studio album create|add-track|order|check|export`, `midigenesis_ws info`.

| Ask | Observable | Expected |
|-----|------------|----------|
| AC-1 | `cli.r6_studio_analyze` (MG-691) | passes (count == registry size) |
| AC-2 | ids of `analyze --all` | equal, in order, to catalogue ids |
| AC-3 | `--format mp3|flac|ogg|aiff` | exit 2, `studio.usage.params` (message naming `params/format`), empty out folder |
| AC-3 | `--format wav` | `render` record in result and manifest; `song.wav` exists |
| AC-3 | `--format package` | `preview.wav` present; no SoundFont record file |
| AC-4 | `album check` `order.key_flow` | 4 (t1,t2,t3), 2 (t2,t1,t3) |
| AC-4 | `order.tracks[]` | positions 1..3, energies 0..1, same per track in both orders |
| AC-5 | info + album token | unchanged after 7 export formats and album export |
| planted | dropped id, key_flow + 1, changed token | each rejected |
