# Contract: `studio theory fixtures generate`

```
studio theory fixtures generate --split dev|test --out DIR [--definitions FILE] [--overwrite] [--dry-run] [--json]
```

Parameters (closed schema): `split` (enum dev, test; required), `out` (string, required), `definitions` (string,
optional; default the frozen version 1 sha256), `overwrite` (boolean); MG-925 adds `version` (1 | 2) and `root`.
Needs no song (`songOptional`); catalog side effect `read` (the song and workspace are never changed; files are written
outside any project only, as the validity metamorphic commands do); base revision none.

Result (`mg.studio.theory_fixtures_generate/1`, inside the mg.studio.cli/1 envelope):

```json
{"schema": "mg.studio.theory_fixtures_generate/1", "version": 1, "split": "dev",
 "definitions_sha256": "<hex>", "files": 1605, "groups": {"rule/vl.range/pos": {"files": 48, "sha256": "<hex>"}},
 "set_sha256": "<hex: dev paths prefixed dev/, as the manifest>", "output": {"written": true, "files": 1605}, "outcome": "generated"}
```

Exit codes: 0 ok; 1 internal (`studio.internal`: search exhausted, worked example disagrees; nothing written); 2 usage (`studio.usage.params`); 3 io (`studio.io.output` missing out folder, `studio.io.definitions`); 7 refused
(`studio.output.exists`: DIR/<split> non-empty without --overwrite; `studio.output.inside_project`).

No clock, host or absolute path in the result; equal inputs give equal bytes. Files: `DIR/<split>/<relative path>`,
bytes as validity.py `theory generate`.
