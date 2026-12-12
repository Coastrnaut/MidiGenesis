# Contract: seed sensitivity

`midigenesis catalog <id>`: new line `seed_sensitive=true|false|unknown` right after `seed_policy=` (and
`seed_policy_reason=` when present). Other lines unchanged.

report.json: `"seedSensitivity": {"<strategy>": true|false|"unknown", ...}` (sorted by id).
report.md, after the Batch table: `Seed-insensitive strategies (seeds 1 and 2 give the same notes with default
parameters): `a`, `b`` or `... parameters): none`.

`lab_tool seed-sensitive`: prints one line per checked strategy and `lab seed-sensitive: ok` (exit 0), or the defect
and exit 1.
