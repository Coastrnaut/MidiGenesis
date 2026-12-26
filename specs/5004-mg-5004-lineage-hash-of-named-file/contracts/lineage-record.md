# Contract: `mg_evidence lineage write BUNDLE --tables LIST [--out DIR]`

- For each file named by a table or number there is one entry with that file's path and hash (see data-model.md).
- A list that names only `result.json` files gives the same bytes as before.
- `lineage check` on the same bundle gives `lineage_ok`. If a file's hash differs it gives `lineage_broken` with `hash: <entry name> r6:sha256`.
- Refusals are unchanged: a file that is not in the bundle, or an id that is missing or repeated, is exit 5 `evidence.validation.tables`; nothing is written.
