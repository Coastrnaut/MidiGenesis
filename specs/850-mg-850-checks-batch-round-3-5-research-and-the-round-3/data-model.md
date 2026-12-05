# Data model: MG-850 (R6-274)

- **Register (legacy shape)**: dict of header keys (schema_version, access_date, description), `sources` (list of
  source dicts with `id` "S###", `informs` list of "MG-###", Round 3 fields, `verification_level`), `feature_map`
  (dict MG id -> {sources, rationale}), `excluded` (list). Built from register/header.json, sources/*.json,
  feature-map/*.json, excluded.json, ordered by the first number in the relative path.
- **Planted case**: name, mutated note text and/or register value (research) or temp tree (guides), expected rule or
  class; plant mode writes it as root/<case>/.
- **Defect line**: `ERROR <...>` (research checks) or `<CLASS> <file>:<line> <detail>` (guides); summary line per
  check as before.
- **Parity record**: per check {check, tests, replaces, cases[{case, old{exit, defects, defects_digest},
  new{...}}]}; digest = first 16 hex of sha256 of the sorted defect lines joined by LF.
