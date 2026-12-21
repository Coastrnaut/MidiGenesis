# Data model: MG-2663

## Semantic finding (MG-745) gains

| Field | Type | Rule |
|---|---|---|
| text | string | One sentence: "<Problem> between <A> and <B> at bar <n>, beat <b>." or "Chord fit of <A> falls by <p>% at bar <n>, beat <b>." Parts joined with ", " and " and "; an unnamed part is "track <id>"; beat printed with at most two decimals. |

## Expected heads (test constants)

| Verb | envelope hash | score hash |
|---|---|---|
| promote, merge, restore | pinned 64-hex | pinned 64-hex |
