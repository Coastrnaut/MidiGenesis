# Contract: `studio album timbre` (MG-2667)

```
midigenesis_ws studio album timbre --project P [--album TOKEN] --json
```

- Side effect `read`; offline; deterministic.
- `result` = `{album, timbre: AlbumTimbre (data-model.md), note}`; outcome `measured` | `not_measured` |
  `not_applicable` equal to `timbre.status`.
- Refusals: no album `ws.album.none` exit 7; unknown token `ws.album.token*` exit 2; the Qt-free host refuses album
  commands.
- Never changes `album check` or any stored album.
