# Contract: album links (MG-1417)

## Library (mg_core, namespace mg::album)

```text
Result<AlbumLinks> albumLinks(const Album& a, const std::vector<const Composition*>& scores);
Json albumLinksToJson(const AlbumLinks& l);
```

`scores` is parallel to `a.tracks`; `nullptr` means no song version. Errors: `ws.album.metrics` (sizes),
`ws.album.bible` (a declared motif that does not resolve).

## JSON (`links` section)

```json
{
  "status": "measured",
  "reason": "",
  "figure_notes": 6,
  "declared": 1,
  "undeclared": 2,
  "pairs": [["t1", "t2"]],
  "figures": [{"intervals": [2, 2, -4, 5, -1], "tracks": ["t1", "t2"]}],
  "not_measured": [],
  "note": "shared figures are measured, not judged; a link may be intended"
}
```

Keys are serialized sorted (the project `Json` object is an ordered map); counts are integers. `status` is `measured` or `not_applicable`.

## studio album check (requested from the CLI lane)

The command adds the `links` section above beside `palette` and `order`. `outcome`, `palette` and `order` are
unchanged. The output schema lists `links` as an optional object.
