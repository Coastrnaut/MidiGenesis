# Contract: plan card tempo and metre lines (MG-3776)

Setting line (unchanged prefix "Key ..., tempo X BPM"):
- reset: ` returning to the song tempo of <bpm> BPM at bar <n> (tempo reset)`
- override: ` changing to <bpm> BPM at bar <n> (tempo override)`
- unchanged: ` staying at <bpm> BPM at bar <n>`

Metre conflict line, one per conflict, after the section lines:
`Metre conflict in section <S> (bars a-b): track <T> plays theme <M>, written in <n>/<d>, in <n2>/<d2> bars; generation will fit each written bar into one bar of the section.`

`PlanCard::tempoChanges` and `PlanCard::metreConflicts` hold the same facts as data.
