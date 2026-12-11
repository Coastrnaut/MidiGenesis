# Contract: `mg_repo_check daw-support`

- `--generate --summaries <dir>`: prints the support table (Markdown) to stdout.
- `--check --summaries <dir> --guide <file> --pack-list <file> [--pack-text <file>]`: the claim rule runs on the guide
  and, when given, on a `daw_import_checklist.md` written by an export of the test fixture; findings `table-drift`, `unsupported-claim
  <file>:<line>`, `stale-version`, `summary-hash`, `pack-list-drift`; exit 0 none, 1 findings, 2 unreadable input.
- Guide region: lines between `<!-- mg:daw-table begin -->` and `<!-- mg:daw-table end -->` equal `--generate`.
- No summary for a host: row `not run`.
