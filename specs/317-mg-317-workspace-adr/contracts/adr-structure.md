# Contract: workspace ADR checker

`python -I scripts/workspace_adr_check.py [--adr PATH] [--sources PATH]`

- Defaults: `docs/round3/adr/0001-workspace.md`, `docs/research/sources.json`.
- Offline, standard library only, never touches the network.
- Exit 0 and last line `workspace_adr_check: OK (<alternatives> alternatives x <criteria> criteria, <n> sources,
  <m> ownership rows)` when every rule in data-model.md holds.
- Exit 1 with one `ERROR <rule>: <detail>` line per violation and a final `FAIL: <k> violation(s)`.
- Exit 2 when a file cannot be read.

Required sections (level-2 headings, exact text): `Context`, `Sequencing divergence`, `Local availability`,
`Alternatives`, `Decision`, `Ownership of musical state`, `Commit path`, `Durability and backup`,
`Identity, hashing and authorization`, `Consequences`, `Sources`.

CTest:
- `governance.workspace_adr`: default arguments; PASS_REGULAR_EXPRESSION `workspace_adr_check: OK`.
- `governance.workspace_adr_negative`: `--adr tests/fixtures/workspace/adr_negative.md`; WILL_FAIL TRUE.
