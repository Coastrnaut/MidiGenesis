# Data model: MG-1008

**SampleManifest** (`<LABEL>.manifest.json`, schema `mg.timing_sample/1`):
`schema`, `label`, `preset`, `configuration`, `jobs`, `host_id` (16 hex), `logical_processors`,
`compiler_cache_status` (string or null), `source_revision` (string or null), `source_dirty` (bool or null),
`competing` {`state`: `probed|unknown|declared`, `gate_lock`, `build_tokens`, `test_tokens`}, `comparable` (bool),
`not_comparable_reasons` (array of strings), `test_set` ({`count`, `sha256`} or null), `samples` (array), `note`.

**Sample**: `step`, `kind` (`configure|clean|warm|noop|edit|list|test|generation`), `seconds`, `exit_code`,
`stale` (bool or null; edit only), `outputs` (array of {`path`, `sha256`}; generation only).

Kinds: configure→configure, clean-build→clean, warm-rebuild→warm, noop-build→noop, touch-*/edit→edit,
ctest-list→list, ctest→test, generate-*→generation.
