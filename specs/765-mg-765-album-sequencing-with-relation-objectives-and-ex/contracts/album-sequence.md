# Contract: album sequencing (MG-765)

## Library (mg_core analysis, Qt-free)

`albumSequence(tracks, plan, profileScorer*, options) -> Result<SeqReport>`; `albumSequenceJson(report)`. Errors: those
of the MG-759 measurements; no new codes.

## Report (`mg.album.sequence/1`)

```json
{"schema": "mg.album.sequence/1", "method": "exhaustive", "orders": 720, "profile": "none", "plan_source": "album",
 "chosen": {"order": ["t3", "t1"], "violations": {"total": 0, "relation": 0, "seam": 0, "profile": 0},
            "seam_distance": 0.0, "percentile": 99.9},
 "current": {"order": ["t1", "t3"], "violations": {"total": 2, "relation": 1, "seam": 1, "profile": 0},
             "seam_distance": 0.5, "percentile": 40.0},
 "distribution": {"0": 1, "1": 10},
 "curves": [{"position": 1, "track": "t3", "energy": 0.4, "tempo": 120.0, "density": 6.5, "register": 64.2}],
 "not_measured": [], "statement": "Positions among the album's own orders, not a judgement of the music."}
```

## CLI

`midigenesis_ws studio album sequence --project P [--order-profile ID|none] [--album TOKEN] [--seed N] --json`:
outcomes `sequenced`, `nothing_to_order` (exit 0); `ws.album.none` 7; `ws.album.token` 2; `ws.album.order_profile` and
other `ws.album.*` 5; refused by the Qt-free host. Side effect `read`.
