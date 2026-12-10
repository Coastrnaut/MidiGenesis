# Data model: MG-1077

- **RecoveryFacts**: `value` (optional text, e.g. "250"), `range` (optional, e.g. "40-200"), `name` (optional folder or
  file name, never a path).
- **RecoveryMessage**: `code`, `cause` (one sentence ending in "."), `action` (one sentence ending in "."), `focus`
  (brief_field | command | none), `generic` (true for unknown/internal codes).
- **FaultCase** (test record): `route` (compose_export | file_production | file_bundle | assistant), `fault`
  (missing_folder | existing_destination | write_failure | read_only_folder), `code`, `message`, `song_unchanged`,
  `listing_unchanged`, `staging_absent`, `attempts`, `outcome` (passed | failed | not_run), `reason`.
