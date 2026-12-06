# Data model: MG-727

## manifest.json (tests/r6/mgl/versions/)

```text
{ "schema": "mg.mgl.versions/1",
  "major": 1, "schema_revision": 3, "grammar_revision": 1,
  "entries": [ Entry ... ], "grammar": [ GrammarRecord ... ] }
```

Entry: `id` (unique, [a-z0-9-]+), `revision` ("1" | "2" | "3" | "current" | "legacy" | "future"),
`origin` {`kind`: "git" | "example" | "synthetic", `commit` (git, example), `path` (git, example)},
`file` (docs/<id>.mgl|.json), `file_sha256`, `form` ("text" | "json"), `seed` (1), `expect`:
- `outcome`: "accepted" | "migrated" | "refused"
- `from_version` (migrated: detected version), `migrations` (migrated: step names, non-empty),
  `notes` (migrated: {code: count} of mgl.migrate.* notes)
- `errors` (refused: sorted unique error codes, non-empty; accepted/migrated: [])
- `smf_sha256` (accepted/migrated)

Rules: revision "current" documents must exist when `schema_revision` equals kMglSchemaRevision; every revision 1..
schema_revision has at least one entry; `major` equals kMglVersion.

## GrammarRecord

`revision`, `snapshot` (grammar/mgl-1.r<N>.grammar.json), `snapshot_sha256`, `commit`, `classification`
("initial" for the first, else "additive" | "breaking" against the previous record), `language` ("MGL 1").

## Classified change

`class` (additive | breaking | editorial), `where` (e.g. production voicing), `what` (text).
