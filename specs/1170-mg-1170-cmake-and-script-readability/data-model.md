# Data model: MG-1170

- **ExemptEntry** (`tests/governance/script_headers/exempt.txt`): `path<TAB>reason`, reason in {`frozen`,
  `registration`, `lane`, `record`}; `#` comments; a path that does not exist fails the check.
- **Finding**: `file: <rule>` with rules `missing-header`, `step-script-too-long (<n> lines)`,
  `gate-function-not-listed <name>`, `gate-listed-not-defined <name>`, `exempt-path-missing`; exempt files are printed
  as `exempt: <path> (<reason>)`.
- **WorkPacket**: id (WP1-WP10), files, change kind (A-F), equivalence test, state (`now` or `deferred: <rule>`).
