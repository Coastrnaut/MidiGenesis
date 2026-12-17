# Data model: DAW sandbox and writer receipt

- **Run folder**: `<sandbox root>/<YYYYMMDD-HHMMSS EST>-<first 8 hex of the first input's sha256>/` holding `inputs/`,
  `config/reaper.ini` (scratch), `out/` (host reports), `receipt.json`. Created new; an existing folder is refused.
- **Receipt** `mg.daw.sandbox-receipt/1`: `host {version, exe_sha256}`, `script_sha256`, `inputs [{name, sha256}]`,
  `outputs [{name, sha256, role}]` with role `host` | `writer`, `time_est` (YYYY-MM-DD HH:MM:SS EST), `status`
  `ok` | `timeout` | `error`. Names are relative to the run folder.
- **Validation**: every field present (`receipt incomplete <field>`); every named file's sha256 equals the receipt
  (`hash mismatch <name>`); a `host` output must be a JSON report holding `reaper_version` and an `input_sha256` equal to
  one input (`writer output under host role <name>`); host version equals the reports' version.
- **Fixture** F01-F12: id, defining property (RP-218 protocol table), sha256 of the written file.
