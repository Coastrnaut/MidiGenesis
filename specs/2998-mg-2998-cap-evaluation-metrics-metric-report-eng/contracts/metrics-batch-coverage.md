# Contract: `studio metrics batch ... --coverage FILE`

- Writes the report of data-model.md after the table; the table is unchanged.
- Summary gains `coverage` (written path, as `out`) and `coverage_schema` only with the option.
- Existing FILE without `--overwrite`: refused before scoring, `studio.output.exists`, exit 7, nothing written.
- Read-only on songs; offline; no provider.
