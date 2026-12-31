# Contract: `studio metrics batch ... --coverage FILE`

- Writes the report of data-model.md before the table; the table is unchanged. When the table can't be written, a new report is taken
  back; a report that replaced an older one stays, and its `table_sha256` then differs from the table beside it.
- One file for the table and the report: refused, exit 2, nothing written.
- Summary gains `coverage` (written path, as `out`) and `coverage_schema` only with the option.
- Existing FILE without `--overwrite`: refused before scoring, `studio.output.exists`, exit 7, nothing written.
- Read-only on songs; offline; no provider.
