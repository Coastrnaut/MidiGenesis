# Data Model: MG-1219

- **Songs index row** (unchanged columns): `file,kind,experiment,arm,unit,seed,model,sha256,command`. CLI runs: `arm` = `<provider>-cli`, `file` starts with `<provider>-cli/`, `command` ends with ` --backend cli`. API rows unchanged.
- **aisong result `final` block** (additive): `song_sha256` (sha256 of the kept `.mid`), `plan_sha256` (sha256 of the kept `.mgl`); present only when `song_kept` is true.
