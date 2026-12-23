# Contract: change report (test tool output)

`metric_tool localize-change <before.mgl|json> <after> <metric-id>` prints one JSON object:

```json
{"metric":"<id>","threshold":0.15,"changedBars":[5],
 "bars":[{"bar":5,"added":0,"removed":0,"modified":1,"before":0.1,"after":0.6,"change":0.5,"noteIds":[...]}],
 "ranked":[5],"regions":[{"startBar":5,"endBar":6,"maxAbsChange":0.5}],
 "findings":[{"kind":"bar","index":2,"status":"stable"}]}
```

Motif search with `includeLimits`: the existing report plus
`"limits":{"voiceRankLimit":8,"onsetToleranceTicks":N,"limitReached":false,"skippedRanks":[{"trackIndex":0,"skipped":0}]}`.
No schema literal is added; the default report is unchanged.
