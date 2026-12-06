# Data model: Plan edit and MGL apply commands (MG-686)

- **Plan file**: MGL text or MGL JSON, <= 1 MiB; reported as `file` (last path component) and `sha256` of its bytes.
- **Diagnostic**: `source` (parse | validation | lint), `code`, `severity` (error | warning | note), `line`, `column`
  (1-based, 0 unknown), `path` (JSON pointer, JSON input), `message`, `hint` (fix hint, may be empty).
- **Change report**: per track and per section counts of added / removed / modified / moved notes; counts of track,
  chord, section and lock changes; `plan_changed`; plain-text `summary`.
- **Applied version**: revision id, token, sequence, content hash (envelope), score hash, music hash (score without
  the plan mirror), plan state (attached after an apply), `versions` (1, or 2 when the plan declares locks).

State: plan state of the branch head goes none|detached|attached -> attached after `plan apply`; nothing changes on
refusal or dry run.
