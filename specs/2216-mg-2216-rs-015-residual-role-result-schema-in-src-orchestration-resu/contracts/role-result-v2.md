# Contract: mg.role.result/2 (MG-2216)

- Object fields: `schema` (const "mg.role.result/2"), `summary`, `findings`, `patch` (exactly as /1), optional `claims`.
- `claims`: array of closed objects `{text: string, evidence: string, bar?: integer, track?: string}`; `text` and `evidence` required.
- Issue codes: `ingest.schema` (shape), `ingest.oversized` at `/claims` (> 64), `ingest.claim` at `/claims/<i>/text|evidence|bar|track`.
- `mg.role.result/1`: unchanged bytes; `claims` there is an unknown field (`ingest.schema`).
- Result hash: `notePatchHash(patch)`, claims excluded.
