# RP-186 engineering follow-up: references to moved docs pages

Research hand-off for the docs layout change on branch `research/doc-layout` (RP-186, owner decision 2026-12-05).
The branch moves every non-public markdown page from `docs/` to `docs/lab/reference/<path under docs/>`
(`docs/process/speckit.md` to `docs/lab/process/speckit.md`), merges 12 pages into new or kept public pages (full
originals kept in `docs/lab/reference/`), keeps full pre-trim copies of the 13 trimmed public pages (root files under
`docs/lab/reference/root/`) and fixes every relative markdown link. It edits no code, test, tool or CMake file: the
references below are for engineering. Line numbers are against the branch base `14bfa905a` (origin/main when the
branch was cut). Moved generated pages are byte-identical except `docs/lab/reference/cli/command-catalog.md`, whose
schema link was rewritten (see slot A, `src/cli/studio_catalog.cpp`).

Suggested order: merge the branch together with slot A and slot B (or right before them; until they land the checks
listed under "Check state" fail on main).

## Agreed product-string changes

- `src/export/production_midi.cpp:476`: "Procedure: see docs/production/daw-import-checklist.md" →
  "see docs/guides/professional.md#export". This changes the text of every exported `daw_import_checklist.md`
  (no golden pins it). The owner's full procedure is in `docs/lab/reference/production/daw-import-checklist.md`.
- `src/cli/adherence_cli.cpp:21`: help text names `docs/guides/cli.md#adherence` (never existed) →
  `docs/cli/README.md#adherence`.
- `src/generators/engine_limits.cpp:131`: error text → `docs/guides/engines.md#engine-limits`.
- `src/mcp/host_config.cpp:200`, `src/cli/studio_core.cpp:306`, `src/cli_ws/ws_cli.cpp:154`: help/messages →
  `docs/mcp/README.md`, `docs/cli/README.md#exit-codes`, `docs/cli/README.md`.
- `src/mcp/catalog.cpp:165`: generated tool-catalog text "see host-configuration.md" → "see README.md"; regenerate
  `docs/mcp/tool-catalog.md` (left byte-identical on this branch, so its link to host-configuration.md is the one
  remaining stale pointer in a public page until then).

## Check state on the branch (existing Release mg_repo_check, run read-only)

All 29 doc-related runs passed on the base. On the branch tip:

| Check | State | Why | Fix (slot) |
|---|---|---|---|
| docs-check (docs.check) | pass, 0 defects | kept pages keep counts, verified examples and links | add docs/cli, docs/architecture to kDocDirs; repoint kGenerated (A/B) |
| audit-fields, mgl-grammar-doc, accessibility-claims, no-python-tooling, model-ref-single-source, panel-reference, round4-journeys, songwriter-guide-ab, threat-model, ux-glossary, workspace-adr, research-register, source-register, active-scope | pass | not affected | none |
| claims_docs readme-status, loopback, engines (Python) | pass | README status markers, loopback phrases and engines determinism section kept | none |
| core.r6_exit_table_unified (run on docs/cli/README.md) | pass | exit and error tables copied verbatim | point CTest at docs/cli/README.md (B) |
| round3-guides MG-573 | pass | menus, keys, shots, links kept | none |
| round3-guides MG-574, MG-604 | fail (13 / 17 TRACE, 1 FLOW) | public pages no longer cite tests per workflow | read the lab copies of professional.md / quickstart.md or drop the citation rules for public pages (B) |
| round3-guides MG-572 | fail | workspace-format.md moved | docs/lab/reference/guides/workspace-format.md (B) |
| guide-facts ai-composer, privacy-security | fail (11 each) | Source facts, threat-model and related tables are lab-only | read docs/lab/reference/guides/<page>.md (B) |
| guide-facts developer-architecture | fail | page merged into docs/architecture/README.md | docs/lab/reference/guides/developer-architecture.md (B) |
| architecture | fail (23) | ADR folder moved | adrDir docs/lab/reference/architecture/adr (B) |
| guide-audit-facts | fail (5) | song-and-album and workspace-format moved; troubleshooting cites no test | kSongGuide/kWsFormat to lab; citation rule (B) |
| online-offer-docs | fail (1) | provider-operations.md moved | docs/lab/reference/guides/provider-operations.md (B) |
| owner-scripts | fail | daw-compatibility.md moved | kDawDoc to lab (B) |
| provider-privacy | fail | provider-privacy-notice.md moved | kNotice to lab (B) |
| release-docs | fail (2) | README no longer links workspace-format.md or developer-architecture.md | link list: docs/architecture/README.md, drop workspace-format (B) |
| song-album-guide, r6-288 guides.campaigns, catalog/metric/MGL drift and unit tests reading moved pages | fail when run | paths moved | slot A / B rows below |

## Check strings: where each now lives

| Check (string or rule) | Location now |
|---|---|
| release_docs RDM: "research preview", "on hold", links to packaging.md, release-readiness.md, quickstart, professional, ai-composer, privacy-security | README.md (Status, Documentation) |
| release_docs RDM: links to docs/guides/workspace-format.md, docs/guides/developer-architecture.md | not kept (pages left the public set); README links docs/architecture/README.md; full old README at docs/lab/reference/root/README.md |
| claims_docs RS3/RS5: `<!--status:round-->Round 6`, `<!--status:records-->869`, per-round breakdown | README.md `## Status` |
| claims_docs loopback: "no outbound connection", "a plain launch contacts nothing", "opening AI settings checks only this computer", "after you accept AI generation" | README.md intro |
| docs.check counts `<!--count:strategies/presets/mgl-constructs/metrics/mcp-tools-->` | README.md; engines.md (strategies, presets, metrics); quickstart.md (presets); mgl/README.md (mgl-constructs); mcp/README.md (mcp-tools) |
| docs.check mg-verify blocks | README.md (first song), quickstart.md part 2 (all tutorial blocks), engines.md, mgl/README.md (first block), samples/README.md, mcp/README.md; dropped blocks remain in the lab copies |
| claims_docs engines: `## Determinism, seeds and reproduction` | docs/guides/engines.md (verbatim, incl. its E01 and item pointers) |
| audit_fields: `## Recorded fields` tables | docs/guides/privacy-security.md (verbatim) |
| online_offer_docs privacy-security phrases (5) | docs/guides/privacy-security.md |
| online_offer_docs ai-composer phrases (3) | docs/guides/ai-composer.md |
| online_offer_docs provider-operations phrases (5) | docs/lab/reference/guides/provider-operations.md (unchanged text) |
| guide_facts ai-composer / privacy-security (Source facts, codes, headings, threat table) | docs/lab/reference/guides/ai-composer.md, docs/lab/reference/guides/privacy-security.md |
| guide_facts developer-architecture (rules, ADR index, Source facts) | docs/lab/reference/guides/developer-architecture.md; ADRs in docs/lab/reference/architecture/adr/ |
| round3_guides MG-604/573: 11 flow steps, offline section heading, consent sentence, "billed to your", screenshots, menus, keys | docs/guides/quickstart.md |
| round3_guides MG-604/574 TRACE test citations | docs/lab/reference/guides/quickstart.md, docs/lab/reference/guides/professional.md |
| round3_guides MG-574 menus and keys | docs/guides/professional.md |
| round3_guides MG-572 (schema, menus, keys, tests, links) | docs/lab/reference/guides/workspace-format.md |
| guide_audit_facts F8-03: link text `workspace-format.md#after-a-crash`, the two recovery prompts | docs/guides/troubleshooting.md (link to the lab copy) and docs/guides/professional.md#recovery |
| guide_audit_facts F8-03: `test_studio_recovery` citation | docs/lab/reference/guides/troubleshooting.md |
| guide_audit_facts F8-02, song_album_guide | docs/lab/reference/guides/song-and-album.md |
| r6-288 guides.build: `cmake -D... -P cmake/build_timing.cmake`, "CPU load", "concurrent compiler processes" | docs/guides/build.md (Measure build time) |
| r6-288 guides.campaigns | docs/lab/reference/guides/campaigns.md |
| core.r6_exit_table_unified: `## Exit codes` 6-column table, `## Error codes` table | docs/cli/README.md (verbatim; also docs/lab/reference/cli/studio-cli.md) |
| MCP readers: `Supported revisions:` line | docs/mcp/README.md `## Supported revisions` (byte-identical) and docs/lab/reference/mcp/protocol.md |
| mgl_grammar_doc / parity_check: every keyword and mgl block; fresh_check pointer `docs/mgl/grammar/mgl-1.ebnf` | docs/mgl/grammar.md |
| grammar_export "semantics: docs/mgl/README.md" | docs/mgl/README.md (path unchanged) |
| owner_scripts daw doc, owner_walkthrough links | docs/lab/reference/guides/daw-compatibility.md; walkthrough links rewritten |
| provider_privacy notice | docs/lab/reference/guides/provider-privacy-notice.md |
| bind_diff cutover_docs (no deleted script named) | CONTRIBUTING.md, docs/guides/build.md (still true) |
| test_arrangement_templates, test_genre_profiles | docs/lab/reference/guides/arrangement-templates.md, genre-profiles.md (unchanged text) |

## References by slot and owning file

"was" is the old path, "→" the new target. Rows marked review need no edit.

## Slot A: generators, data paths, product strings and comments (84 references in 44 files)

### cmake/MidiGenesisInstall.cmake

- `cmake/MidiGenesisInstall.cmake:73` → comment names workspace-cli.md (now docs/cli/README.md) and song-and-album.md (now docs/lab/reference/guides/song-and-album.md) [comment; was docs/guides/song-and-album.md]
- `cmake/MidiGenesisInstall.cmake:74` → docs/lab/reference/guides/visual-bridge.md [comment; was docs/guides/visual-bridge.md]

### cmake/owner/reaper_import.cmake

- `cmake/owner/reaper_import.cmake:14` → docs/lab/reference/guides/daw-compatibility.md [comment; was docs/guides/daw-compatibility.md]

### docs/architecture/dependency-rules.json

- `docs/architecture/dependency-rules.json:4` → review only: rules cite ADRs by stem; resolved through architecture.cpp:130 [data; was docs/architecture/adr/]

### docs/mcp/tool-registry.schema.json

- `docs/mcp/tool-registry.schema.json:4` → docs/lab/reference/mcp/protocol.md [data; was docs/mcp/protocol.md]

### include/midigenesis/generators/engine_limits.h

- `include/midigenesis/generators/engine_limits.h:35` → docs/lab/reference/catalog/engine-limits.md [comment; was docs/catalog/engine-limits.md]

### include/midigenesis/mcp/host_config.h

- `include/midigenesis/mcp/host_config.h:3` → docs/mcp/README.md (merged; full original docs/lab/reference/mcp/host-configuration.md) [comment; was docs/mcp/host-configuration.md]

### include/midigenesis/mcp/protocol.h

- `include/midigenesis/mcp/protocol.h:3` → docs/lab/reference/mcp/protocol.md [comment; was docs/mcp/protocol.md]
- `include/midigenesis/mcp/protocol.h:18` → docs/mcp/README.md (comment: supported revisions are mirrored there) [comment; was docs/mcp/protocol.md]

### include/midigenesis/mcp/quotas.h

- `include/midigenesis/mcp/quotas.h:3` → docs/lab/reference/mcp/protocol.md [comment; was docs/mcp/protocol.md]

### include/midigenesis/mcp/server.h

- `include/midigenesis/mcp/server.h:3` → docs/lab/reference/mcp/protocol.md [comment; was docs/mcp/protocol.md]

### src/ai/response_isolation.cpp

- `src/ai/response_isolation.cpp:23` → docs/lab/reference/guides/provider-operations.md [comment; was docs/guides/provider-operations.md]

### src/analysis/metric_registry.cpp

- `src/analysis/metric_registry.cpp:433` → docs/lab/reference/metrics/metric-catalog.md (generated header text) [product-string; was docs/metrics/metric-catalog.md]

### src/cli/adherence_cli.cpp

- `src/cli/adherence_cli.cpp:21` → docs/cli/README.md#adherence [product-string; was docs/guides/cli.md (never existed)]

### src/cli/main.cpp

- `src/cli/main.cpp:540` → docs/lab/reference/catalog/engine-limits.md [comment; was docs/catalog/engine-limits.md]

### src/cli/studio_audit.cpp

- `src/cli/studio_audit.cpp:147` → docs/cli/README.md (merged; full original docs/lab/reference/cli/studio-cli.md) [comment; was docs/cli/studio-cli.md]

### src/cli/studio_catalog.cpp

- `src/cli/studio_catalog.cpp (see note)` → emit ../../../cli/schema/studio-catalog.schema.json (the page now lives in docs/lab/reference/cli/); regenerate [product-string; was schema/studio-catalog.schema.json link in the generated page]
- `src/cli/studio_catalog.cpp:249` → docs/lab/reference/cli/command-catalog.md [product-string; was docs/cli/command-catalog.md]

### src/cli/studio_catalog.h

- `src/cli/studio_catalog.h:4` → docs/lab/reference/cli/command-catalog.md [comment; was docs/cli/command-catalog.md]
- `src/cli/studio_catalog.h:32` → docs/lab/reference/cli/command-catalog.md [comment; was docs/cli/command-catalog.md]

### src/cli/studio_commands.cpp

- `src/cli/studio_commands.cpp:3` → docs/lab/reference/cli/command-catalog.md [comment; was docs/cli/command-catalog.md]

### src/cli/studio_core.cpp

- `src/cli/studio_core.cpp:306` → docs/cli/README.md#exit-codes (product help text) [product-string; was docs/cli/studio-cli.md]

### src/cli/studio_core.h

- `src/cli/studio_core.h:2` → docs/cli/README.md (merged; full original docs/lab/reference/cli/studio-cli.md) [comment; was docs/cli/studio-cli.md]
- `src/cli/studio_core.h:82` → docs/lab/reference/cli/command-catalog.md [comment; was docs/cli/command-catalog.md]

### src/cli_ws/ws_cli.cpp

- `src/cli_ws/ws_cli.cpp:154` → docs/cli/README.md (product help text) [product-string; was docs/guides/workspace-cli.md]

### src/evolution/lab.cpp

- `src/evolution/lab.cpp:193` → reword: fixtures.json stays in docs/catalog, strategies.md is in docs/lab/reference/catalog [product-string; was docs/catalog/ (strategies.md part)]

### src/evolution/mutation_catalog.cpp

- `src/evolution/mutation_catalog.cpp:1` → docs/lab/reference/evolution/mutation-catalog.md [comment; was docs/evolution/mutation-catalog.md]

### src/export/production_midi.cpp

- `src/export/production_midi.cpp:476` → docs/guides/professional.md#export (agreed; OUTPUT TEXT CHANGE of every exported daw_import_checklist.md) [product-string; was docs/production/daw-import-checklist.md]

### src/generators/engine_limits.cpp

- `src/generators/engine_limits.cpp:57` → docs/lab/reference/catalog/engine-limits.md [comment; was docs/catalog/engine-limits.md]
- `src/generators/engine_limits.cpp:131` → docs/guides/engines.md#engine-limits (product error text; full table docs/lab/reference/catalog/engine-limits.md) [product-string; was docs/catalog/engine-limits.md]

### src/mcp/catalog.cpp

- `src/mcp/catalog.cpp:165` → README.md (generated tool-catalog text "see host-configuration.md" -> "see README.md"; regenerate docs/mcp/tool-catalog.md) [product-string; was docs/mcp/host-configuration.md]

### src/mcp/host_config.cpp

- `src/mcp/host_config.cpp:1` → docs/mcp/README.md (merged; full original docs/lab/reference/mcp/host-configuration.md) [comment; was docs/mcp/host-configuration.md]
- `src/mcp/host_config.cpp:200` → docs/mcp/README.md (product message) [product-string; was docs/mcp/host-configuration.md]

### src/mcp/main.cpp

- `src/mcp/main.cpp:3` → docs/lab/reference/mcp/protocol.md [comment; was docs/mcp/protocol.md]

### src/mcp/protocol.cpp

- `src/mcp/protocol.cpp:1` → docs/lab/reference/mcp/protocol.md [comment; was docs/mcp/protocol.md]

### src/mcp/server.cpp

- `src/mcp/server.cpp:1` → docs/lab/reference/mcp/protocol.md [comment; was docs/mcp/protocol.md]

### tests/cli/studio/catalog/catalog.cmake

- `tests/cli/studio/catalog/catalog.cmake:3` → docs/lab/reference/cli/command-catalog.md [comment; was docs/cli/command-catalog.md]
- `tests/cli/studio/catalog/catalog.cmake:4` → docs/lab/reference/cli/command-catalog.md [comment; was docs/cli/command-catalog.md]
- `tests/cli/studio/catalog/catalog.cmake:18` → docs/lab/reference/cli/command-catalog.md [functional; was docs/cli/command-catalog.md]

### tests/cli/studio/catalog/catalog_check.cpp

- `tests/cli/studio/catalog/catalog_check.cpp:5` → docs/lab/reference/cli/command-catalog.md [comment; was docs/cli/command-catalog.md]
- `tests/cli/studio/catalog/catalog_check.cpp:439` → docs/lab/reference/cli/command-catalog.md [functional; was docs/cli/command-catalog.md]
- `tests/cli/studio/catalog/catalog_check.cpp:440` → docs/lab/reference/cli/command-catalog.md [functional; was docs/cli/command-catalog.md]

### tests/cli/studio/core/studio_cli_check.py

- `tests/cli/studio/core/studio_cli_check.py:129` → docs/cli/README.md (merged; full original docs/lab/reference/guides/workspace-cli.md) [comment; was docs/guides/workspace-cli.md]

### tests/fixtures/mcp/version_cases.json

- `tests/fixtures/mcp/version_cases.json:4` → docs/lab/reference/mcp/protocol.md [data; was docs/mcp/protocol.md]

### tests/generators/CMakeLists.txt

- `tests/generators/CMakeLists.txt:71` → docs/lab/reference/production/daw-import-checklist.md [comment; was docs/production/daw-import-checklist.md]

### tests/mgl/CMakeLists.txt

- `tests/mgl/CMakeLists.txt:79` → review only (build-tree output name) [functional; was docs/mgl/model-reference.md]
- `tests/mgl/CMakeLists.txt:82` → docs/lab/reference/mgl/model-reference.md [functional; was docs/mgl/model-reference.md]
- `tests/mgl/CMakeLists.txt:89` → review only (build-tree output name) [functional; was docs/mgl/coverage-matrix.md]
- `tests/mgl/CMakeLists.txt:91` → docs/lab/reference/mgl/coverage-matrix.md [functional; was docs/mgl/coverage-matrix.md]

### tests/r6/mgl_parity/parity_check.cpp

- `tests/r6/mgl_parity/parity_check.cpp:3` → docs/lab/reference/mgl/model-reference.md [comment; was docs/mgl/model-reference.md]
- `tests/r6/mgl_parity/parity_check.cpp:217` → docs/lab/reference/mgl/model-reference.md [functional; was docs/mgl/model-reference.md]

### tests/r6/mgl_parity/reference_check.cpp

- `tests/r6/mgl_parity/reference_check.cpp:1` → docs/lab/reference/mgl/model-reference.md [comment; was docs/mgl/model-reference.md]
- `tests/r6/mgl_parity/reference_check.cpp:39` → docs/lab/reference/mgl/model-reference.md [functional; was docs/mgl/model-reference.md]
- `tests/r6/mgl_parity/reference_check.cpp:43` → docs/lab/reference/mgl/model-reference.md [functional; was docs/mgl/model-reference.md]
- `tests/r6/mgl_parity/reference_check.cpp:44` → docs/lab/reference/mgl/model-reference.md [functional; was docs/mgl/model-reference.md]

### tests/tools/catalog_tool.cpp

- `tests/tools/catalog_tool.cpp:2` → docs/lab/reference/catalog/strategies.md [comment; was docs/catalog/strategies.md]
- `tests/tools/catalog_tool.cpp:16` → docs/lab/reference/catalog/engine-limits.md [comment; was docs/catalog/engine-limits.md]
- `tests/tools/catalog_tool.cpp:63` → note: reportDir docs/lab/catalog unchanged; the moved catalog README already links ../../catalog/* [functional; was docs/catalog/README.md]
- `tests/tools/catalog_tool.cpp:101` → docs/lab/reference/catalog/strategies.md: write strategies.md apart from fixtures.json (fixtures.json stays in docs/catalog) [functional; was docs/catalog/strategies.md]
- `tests/tools/catalog_tool.cpp:793` → review only: link inside generated engine-limits.md to strategies.md; both pages now in docs/lab/reference/catalog, link still valid [functional; was docs/catalog/strategies.md]
- `tests/tools/catalog_tool.cpp:837` → docs/lab/reference/catalog/engine-limits.md [functional; was docs/catalog/engine-limits.md]
- `tests/tools/catalog_tool.cpp:844` → docs/lab/reference/catalog/engine-limits.md [functional; was docs/catalog/engine-limits.md]
- `tests/tools/catalog_tool.cpp:852` → docs/lab/reference/catalog/engine-limits.md (usage text) [functional; was docs/catalog/engine-limits.md]

### tests/tools/hybrid_run.cpp

- `tests/tools/hybrid_run.cpp:3` → docs/lab/reference/guides/provider-operations.md [comment; was docs/guides/provider-operations.md]

### tests/tools/metric_tool.cpp

- `tests/tools/metric_tool.cpp:4` → docs/lab/reference/metrics/metric-catalog.md [comment; was docs/metrics/metric-catalog.md]
- `tests/tools/metric_tool.cpp:459` → docs/lab/reference/metrics/metric-catalog.md: write-docs splits the .md (lab) from metric-registry.json (stays) [functional; was docs/metrics/metric-catalog.md]
- `tests/tools/metric_tool.cpp:469` → check list: metric-catalog.md from docs/lab/reference/metrics, metric-registry.json from docs/metrics [functional; was docs/metrics/metric-catalog.md]
- `tests/tools/metric_tool.cpp:472` → read metric-catalog.md from docs/lab/reference/metrics, metric-registry.json stays [functional; was docs/metrics/metric-catalog.md]
- `tests/tools/metric_tool.cpp:473` → stale message names both folders [functional; was docs/metrics/metric-catalog.md]

### tests/tools/provider_smoke.cpp

- `tests/tools/provider_smoke.cpp:5` → docs/lab/reference/guides/provider-operations.md [comment; was docs/guides/provider-operations.md]

### tests/unit/test_calibration.cpp

- `tests/unit/test_calibration.cpp:184` → docs/lab/reference/metrics/calibration.md [comment; was docs/metrics/calibration.md]

### tests/unit/test_mcp_generators.cpp

- `tests/unit/test_mcp_generators.cpp:2` → docs/lab/reference/catalog/strategies.md [comment; was docs/catalog/strategies.md]
- `tests/unit/test_mcp_generators.cpp:57` → docs/lab/reference/catalog/strategies.md [functional; was docs/catalog/strategies.md]
- `tests/unit/test_mcp_generators.cpp:163` → docs/lab/reference/catalog/strategies.md [functional; was docs/catalog/strategies.md]
- `tests/unit/test_mcp_generators.cpp:170` → docs/lab/reference/catalog/strategies.md [functional; was docs/catalog/strategies.md]

### tools/repo_check/checks/docs_check.cpp

- `tools/repo_check/checks/docs_check.cpp:15` → docs/lab/reference/mgl/coverage-matrix.md [comment; was docs/mgl/coverage-matrix.md]
- `tools/repo_check/checks/docs_check.cpp:54` → docs/lab/reference/mgl/model-reference.md [functional; was docs/mgl/model-reference.md]
- `tools/repo_check/checks/docs_check.cpp:55` → docs/lab/reference/mgl/coverage-matrix.md [functional; was docs/mgl/coverage-matrix.md]
- `tools/repo_check/checks/docs_check.cpp:549` → review only: self-check temp file name [functional; was docs/metrics/metric-catalog.md]
- `tools/repo_check/checks/docs_check.cpp:1045` → review only (self-test output names) [functional; was docs/mgl/model-reference.md]
- `tools/repo_check/checks/docs_check.cpp:1046` → review only (self-test output names) [functional; was docs/mgl/coverage-matrix.md]
- `tools/repo_check/checks/docs_check.cpp:1065` → docs/lab/reference/mgl/model-reference.md [functional; was docs/mgl/model-reference.md]
- `tools/repo_check/checks/docs_check.cpp:1066` → docs/lab/reference/mgl/coverage-matrix.md [functional; was docs/mgl/coverage-matrix.md]
- `tools/repo_check/checks/docs_check.cpp:1078` → docs/lab/reference/mgl/coverage-matrix.md [functional; was docs/mgl/coverage-matrix.md]

## Slot B: prose checks, docs link-check scope, readers of moved prose (48 references in 20 files)

### tests/cli/studio/core/studio_core_check.cpp

- `tests/cli/studio/core/studio_core_check.cpp:7` → docs/cli/README.md (merged; full original docs/lab/reference/cli/studio-cli.md) [comment; was docs/cli/studio-cli.md]

### tests/core/CMakeLists.txt

- `tests/core/CMakeLists.txt:299` → docs/cli/README.md (exit table verified there: r6_studio_core_check exit_table docs/cli/README.md prints OK) [functional; was docs/cli/studio-cli.md]

### tests/core_standalone/mcp_check.cpp

- `tests/core_standalone/mcp_check.cpp:34` → docs/mcp/README.md (public; line byte-identical) or docs/lab/reference/mcp/protocol.md [functional; was docs/mcp/protocol.md]
- `tests/core_standalone/mcp_check.cpp:462` → docs/lab/reference/mcp/end-to-end.md [functional; was docs/mcp/end-to-end.md]

### tests/repo_check/drivers/r6-288-perf-runners.cmake

- `tests/repo_check/drivers/r6-288-perf-runners.cmake:409` → docs/lab/reference/guides/campaigns.md [functional; was docs/guides/campaigns.md]
- `tests/repo_check/drivers/r6-288-perf-runners.cmake:416` → docs/lab/reference/guides/campaigns.md (build.md stays and keeps its strings) [functional; was docs/guides/campaigns.md]

### tests/support/mcp_test_support.h

- `tests/support/mcp_test_support.h:20` → docs/mcp/README.md (comment) [comment; was docs/mcp/protocol.md]

### tests/unit/test_arrangement_templates.cpp

- `tests/unit/test_arrangement_templates.cpp:353` → docs/lab/reference/guides/arrangement-templates.md [functional; was docs/guides/arrangement-templates.md]
- `tests/unit/test_arrangement_templates.cpp:354` → docs/lab/reference/guides/arrangement-templates.md [functional; was docs/guides/arrangement-templates.md]

### tests/unit/test_genre_profiles.cpp

- `tests/unit/test_genre_profiles.cpp:274` → docs/lab/reference/guides/genre-profiles.md [functional; was docs/guides/genre-profiles.md]
- `tests/unit/test_genre_profiles.cpp:275` → docs/lab/reference/guides/genre-profiles.md [functional; was docs/guides/genre-profiles.md]

### tests/unit/test_mcp_protocol.cpp

- `tests/unit/test_mcp_protocol.cpp:2` → docs/lab/reference/mcp/protocol.md [comment; was docs/mcp/protocol.md]
- `tests/unit/test_mcp_protocol.cpp:38` → docs/mcp/README.md (recommended) or docs/lab/reference/mcp/protocol.md [functional; was docs/mcp/protocol.md]
- `tests/unit/test_mcp_protocol.cpp:39` → same as line 38 [functional; was docs/mcp/protocol.md]

### tools/repo_check/checks/architecture.cpp

- `tools/repo_check/checks/architecture.cpp:130` → docs/lab/reference/architecture/adr/ [functional; was docs/architecture/adr/]
- `tools/repo_check/checks/architecture.cpp:287` → docs/lab/reference/architecture/adr/ [functional; was docs/architecture/adr/]
- `tools/repo_check/checks/architecture.cpp:372` → docs/lab/reference/architecture/adr/0007-unified-provider-factory.md [functional; was docs/architecture/adr/0007-unified-provider-factory.md]
- `tools/repo_check/checks/architecture.cpp:376` → docs/lab/reference/architecture/adr/ [functional; was docs/architecture/adr/]

### tools/repo_check/checks/docs_check.cpp

- `tools/repo_check/checks/docs_check.cpp:50` → add docs/cli and docs/architecture; docs/catalog and docs/metrics now hold no .md [functional; was docs/kDocDirs]

### tools/repo_check/checks/guide_audit_facts.cpp

- `tools/repo_check/checks/guide_audit_facts.cpp:6` → docs/lab/reference/guides/song-and-album.md [comment; was docs/guides/song-and-album.md]
- `tools/repo_check/checks/guide_audit_facts.cpp:10` → comment: troubleshooting links docs/lab/reference/guides/workspace-format.md#after-a-crash [comment; was docs/guides/workspace-format.md]
- `tools/repo_check/checks/guide_audit_facts.cpp:29` → docs/lab/reference/guides/song-and-album.md [functional; was docs/guides/song-and-album.md]
- `tools/repo_check/checks/guide_audit_facts.cpp:31` → docs/lab/reference/guides/workspace-format.md [functional; was docs/guides/workspace-format.md]
- `tools/repo_check/checks/guide_audit_facts.cpp:160` → rule still passes on the public troubleshooting page (it links ../lab/reference/guides/workspace-format.md#after-a-crash); only kWsFormat (line 31) moves [functional; was docs/guides/workspace-format.md]
- `tools/repo_check/checks/guide_audit_facts.cpp:161` → (message of line 160; no change needed) [functional; was docs/guides/workspace-format.md]
- `tools/repo_check/checks/guide_audit_facts.cpp:163` → public troubleshooting no longer cites tests: read the citation from docs/lab/reference/guides/troubleshooting.md or drop it [functional; was test_studio_recovery citation]
- `tools/repo_check/checks/guide_audit_facts.cpp:230` → (self-test plant of line 160; no change needed) [functional; was docs/guides/workspace-format.md]

### tools/repo_check/checks/guide_facts.cpp

- `tools/repo_check/checks/guide_facts.cpp:448` → docs/lab/reference/architecture/adr/ [functional; was docs/architecture/adr/]
- `tools/repo_check/checks/guide_facts.cpp:503` → base of the retargeted developer-architecture guide: docs/lab/reference/guides [functional; was docs/guides (ADR-index link base)]
- `tools/repo_check/checks/guide_facts.cpp:568` → docs/lab/reference/guides/developer-architecture.md (retarget; the public overview is docs/architecture/README.md) [functional; was docs/guides/developer-architecture.md]
- `tools/repo_check/checks/guide_facts.cpp:726` → docs/lab/reference/architecture/adr/ [functional; was docs/architecture/adr/]

### tools/repo_check/checks/no_python_tooling.cpp

- `tools/repo_check/checks/no_python_tooling.cpp:144` → scan scope: replace docs/process/ with docs/lab/process/speckit.md (folder gone) [functional; was docs/process/]
- `tools/repo_check/checks/no_python_tooling.cpp:357` → self-test plant; keep or rename with the scope (review) [functional; was docs/process/y.md]

### tools/repo_check/checks/online_offer_docs.cpp

- `tools/repo_check/checks/online_offer_docs.cpp:33` → ai-composer.md and privacy-security.md phrases still hold on the public pages [functional; was (review)]
- `tools/repo_check/checks/online_offer_docs.cpp:34` → docs/lab/reference/guides/provider-operations.md [functional; was docs/guides/provider-operations.md]

### tools/repo_check/checks/owner_scripts.cpp

- `tools/repo_check/checks/owner_scripts.cpp:46` → docs/lab/reference/guides/daw-compatibility.md [functional; was docs/guides/daw-compatibility.md]
- `tools/repo_check/checks/owner_scripts.cpp:351` → (self-test text names the page; no path change needed) [functional; was docs/guides/daw-compatibility.md]

### tools/repo_check/checks/owner_walkthrough.cpp

- `tools/repo_check/checks/owner_walkthrough.cpp:279` → review only: planted broken link, stays broken [functional; was docs/guides/daw-compatibility.md]

### tools/repo_check/checks/provider_privacy.cpp

- `tools/repo_check/checks/provider_privacy.cpp:5` → docs/lab/reference/guides/provider-privacy-notice.md [comment; was docs/guides/provider-privacy-notice.md]
- `tools/repo_check/checks/provider_privacy.cpp:26` → docs/lab/reference/guides/provider-privacy-notice.md [functional; was docs/guides/provider-privacy-notice.md]

### tools/repo_check/checks/release_docs.cpp

- `tools/repo_check/checks/release_docs.cpp:338` → replace workspace-format/developer-architecture entries (see 339/340) [functional; was README link list]
- `tools/repo_check/checks/release_docs.cpp:339` → drop docs/guides/workspace-format.md from the README link list (page is lab-only now) [functional; was docs/guides/workspace-format.md]
- `tools/repo_check/checks/release_docs.cpp:340` → docs/architecture/README.md (README links it) [functional; was docs/guides/developer-architecture.md]

### tools/repo_check/checks/round3_guides.cpp

- `tools/repo_check/checks/round3_guides.cpp:38` → docs/lab/reference/guides/workspace-format.md [functional; was docs/guides/workspace-format.md]
- `tools/repo_check/checks/round3_guides.cpp:39` → MG-573/MG-604 TRACE + offline FLOW citation rule: point at docs/lab/reference/guides/quickstart.md (keeps citations), or drop the test-citation rules for the public page [functional; was docs/guides/quickstart.md]
- `tools/repo_check/checks/round3_guides.cpp:40` → MG-574 TRACE rule: point at docs/lab/reference/guides/professional.md, or drop it for the public page [functional; was docs/guides/professional.md]

### tools/repo_check/checks/song_album_guide.cpp

- `tools/repo_check/checks/song_album_guide.cpp:2` → docs/lab/reference/guides/song-and-album.md [comment; was docs/guides/song-and-album.md]
- `tools/repo_check/checks/song_album_guide.cpp:36` → docs/lab/reference/guides/song-and-album.md [functional; was docs/guides/song-and-album.md]
