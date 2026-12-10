# Data model: MG-1093

- Containment row: `path` (built from the case temp folder), `folder`, `rule` (Exact | Insensitive), `expected`
  (inside | outside) per platform (one value, or a Windows value and a POSIX value), `windowsOnly` (bool).
- Device-name row: `name`, `documentedExport` (bool), `documentedImport` (bool).
- Finding line: `FINDING <rule> <name-as-escaped-ASCII> <outcome>`; rule in {export, import, shared_rule, unicode_cut}.
- Case output: count lines (`rows=`, `skipped_rows=`, `findings=`, `names=`), `SKIPPED: <reason>` when link rows
  could not run, `reliability_check <case>: OK` only with no failure and no skip.
