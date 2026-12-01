# Data model: MG-394

| Entity | Fields | Rules |
|---|---|---|
| Brief | prompt (<= 4000 chars), genre? (preset id), tempo? (40..200), seconds? (60..1200), key? (tonic 0..11, scale), seed | empty prompt and no setting refused; explicit settings override the prompt |
| First-song flow | state, job id, detail | transitions: Empty<->Ready (brief), Ready/Created/Listened/Failed/Cancelled -> Creating (start), Creating -> Created/Failed/Cancelled (own job only), Created -> Listened |
| Next action | id, label, primary | describe/create/cancel/listen/edit/retry; exactly one per state |

Nothing here is persisted; the created song is committed by the document.
