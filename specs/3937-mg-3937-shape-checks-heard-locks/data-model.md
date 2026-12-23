# Data model: MG-3937

No stored data changes. A region lock (tracks, bars, kinds) is read as before. What the shared check compares for its bars:

| Compared | Which locks | Since |
|---|---|---|
| notes, events, chords in the bars | by the kinds of the lock | before |
| controller values, bend and instrument in force when the bars begin | locks that protect controllers, on tracks that sound there | new here |
| tempo, metre and key in the bars | all | new here |
| the lock itself still stored | all | new here |
