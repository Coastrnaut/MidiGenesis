# Data model: RP-173

- **RequirementRow**: `feature` (MG-6NN), `spec` path, `id` (FR-xxx/SC-xxx), `line` in spec, `text` (first 160 chars), `class` (direct|indirect|none), `evidence` (path:line or null), `reason` (id+assert | header-covers | term+assert:<term> | id-no-assert | term:<term> | other-feature:<term> | none), `tier` (1-4).
- **FeatureSummary**: `feature`, `fr` {direct, indirect, none}, `sc` {direct, indirect, none}, `tests` (attributed test files).
- **ModuleRow**: `path`, `ref` (direct|include|none), `tier`, `reason`.
- **EntryPointRow**: `kind` (cli|mcp), `name`, `defined` (path:line), `tested` (path:line or null), `tier`.
- **Verification**: `feature`, `id`, `evidence`, `result` (confirmed|downgraded), `note` (hand-written in the report).
- Validation: per-feature sums equal the number of rows; every row has a class; direct/indirect rows have evidence.
