# Data model: MG-356 Persistence end-to-end

## Persistence fingerprint (canonical JSON, sorted keys)

`heads` {branch: revision id}, `mainRevision`, `mainToken`, `undoDepth`, `redoDepth`, `sessions` [{id, status, brief}],
`tasks` [{id, status}], `attempts` [{id, state}], `proposals` [{id, status}], `decisions` (count), `candidates`
[record hash].

## Stage matrix (cumulative)

| Stage | sessions | tasks | attempts (state) | proposals | candidates | undo depth | requests |
|---|---|---|---|---|---|---|---|
| brief | 1 | 0 | 0 | 0 | 0 | 1 | 0 |
| intent | 1 | 1 | 1 (intent) | 0 | 0 | 1 | 0 |
| dispatched | 1 | 1 | 1 (dispatched) | 0 | 0 | 1 | 1 |
| receipt | 1 | 1 | 1 (completed) | 1 | 0 | 1 | 1 |
| candidate | 1 | 1 | 1 (completed) | 1 | 1 | 1 | 1 |
| approved | 1 | 1 | 1 (completed) | 1 | 1 | 2 | 1 |
| undone | 1 | 1 | 1 (completed) | 1 | 1 | 1 (redo 1) | 1 |
| edited | 1 | 1 | 1 (completed) | 1 | 1 | 2 (redo 0) | 1 |
