# Contract: registry default and refusal (MG-1019)

`studio corpus taxonomy [--registry FILE]`: default `<root>/resources/mgl/diagnostics.json`. A malformed registry exits 5
with error code `studio.validation.corpus.registry` and the message forms of data-model.md.

`mg_core_tests r6_mgl_diag_registry_fresh ROOT [--write]`: reads/writes `resources/mgl/diagnostics.json`; fails on a
stale file or a stale `mgl.diagnostics` manifest digest; `--write` prints `sha256 <hex>`.
