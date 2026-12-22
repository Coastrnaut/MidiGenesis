# Contract: `studio metrics --detail` and the screen overlap block

```
midigenesis studio metrics --input SONG --detail [--smf-roundtrip] --json
```

- Adds `detail` (data-model.md SongDetail) to the existing output. The other keys are unchanged.
- `--detail --seeds ...` exits 2 with `studio.usage.detail`.
- Screen output (`studio screen`, `originality_screen.json`): `max_overlap` is a number with references and null without;
  `overlap {status, reason, eligible_sources}` is always present.
