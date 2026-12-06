# Contract: album motif map

Core: `mg::analysis::albumMotifMap(songs, motifs, options)` -> `mg.album.motif_map/1` (see data-model.md). Errors:
`development.bad_motif` is never raised for a short motif (reported `not_searchable` instead).

CLI:

```
midigenesis_ws studio album motif-map --project DIR [--album TOKEN] --json
```

- Envelope `mg.studio.cli/1`, side effect `read`, persistent project only.
- Outcomes (exit 0): `mapped`, `no_motifs` (the bible declares none).
- Errors: `ws.album.none` (7), `ws.album.token` (2), `ws.album.bible` (5).
- Byte-identical on rerun; offline; no paths in the output.
