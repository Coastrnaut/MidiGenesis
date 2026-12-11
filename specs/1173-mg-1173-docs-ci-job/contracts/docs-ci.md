# Contract: docs CI job and its checks

## Workflow `docs-ci.yml`
- Triggers: push and pull request touching `manual/**`, `specs/**`, `.autonomy/ledger.json`,
  `docs/lab/paper/ledger.json` or any path on the independence scan list; manual start.
- Job `docs` (required only for changes that touch `manual/**`): `check-lock` → confirm no C++ compiler → `build`
  (warnings are errors) → `rules` → `refs` → `inputs` → `independence` → `measure`; then each planted fixture of
  `manual/_env/fixtures/ci/` is run and must fail its own check.
- Job `link-audit` (never required): checks external links; its result never blocks.
- Never: build the product, run CTest, call a provider, read run trees or `out/`, write the ledgers, start product CI.

## New docs command steps (`python -I manual/_env/docs.py <step>`)
| Step | Fails when |
|---|---|
| `rules` | any MG-1171 metamodel finding |
| `refs` | any broken internal page, anchor or record id |
| `inputs` | a page includes a path outside `inputs.txt` or an always-refused path |
| `independence` | a scanned product file has a piece matching a rule of `independence-words.txt` that is not an allowed mention |
| `synth --records N` | never fails; writes a synthetic manual under `build/` |
| `measure` | never fails; writes the budget measures and verdict to the job summary |

Exit codes: 0 no findings; 1 findings; 2 bad option or unreadable file. Each finding line:
`<check>: <file>:<line or record id>: <plain message>`.
