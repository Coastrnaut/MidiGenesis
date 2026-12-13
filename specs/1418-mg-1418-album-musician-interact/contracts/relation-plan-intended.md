# Contract: `intended` in the album relation plan (`mg.album.relations/1`)

A pair may carry `"intended": true`. Absent means false. Any other JSON type is refused with
`ws.album.relations.schema` ("<pair>: 'intended' must be true or false"). The writer emits the key only when true, so
plans without the mark keep their bytes.

```json
{
  "schema": "mg.album.relations/1",
  "pairs": [
    {"intended": true, "key": "free", "seams": {}, "tempo": {"relation": "free"}},
    {"key": "same", "seams": {}, "tempo": {"relation": "free"}}
  ]
}
```

The relations report (analysis lane, requested) shows it per seam as `"intended": true|false` with the note that the
mark describes the plan, not the connection quality.
