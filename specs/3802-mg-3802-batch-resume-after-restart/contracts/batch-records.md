# Contract: batch records

## Store (workspace library)

- `add(record)`: writes a new file. Refusals: `ws.batch.read_only`, `ws.batch.exists`, `ws.batch.invalid`, `io.*`.
- `update(record)`: replaces the file of the same key. Refusals: `ws.batch.read_only`, `ws.batch.missing`,
  `ws.batch.invalid`, `io.*`.
- `load()`: the readable records in order of time and key, and the file names of the damaged ones. It writes nothing. A
  missing folder is an empty list.

## Sender

- `resume(record)`:
  - `submitted`: the batch is open again. Nothing is contacted and nothing is written.
  - `saved`: booked at its highest amounts, marked uncertain, saved. When that save fails the batch still counts.
  - other states: nothing.
  - a key or provider's name that is already known: nothing.
- `openWorst()` and every later check use the amounts of the record.
- No function of the sender sends a resumed record. `collect` and `cancel` work as for a batch of this session.

## Window

| Situation | Text of the batch note after opening |
|---|---|
| an open batch | "A batch is with the provider. Ask for its results; it is not sent again." |
| an uncertain batch | says how many, that it is not known whether the provider took them, and that they are not sent again |
| a damaged record | names the files; no offer is made while there is one |

When the results of a batch cannot be read, the text names `batches/<key>.json`.

The control for results is enabled only with an open batch.
