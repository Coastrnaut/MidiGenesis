# Contract: album near-duplicate guard (MG-746)

## Library (mg_core analysis, Qt-free)

`albumDuplicates(songs, bibleMotifs, options) -> Result<AlbumDupReport>`; `albumDuplicatesJson(report)`;
`maskMotifOccurrences(song, occurrences, masked*)`; `albumDupThresholds()`. Errors: those of the motif map
(`development.bad_motif`) and representations (`simrepr.*`); no new codes.

## Report JSON (`mg.album.duplicates/1`)

```json
{"schema": "mg.album.duplicates/1", "verdict": "flagged|clear|too_few_songs",
 "detector": {"library": "shared detector library", "representations_version": "mg-743/1",
              "guard_version": "mg-746/1", "voices": "all", "mask": "mg.album.motif_map/1 whole uses"},
 "thresholds": [{"representation": "interval", "n": 6, "unit": "steps", "whole": 0.0, "span": 0.0,
                 "status": "provisional"}, {"representation": "onset", "span": null, "span_note": "..."}],
 "min_span_set": 8,
 "motifs": [{"name": "HOOK", "status": "searched|not_searchable", "reason": "..."}],
 "masked": [{"song": "t1", "motif": "HOOK", "track": "lead", "voice": "top1", "bar": 5, "bar_last": 6, "notes": 5}],
 "not_measured": ["t3"],
 "pairs": [{"a": "t1", "b": "t2", "verdict": "flagged",
            "whole": [{"representation": "interval", "n": 6, "known": true, "size_a": 0, "size_b": 0, "shared": 0,
                       "resemblance": 0.0, "containment_a_in_b": 0.0, "containment_b_in_a": 0.0}],
            "spans_compared": 0, "spans_too_small": 0,
            "flags": [{"kind": "span", "representation": "interval", "n": 6, "threshold": 0.0, "value": 0.0,
                       "direction": "a_in_b", "span_a": {"track": "LEAD", "label": "verse", "bar": 9, "bar_last": 16},
                       "span_b": {"track": "copy", "label": "chorus", "bar": 17, "bar_last": 24}}],
            "reference": {"detector": "near_literal_ngram", "version": "mg-085/1", "threshold": 0.35,
                          "a_vs_b": {"outcome": "clear", "max_overlap": 0.0},
                          "b_vs_a": {"outcome": "clear", "max_overlap": 0.0}}}],
 "statement": "A similarity measurement over the shared detector library, with declared bible-motif uses masked. Not a judgement of originality, copyright or merit."}
```

## Provisional thresholds (version mg-746/1)

| representation | whole | span | measured max on unplanted main-01..04 pairs except (main-02, main-03) (whole / span) |
|---|---|---|---|
| interval | 0.55 | 0.75 | 0.075581 / 0.545455 |
| contour | 0.55 | 0.55 | 0.116279 / 0.125 |
| onset | 0.65 | none (`span_note`) | 0.324324 / 1.0 (BASS, KEYS accompaniment rhythms) |

Rule: the 0.05-grid value nearest the midpoint between the unplanted maximum and the planted value (span: the four
planted copies, all 1.0 on their representation; whole: 1.0, a song twice). Planted re-rhythmed copy on onset: 0.789474,
below the unplanted onset maximum, so onset spans raise no flag. Pair (main-02, main-03) is a pre-existing near-copy
(interval and contour 1.0 on LEAD verse spans, 14 of 14 elements) and is flagged as found.

## CLI

`midigenesis_ws studio album duplicates --project P [--album TOKEN] --json`: outcomes `flagged`, `clear`,
`too_few_songs` (exit 0); `ws.album.none` exit 7; `ws.album.token` exit 2; other `ws.album.*` (bible) exit 5; refused
by the Qt-free host (no persistent store). `result` = `{outcome, album, order, report, note}`. Side effect `read`.
