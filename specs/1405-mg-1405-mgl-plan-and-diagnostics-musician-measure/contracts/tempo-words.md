# Contract: tempo words (new briefs)

| word kind | words | range | value |
|---|---|---|---|
| slow | slow, slowly, laid back, laid-back, largo, adagio | 60-80 BPM | preset low, clamped |
| fast | fast, quick, up-tempo, uptempo, allegro, presto | 130-160 BPM | preset high, clamped |
| upbeat | upbeat | 110-130 BPM | preset default, clamped |
| moderate | mid-tempo, midtempo, medium tempo, moderate, moderato, andante | none | preset default |

Note line: `prompt tempo: <bpm> BPM (tempo word "<word>": the <lo>-<hi> BPM range, preset <id> <min>-<max> BPM)`;
moderate words keep `the default of preset <id>, <min>-<max> BPM`. Later words are listed as before.
Lab arm: `tempo_words: "ranges"` (stamped on every new request) selects this; a missing field keeps MG-2603 (stored
and recorded requests); any other value is lab.usage.tempo_words. The P-text/P-hint manifest records `tempo_words`
only when present. `generate --prompt --project` stores project metadata `tempoWords: "ranges"`.
