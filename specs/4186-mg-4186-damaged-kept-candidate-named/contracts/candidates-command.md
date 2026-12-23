# Contract: `midigenesis_ws candidates DIR [--branch B] [--json]`

Text:
```
kept candidate 1: <id12>  open  tool  generator.apply
kept candidate 3: <id12>  open  tool  generator.apply
damaged: kept candidate 2: candidate.record: the saved record is not a readable candidate
2 kept candidate(s), 1 cannot be read (they stay stored and cannot be applied); nothing was changed
```
JSON: `{"branch": B, "candidates": [{"number","id","state","source","tool"}], "damaged": [{"number","id","code","reason"}]}`
Order: readable lines first, then damaged lines in number order (as the tab).
Exit: 0 when read; the shared open-failure exits (ws.cli.*) otherwise. Opens read-only; never writes.

# Contract: Kept candidates tab
- Rows: readable rows as before, then one row per damaged record: cells `kept candidate N`, `-`, `-`, `code`, `damaged`.
- Selecting a damaged row disables Apply, Confirm and Discard; the status names number, code and words.
- Status: `%n candidate(s) kept.` plus ` %n kept candidate(s) cannot be read; they stay stored and cannot be applied.` when any is damaged.
