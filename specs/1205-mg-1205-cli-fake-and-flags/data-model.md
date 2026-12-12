# Data model: MG-1205

- **CliFlagClass**: `required` | `optional` | `forbidden`.
- **CliFlag**: `name` (e.g. `--model`; `-p` is checked as `--print` or `-p,`), `cls`, `purpose`.
- **CliFlagRow**: `flag`, `cls`, `present` (bool), `purpose`.
- **CliFlagReport**: `rows` (table order), `missingRequired` (names), `ok` (= missingRequired empty), `mock` (bool),
  `versionText` (string, may be empty); `mayPass(flag)` = present and not forbidden.
- **FakeRecord** (JSON file): `schema` = `mg.fake_claude.record/1`, `args` (array of strings), `cwd`, `env` (object
  name -> value, credential-named values `[redacted]`), `stdin_bytes` (integer), `mode`, `fixture`.
