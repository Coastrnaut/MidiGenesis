# Data model: MG-342 Manual edit autosave

No persisted schema change. In-memory state of `EditAutosave`:

| Field | Meaning | Rules |
|---|---|---|
| pending | working composition not yet stored | set by `completed`; cleared by a successful commit, noop or refusal; kept on storage failure |
| labels | labels of the pending edits | joined with "; ", bounded to 2000 bytes (service limit) with " (+N more)" |
| firstMs, lastMs | time of the first/last pending completed edit | deadline = min(lastMs + debounce, firstMs + maxDelay) |
| preview | transient composition | never stored; replaced by `beginPreview`; cleared by `cancelPreview`/`completed` |
| failure | sticky storage error (in SaveTracker) | cleared only by a later successful commit |

## Save badge model

| SaveTracker state | Badge state | Text |
|---|---|---|
| clean | clean | "No changes" |
| pending | pending | "Unsaved changes" |
| saving | saving | "Saving..." |
| saved | saved | "Saved (version N)" - N = sequence of the committed token, which equals the stored head |
| failed | failed | "Save failed: <message>" + retry offered (also while a retry is saving) |

## State transitions

```text
idle --completed--> pending --deadline/flush--> saving --ok--> saved (token = head)
                                      saving --noop/refusal--> previous state (discardPending)
                                      saving --storage error--> failed (pending kept) --retry/completed--> saving
preview: begin/update/cancel never change the tracker; completed(preview result) = completed edit
```
