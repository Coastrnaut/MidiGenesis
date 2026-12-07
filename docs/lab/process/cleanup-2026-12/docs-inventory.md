# Documentation inventory (read-only, 2026-12-04)

Scope: tracked *.md outside specs/, docs/lab/, .autonomy/, .specify/, .claude/, tests/fixtures/ (92 files) plus 14 non-md files in docs/ outside docs/lab. Worktree research/paper at 9e48d166.

Reference search: `git grep -F "<parent>/<file>"` (whole path for root files) plus bare-filename links inside the same folder, excluding specs/ and .autonomy/. Counts per area: cmake | tests | scripts | .github | src+include | CLAUDE.md | other docs | docs/lab. "CTest" lists the test that would break if the path changes. Directory-level references (whole folders scanned) are listed after the table.

| path | lines | last commit | audience | verdict | refs cmake/tests/scripts/gh/src/CLAUDE/docs/lab | CTest / code references (critical) | staleness |
|---|---|---|---|---|---|---|---|
| CLAUDE.md | 172 | 2026-12-04 | internal process | KEEP at root (tooling) | 0/0/7/0/0/0/1/54 | scripts/handoff_check.py => governance.handoff,governance.handoff_negative; scripts/round5_handoff_check.py => docs.round5_handoff,docs.round5_handoff_negative; scripts/scope_check.py => governance.active_scope | L124 "`windows-msvc-core-debug` build/test presets" vs rule "Gates skip Debug"/B6; ledger `current` is MG-582 (Round 4, pass) though L171 says resume from it |
| README.md | 143 | 2026-12-04 | end-user | KEEP (trim status block; move round/ledger narrative to docs/lab) | 0/11/15/0/0/0/1/33 | scripts/accessibility_claims_check.py => governance.accessibility_claims,governance.accessibility_claims_negative; scripts/docs_check.py => docs.check; scripts/evaluation_protocol_check.py => governance.evaluation_protocol; scripts/release_docs_check.py => governance.release_docs,governance.release_docs_negative; scripts/scope_check.py => governance.active_scope; scripts/screenshot_inventory.py => governance.screenshot_inventory,governance.screenshot_inventory_selftest,ux.screenshot_inventory_plan; tests/fixtures/r6/manifest.json:10 => (fixture data); tests/r6/claims_docs/check_claims_docs.py:39 => governance.r6_readme_status/docs.r6_readme_loopback_wording/docs.r6_engines_determinism_scope; tests/r6/fixture_manifest/check_fixture_manifest.py:61 => governance.r6_fixture_manifest; tests/scripts/test_docs_check.py:108 => docs.check_negative; tests/scripts/test_docs_check.py:109 => docs.check_negative; tests/scripts/test_docs_check.py:110 => docs.check_negative; tests/scripts/test_docs_check.py:111 => docs.check_negative; tests/scripts/test_docs_check.py:112 => docs.check_negative; tests/scripts/test_docs_check.py:116 => docs.check_negative; tests/scripts/test_docs_check.py:81 => docs.check_negative; tests/scripts/test_release_readiness.py:61 => governance.release_readiness_negative | L69 "Round 6 is planned but not active" contradicts L57 "Round 6 is active" |
| docs/README.md | 23 | 2026-12-03 | end-user/developer | KEEP (rewrite folder table after moves) | 0/0/0/0/0/0/2/29 | - | L14/L17 list orchestration/ and process/ as user docs |
| docs/architecture/adr/0001-qt-free-network-free-core.md | 18 | 2026-11-30 | developer | KEEP (ADRs are standard dev docs; governance.architecture reads docs/architecture/adr) | 0/0/0/0/0/0/2/0 | - | numbering collides with docs/lab/engineering/rounds/round3/adr/0001-workspace.md |
| docs/architecture/adr/0002-mgl-in-core.md | 16 | 2026-11-30 | developer | KEEP (ADRs are standard dev docs; governance.architecture reads docs/architecture/adr) | 0/0/0/0/0/0/2/0 | - |  |
| docs/architecture/adr/0003-orchestration-state-in-core.md | 16 | 2026-11-30 | developer | KEEP (ADRs are standard dev docs; governance.architecture reads docs/architecture/adr) | 0/0/0/0/0/0/2/0 | - |  |
| docs/architecture/adr/0004-provider-transport-in-service-layer.md | 17 | 2026-11-30 | developer | KEEP (ADRs are standard dev docs; governance.architecture reads docs/architecture/adr) | 0/0/0/0/0/0/2/0 | - |  |
| docs/architecture/adr/0005-mcp-tool-service-process.md | 17 | 2026-11-30 | developer | KEEP (ADRs are standard dev docs; governance.architecture reads docs/architecture/adr) | 0/0/0/0/0/0/2/0 | - |  |
| docs/architecture/adr/0006-cli-and-studio-composition.md | 17 | 2026-11-30 | developer | KEEP (ADRs are standard dev docs; governance.architecture reads docs/architecture/adr) | 0/0/0/0/0/0/2/0 | - |  |
| docs/architecture/adr/0007-unified-provider-factory.md | 48 | 2026-12-04 | developer | KEEP (ADRs are standard dev docs; governance.architecture reads docs/architecture/adr) | 0/0/0/0/0/0/1/0 | - |  |
| docs/architecture/adr/0008-workspace-single-authority.md | 40 | 2026-12-03 | developer | KEEP (ADRs are standard dev docs; governance.architecture reads docs/architecture/adr) | 0/0/0/0/0/0/1/0 | - |  |
| docs/architecture/boundaries.md | 59 | 2026-12-01 | developer | MERGE into docs/guides/developer-architecture.md | 0/0/0/0/0/0/3/0 | - | Round-1 (MG-009) diagram; itself says "For the Round 3 picture ... see the developer architecture guide" |
| docs/architecture/portability.md | 68 | 2026-11-30 | historical | MOVE to docs/lab/engineering/release/ (portability audit MG-132) | 0/0/0/0/0/0/0/1 | - | audit record, no code claims re-checked |
| docs/catalog/README.md | 63 | 2026-12-03 | end-user | KEEP | 0/0/0/0/0/0/4/1 | - | counts 292/57 match (docs.check) |
| docs/catalog/engine-limits.md | 346 | 2026-12-03 | developer reference (generated) | KEEP (path hard-coded in src/cli/main.cpp:520, engine_limits.cpp) | 0/2/0/0/4/0/2/0 | include/midigenesis/generators/engine_limits.h:35; src/cli/main.cpp:520; src/generators/engine_limits.cpp:131; src/generators/engine_limits.cpp:57; tests/tools/catalog_tool.cpp:16 => catalog.integration/semantic_diversity/engine_limits (catalog_tool); tests/tools/catalog_tool.cpp:842 => catalog.integration/semantic_diversity/engine_limits (catalog_tool) | generated; catalog.engine_limits |
| docs/catalog/integration.md | 116 | 2026-12-03 | internal report (generated) | MOVE to docs/lab/engineering/reports/catalog/ (needs catalog_tool path change) | 1/3/0/0/0/0/1/0 | tests/catalog/CMakeLists.txt:21 => catalog.integration; tests/tools/catalog_tool.cpp:296 => catalog.integration/semantic_diversity/engine_limits (catalog_tool); tests/tools/catalog_tool.cpp:7 => catalog.integration/semantic_diversity/engine_limits (catalog_tool); tests/tools/catalog_tool.cpp:8 => catalog.integration/semantic_diversity/engine_limits (catalog_tool) | generated report MG-252; path baked into tests/tools/catalog_tool.cpp:7,296 |
| docs/catalog/semantic-diversity.md | 270 | 2026-11-30 | internal report (generated) | MOVE to docs/lab/engineering/reports/catalog/ (needs catalog_tool path change) | 1/2/0/0/0/0/1/0 | tests/catalog/CMakeLists.txt:27 => catalog.semantic_diversity; tests/tools/catalog_tool.cpp:12 => catalog.integration/semantic_diversity/engine_limits (catalog_tool); tests/tools/catalog_tool.cpp:685 => catalog.integration/semantic_diversity/engine_limits (catalog_tool) | generated study MG-253; catalog_tool.cpp:12,685 |
| docs/catalog/strategies.md | 633 | 2026-12-03 | developer reference (generated) | KEEP | 0/4/0/0/0/0/5/2 | tests/unit/test_mcp_generators.cpp:163 => test_mcp_generators; tests/unit/test_mcp_generators.cpp:170 => test_mcp_generators; tests/unit/test_mcp_generators.cpp:2 => test_mcp_generators; tests/unit/test_mcp_generators.cpp:57 => test_mcp_generators | generated by catalog_tool |
| docs/cli/studio-cli.md | 129 | 2026-12-04 | developer/agent reference | KEEP | 1/1/0/0/2/0/1/10 | src/cli/studio_core.cpp:304; src/cli/studio_core.h:2; tests/cli/studio/core/studio_core_check.cpp:7 => core.r6_studio_*; tests/core/CMakeLists.txt:250 [core.r6_exit_table_unified] => core.r6_exit_table_unified | current (Round 6); core.r6_exit_table_unified parses it |
| docs/evolution/mutation-catalog.md | 220 | 2026-11-30 | developer reference | KEEP (or fold into docs/catalog/) | 0/0/0/0/1/0/1/1 | src/evolution/mutation_catalog.cpp:1 |  |
| docs/guides/ai-composer.md | 330 | 2026-12-03 | end-user | KEEP | 0/0/3/0/0/0/7/2 | scripts/guide_facts_check.py => docs.guide_ai_composer,docs.guide_developer_architecture,docs.guide_facts_negative,docs.guide_privacy_security; scripts/online_offer_docs_check.py => docs.online_offer_policy; scripts/release_docs_check.py => governance.release_docs,governance.release_docs_negative | checked by docs.guide_ai_composer |
| docs/guides/api-mcp-setup.md | 65 | 2026-12-03 | end-user | KEEP | 0/0/0/0/0/0/6/7 | - |  |
| docs/guides/arrangement-templates.md | 133 | 2026-11-30 | end-user reference | KEEP | 0/2/0/0/0/0/1/1 | tests/unit/test_arrangement_templates.cpp:353 => test_arrangement_templates; tests/unit/test_arrangement_templates.cpp:354 => test_arrangement_templates |  |
| docs/guides/build.md | 239 | 2026-12-04 | developer | KEEP (fix) | 0/0/0/0/0/0/6/2 | - | L51 "That preset has not been run in CI yet (MG-008 is blocked)" (ledger: only MG-010/MG-135 blocked); L53 "100% tests passed out of 43" (suite is ~1240) |
| docs/guides/campaigns.md | 99 | 2026-11-30 | end-user | KEEP | 0/0/0/0/0/0/0/0 | - | no inbound links at all (orphan) |
| docs/guides/composer-session.md | 71 | 2026-12-01 | end-user | KEEP or MERGE into ai-composer.md | 0/0/0/0/0/0/2/0 | - | classic-shell dock (MG-221); ai-composer covers Studio 2.0 sessions |
| docs/guides/daw-compatibility.md | 51 | 2026-12-03 | end-user | KEEP (absorb the automated part of production/daw-import-checklist.md) | 0/0/1/0/0/0/3/5 | scripts/owner_walkthrough_check.py => governance.owner_walkthrough,governance.owner_walkthrough_negative |  |
| docs/guides/developer-architecture.md | 213 | 2026-12-04 | developer | KEEP | 0/0/2/0/0/0/2/0 | scripts/guide_facts_check.py => docs.guide_ai_composer,docs.guide_developer_architecture,docs.guide_facts_negative,docs.guide_privacy_security; scripts/release_docs_check.py => governance.release_docs,governance.release_docs_negative | L3 "how MidiGenesis is put together in Round 3" |
| docs/guides/engines.md | 142 | 2026-12-04 | end-user | KEEP | 0/2/0/0/0/0/6/13 | tests/r6/claims_docs/check_claims_docs.py:10 => governance.r6_readme_status/docs.r6_readme_loopback_wording/docs.r6_engines_determinism_scope; tests/r6/claims_docs/check_claims_docs.py:42 => governance.r6_readme_status/docs.r6_readme_loopback_wording/docs.r6_engines_determinism_scope | L100 "Round 2 uses general-purpose language models as planners" |
| docs/guides/generator-browser.md | 75 | 2026-12-04 | end-user | KEEP | 0/0/0/0/0/0/1/0 | - |  |
| docs/guides/generator-pipelines.md | 105 | 2026-11-30 | end-user | KEEP | 0/0/0/0/0/0/2/1 | - |  |
| docs/guides/genre-profiles.md | 103 | 2026-12-03 | end-user reference | KEEP | 0/2/0/0/0/0/3/1 | tests/unit/test_genre_profiles.cpp:274 => test_genre_profiles; tests/unit/test_genre_profiles.cpp:275 => test_genre_profiles |  |
| docs/guides/instrument-preview.md | 68 | 2026-12-03 | end-user | KEEP | 0/0/0/0/0/0/5/0 | - |  |
| docs/guides/listening-loop.md | 69 | 2026-12-03 | internal process (owner) | MOVE to docs/lab/engineering/owner/ | 0/0/1/0/0/0/2/6 | scripts/final_reconcile.py => governance.final_reconcile | L4 cites research notebook docs/lab/engineering-plan.md EP-11; governance.final_reconcile names the path |
| docs/guides/owner-validation.md | 93 | 2026-12-01 | internal process (owner) | MOVE to docs/lab/engineering/owner/ | 0/0/8/0/0/0/0/15 | scripts/final_reconcile.py => governance.final_reconcile; scripts/owner/hyperv-clean-vm.ps1 => (no CTest); scripts/owner_scripts_check.py => governance.owner_scripts,governance.owner_scripts_selftest; scripts/owner_walkthrough_check.py => governance.owner_walkthrough,governance.owner_walkthrough_negative | owner-only hardware/VM scripts; path hard-coded in owner_scripts_check.py:25, owner_walkthrough_check.py:30, final_reconcile.py:109 |
| docs/guides/pairwise-judge.md | 60 | 2026-12-03 | end-user/developer | KEEP (or MERGE into metrics/ranking.md) | 0/0/0/0/0/0/2/0 | - |  |
| docs/guides/privacy-security.md | 251 | 2026-12-04 | end-user | KEEP | 0/1/5/0/1/0/3/4 | include/midigenesis/ai/audit.h:35; scripts/audit_fields_doc_check.py => docs.audit_fields,docs.audit_fields_selftest; scripts/guide_facts_check.py => docs.guide_ai_composer,docs.guide_developer_architecture,docs.guide_facts_negative,docs.guide_privacy_security; scripts/online_offer_docs_check.py => docs.online_offer_policy; scripts/release_docs_check.py => governance.release_docs,governance.release_docs_negative; tests/tools/real_validation.h:19 => (comment) |  |
| docs/guides/professional.md | 285 | 2026-12-03 | end-user | KEEP | 0/0/2/0/0/0/2/0 | scripts/release_docs_check.py => governance.release_docs,governance.release_docs_negative; scripts/round3_guides_check.py => docs.round3_guide_mg${_guide_feature},docs.round4_guide_mg604 |  |
| docs/guides/prompt-aliases.md | 226 | 2026-12-03 | end-user reference (generated) | KEEP | 0/0/0/0/0/0/1/7 | - |  |
| docs/guides/provider-operations.md | 711 | 2026-12-03 | end-user/admin | KEEP (711 lines, 73 MG ids: strip feature-id narration) | 0/2/1/0/1/0/15/10 | scripts/online_offer_docs_check.py => docs.online_offer_policy; src/ai/response_isolation.cpp:23; tests/tools/hybrid_run.cpp:3 => (comment); tests/tools/provider_smoke.cpp:5 => (comment) |  |
| docs/guides/provider-privacy-notice.md | 114 | 2026-12-03 | end-user | KEEP | 0/1/2/0/0/0/4/2 | scripts/provider_privacy_check.py => governance.provider_privacy; tests/scripts/test_provider_privacy_check.py:20 => governance.provider_privacy (negative) | checked 2026-11-30 against provider pages |
| docs/guides/quickstart.md | 198 | 2026-12-03 | end-user | KEEP | 0/0/3/0/0/0/7/6 | scripts/release_docs_check.py => governance.release_docs,governance.release_docs_negative; scripts/round3_guides_check.py => docs.round3_guide_mg${_guide_feature},docs.round4_guide_mg604 | L158 "Screenshot pending (MG-609)" but MG-609 is pass in ledger |
| docs/guides/regression-and-ci.md | 130 | 2026-12-03 | internal process | MOVE to docs/lab/engineering/process/ (keep a short "run the tests" section in a new CONTRIBUTING.md) | 0/0/0/0/0/0/1/2 | - | gate/ledger/evidence-manifest procedure; owner-dated rules |
| docs/guides/regression-library.md | 104 | 2026-12-03 | developer | KEEP | 0/0/0/0/0/0/0/0 | - | no inbound links (orphan) |
| docs/guides/song-and-album.md | 312 | 2026-12-04 | end-user | KEEP (fix) | 0/0/5/0/0/0/1/11 | scripts/guide_audit_facts_check.py => docs.guide_audit_facts,docs.guide_audit_facts_negative; scripts/song_album_guide_check.py => docs.song_album_guide_mg640,docs.song_album_guide_negative | L250 "These Round 5 features are still in progress on 2026-12-03" - MG-633/636/637/638/641 are all pass |
| docs/guides/troubleshooting.md | 110 | 2026-12-04 | end-user | KEEP | 0/0/2/0/0/0/4/7 | scripts/guide_audit_facts_check.py => docs.guide_audit_facts,docs.guide_audit_facts_negative |  |
| docs/guides/tutorial.md | 149 | 2026-12-04 | end-user | KEEP | 0/0/0/0/0/0/6/4 | - | docs.check verifies commands |
| docs/guides/visual-bridge.md | 149 | 2026-11-30 | end-user | KEEP | 0/0/0/0/0/0/3/0 | - |  |
| docs/guides/workspace-cli.md | 217 | 2026-12-04 | end-user | KEEP | 0/1/0/0/1/0/8/7 | src/cli_ws/ws_cli.cpp:116; tests/cli/studio/core/studio_cli_check.py:129 => cli.r6_studio_* |  |
| docs/guides/workspace-format.md | 222 | 2026-12-04 | end-user/developer | KEEP | 0/0/3/0/0/0/5/1 | scripts/guide_audit_facts_check.py => docs.guide_audit_facts,docs.guide_audit_facts_negative; scripts/release_docs_check.py => governance.release_docs,governance.release_docs_negative; scripts/round3_guides_check.py => docs.round3_guide_mg${_guide_feature},docs.round4_guide_mg604 |  |
| docs/licenses/THIRD_PARTY_NOTICES.md | 75 | 2026-12-03 | end-user (legal) | KEEP (installed by cmake/MidiGenesisInstall.cmake:16-17) | 2/0/2/0/0/0/3/3 | cmake/MidiGenesisInstall.cmake:16; cmake/MidiGenesisInstall.cmake:17; scripts/distribution_check.py => (no CTest); scripts/sbom.py => (no CTest) |  |
| docs/mcp/end-to-end.md | 67 | 2026-11-30 | end-user/developer | KEEP | 0/1/0/0/0/0/3/0 | tests/core_standalone/mcp_check.cpp:462 => core.mcp_standalone |  |
| docs/mcp/host-configuration.md | 115 | 2026-11-30 | end-user | KEEP | 0/0/0/0/3/0/6/0 | include/midigenesis/mcp/host_config.h:3; src/mcp/host_config.cpp:1; src/mcp/host_config.cpp:200 |  |
| docs/mcp/protocol.md | 545 | 2026-12-04 | developer reference | KEEP (545 lines, 72 MG ids: research narrative could move to docs/lab) | 0/6/0/0/7/0/8/0 | include/midigenesis/mcp/protocol.h:18; include/midigenesis/mcp/protocol.h:3; include/midigenesis/mcp/quotas.h:3; include/midigenesis/mcp/server.h:3; src/mcp/main.cpp:3; src/mcp/protocol.cpp:1; src/mcp/server.cpp:1; tests/core_standalone/mcp_check.cpp:34 => core.mcp_standalone; tests/fixtures/mcp/version_cases.json:4 => (fixture data); tests/support/mcp_test_support.h:20 => (comment); tests/unit/test_mcp_protocol.cpp:2 => test_mcp_protocol; tests/unit/test_mcp_protocol.cpp:38 => test_mcp_protocol; tests/unit/test_mcp_protocol.cpp:39 => test_mcp_protocol |  |
| docs/mcp/tool-catalog.md | 116 | 2026-12-03 | reference (generated) | KEEP | 3/3/0/0/2/0/1/3 | include/midigenesis/mcp/catalog.h:3; src/mcp/main.cpp:104; tests/cmake/mcp_catalog_test.cmake:1 => mcp.tool_catalog_current; tests/cmake/mcp_catalog_test.cmake:11 => mcp.tool_catalog_current; tests/core_standalone/mcp_check.cpp:452 => core.mcp_standalone; tests/mcp/CMakeLists.txt:104 => mcp.tool_catalog_current; tests/unit/test_mcp_catalog.cpp:119 => test_mcp_catalog; tests/unit/test_mcp_catalog.cpp:123 => test_mcp_catalog | mcp.tool_catalog_current |
| docs/metrics/README.md | 41 | 2026-12-03 | end-user | KEEP | 0/0/0/0/0/0/4/2 | - |  |
| docs/metrics/calibration.md | 59 | 2026-12-03 | developer reference | KEEP | 0/1/0/0/0/0/1/2 | tests/unit/test_calibration.cpp:184 => test_calibration |  |
| docs/metrics/evaluation-view.md | 34 | 2026-11-30 | end-user | KEEP | 0/0/0/0/0/0/1/1 | - |  |
| docs/metrics/metric-catalog.md | 169 | 2026-12-03 | reference (generated) | KEEP | 0/0/0/0/0/0/2/4 | - | core.metric_baseline (metric_tool write-docs docs/metrics) |
| docs/metrics/preferences.md | 47 | 2026-11-30 | developer reference | KEEP | 0/0/0/0/0/0/1/1 | - |  |
| docs/metrics/ranking.md | 96 | 2026-12-04 | developer reference | KEEP | 0/0/0/0/0/0/1/4 | - |  |
| docs/mgl/README.md | 170 | 2026-12-04 | end-user/developer reference | KEEP | 0/2/0/0/0/0/7/24 | tests/r6/holdout_sealed/check_holdout_sealed.py:467 => governance.r6_holdout_sealed; tests/r6/holdout_sealed/check_holdout_sealed.py:620 => governance.r6_holdout_sealed |  |
| docs/mgl/coverage-matrix.md | 135 | 2026-12-03 | end-user/developer reference | KEEP | 1/2/1/0/0/0/2/2 | scripts/docs_check.py => docs.check; tests/mgl/CMakeLists.txt:91 [cli.mgl_coverage_drift] => cli.mgl_coverage_drift; tests/scripts/test_docs_check.py:113 => docs.check_negative; tests/scripts/test_docs_check.py:83 => docs.check_negative | generated |
| docs/mgl/grammar.md | 349 | 2026-12-03 | end-user/developer reference | KEEP | 1/2/2/0/1/0/4/5 | include/midigenesis/mgl/examples.h:18; scripts/check_mgl_grammar_doc.py => docs.mgl_grammar_complete,docs.mgl_grammar_complete_negative; tests/core_standalone/mgl_check.cpp:318 => core.mgl_standalone; tests/core_standalone/songwriter_guide_check.cpp:37 => core.songwriter_guide; tests/governance/CMakeLists.txt:279 => docs.mgl_grammar_complete |  |
| docs/mgl/model-reference.md | 174 | 2026-12-03 | end-user/developer reference | KEEP | 1/1/2/0/0/0/3/9 | scripts/docs_check.py => docs.check; tests/mgl/CMakeLists.txt:82 [cli.mgl_examples_drift] => cli.mgl_examples_drift; tests/scripts/test_docs_check.py:83 => docs.check_negative | generated |
| docs/orchestration/agent-coordination.md | 138 | 2026-12-03 | developer/historical (per-feature design record MG-202..221) | MOVE to docs/lab/engineering/design/orchestration/ (or MERGE into one docs/architecture/roles.md) | 0/0/0/0/0/0/0/0 | - | titled by MG id; 0 links except docs/README |
| docs/orchestration/bass-specialist.md | 71 | 2026-11-30 | developer/historical (per-feature design record MG-202..221) | MOVE to docs/lab/engineering/design/orchestration/ (or MERGE into one docs/architecture/roles.md) | 0/0/0/0/0/0/0/0 | - | titled by MG id; 0 links except docs/README |
| docs/orchestration/composition-state.md | 59 | 2026-11-30 | developer/historical (per-feature design record MG-202..221) | MOVE to docs/lab/engineering/design/orchestration/ (or MERGE into one docs/architecture/roles.md) | 0/0/0/0/0/0/0/0 | - | titled by MG id; 0 links except docs/README |
| docs/orchestration/context-compression.md | 78 | 2026-11-30 | developer/historical (per-feature design record MG-202..221) | MOVE to docs/lab/engineering/design/orchestration/ (or MERGE into one docs/architecture/roles.md) | 0/0/0/0/0/0/0/0 | - | titled by MG id; 0 links except docs/README |
| docs/orchestration/counterpoint-specialist.md | 95 | 2026-11-30 | developer/historical (per-feature design record MG-202..221) | MOVE to docs/lab/engineering/design/orchestration/ (or MERGE into one docs/architecture/roles.md) | 0/0/0/0/0/0/0/0 | - | titled by MG id; 0 links except docs/README |
| docs/orchestration/critique-iteration.md | 89 | 2026-12-03 | developer/historical (per-feature design record MG-202..221) | MOVE to docs/lab/engineering/design/orchestration/ (or MERGE into one docs/architecture/roles.md) | 0/0/0/0/0/0/0/0 | - | titled by MG id; 0 links except docs/README |
| docs/orchestration/expression-specialist.md | 117 | 2026-11-30 | developer/historical (per-feature design record MG-202..221) | MOVE to docs/lab/engineering/design/orchestration/ (or MERGE into one docs/architecture/roles.md) | 0/0/0/0/0/0/0/0 | - | titled by MG id; 0 links except docs/README |
| docs/orchestration/form-specialist.md | 79 | 2026-11-30 | developer/historical (per-feature design record MG-202..221) | MOVE to docs/lab/engineering/design/orchestration/ (or MERGE into one docs/architecture/roles.md) | 0/0/0/0/0/0/0/0 | - | titled by MG id; 0 links except docs/README |
| docs/orchestration/genre-specialist.md | 86 | 2026-12-03 | developer/historical (per-feature design record MG-202..221) | MOVE to docs/lab/engineering/design/orchestration/ (or MERGE into one docs/architecture/roles.md) | 0/0/0/0/0/0/0/0 | - | titled by MG id; 0 links except docs/README |
| docs/orchestration/harmony-specialist.md | 98 | 2026-11-30 | developer/historical (per-feature design record MG-202..221) | MOVE to docs/lab/engineering/design/orchestration/ (or MERGE into one docs/architecture/roles.md) | 0/0/0/0/0/0/0/0 | - | titled by MG id; 0 links except docs/README |
| docs/orchestration/independent-critic.md | 58 | 2026-11-30 | developer/historical (per-feature design record MG-202..221) | MOVE to docs/lab/engineering/design/orchestration/ (or MERGE into one docs/architecture/roles.md) | 0/0/0/0/0/0/0/0 | - | titled by MG id; 0 links except docs/README |
| docs/orchestration/lead-composer.md | 82 | 2026-11-30 | developer/historical (per-feature design record MG-202..221) | MOVE to docs/lab/engineering/design/orchestration/ (or MERGE into one docs/architecture/roles.md) | 0/0/0/0/0/0/0/0 | - | titled by MG id; 0 links except docs/README |
| docs/orchestration/melody-specialist.md | 73 | 2026-11-30 | developer/historical (per-feature design record MG-202..221) | MOVE to docs/lab/engineering/design/orchestration/ (or MERGE into one docs/architecture/roles.md) | 0/0/0/0/0/0/0/0 | - | titled by MG id; 0 links except docs/README |
| docs/orchestration/music-theorist.md | 60 | 2026-11-30 | developer/historical (per-feature design record MG-202..221) | MOVE to docs/lab/engineering/design/orchestration/ (or MERGE into one docs/architecture/roles.md) | 0/0/0/0/0/0/0/0 | - | titled by MG id; 0 links except docs/README |
| docs/orchestration/orchestrator.md | 100 | 2026-11-30 | developer/historical (per-feature design record MG-202..221) | MOVE to docs/lab/engineering/design/orchestration/ (or MERGE into one docs/architecture/roles.md) | 0/0/0/0/0/0/1/0 | - | titled by MG id; 0 links except docs/README |
| docs/orchestration/percussion-specialist.md | 78 | 2026-11-30 | developer/historical (per-feature design record MG-202..221) | MOVE to docs/lab/engineering/design/orchestration/ (or MERGE into one docs/architecture/roles.md) | 0/0/0/0/0/0/0/0 | - | titled by MG id; 0 links except docs/README |
| docs/orchestration/revision-specialist.md | 69 | 2026-12-03 | developer/historical (per-feature design record MG-202..221) | MOVE to docs/lab/engineering/design/orchestration/ (update include/midigenesis/orchestration/revision_specialist.h:16 and ai-composer.md:89) | 0/0/0/0/1/0/2/1 | include/midigenesis/orchestration/revision_specialist.h:16 |  |
| docs/orchestration/rhythm-specialist.md | 111 | 2026-11-30 | developer/historical (per-feature design record MG-202..221) | MOVE to docs/lab/engineering/design/orchestration/ (or MERGE into one docs/architecture/roles.md) | 0/0/0/0/0/0/0/0 | - | titled by MG id; 0 links except docs/README |
| docs/orchestration/transition-specialist.md | 117 | 2026-11-30 | developer/historical (per-feature design record MG-202..221) | MOVE to docs/lab/engineering/design/orchestration/ (or MERGE into one docs/architecture/roles.md) | 0/0/0/0/0/0/0/0 | - | titled by MG id; 0 links except docs/README |
| docs/process/speckit.md | 33 | 2026-11-30 | internal process | MOVE to docs/lab/engineering/process/ | 0/0/0/0/0/0/1/1 | - | pins Spec Kit 1.2.4 (still current) |
| docs/production/daw-import-checklist.md | 70 | 2026-11-30 | end-user (human procedure) | KEEP (src/export/production_midi.cpp:476 writes this path into every export README) | 1/0/1/0/1/0/1/5 | scripts/final_reconcile.py => governance.final_reconcile; src/export/production_midi.cpp:476; tests/generators/CMakeLists.txt:72 => (comment only) | L5-6 "Until the owner records a result in .autonomy/evidence/MG-295/daw-import-record.json, the DAW import is pending" - that record exists; README L72 says REAPER import observed |
| docs/production/midi-production-export.md | 72 | 2026-11-30 | end-user | KEEP | 0/0/0/0/0/0/1/0 | - |  |
| docs/samples/README.md | 51 | 2026-12-03 | end-user | KEEP | 0/0/0/0/0/0/6/1 | - |  |
| examples/README.md | 44 | 2026-11-30 | end-user | KEEP | 0/0/1/0/0/0/3/0 | scripts/docs_check.py => docs.check |  |
| tests/r6/critique/stored/README.md | 33 | 2026-12-04 | test fixture note | KEEP in place (test data, not documentation) | 0/0/0/0/0/0/0/5 | - |  |
| tests/r6/paper/citations/fixtures/paper/SOURCES.md | 6 | 2026-12-04 | test fixture | KEEP in place (synthetic fixture) | 0/0/0/0/0/0/0/0 | - |  |
| tests/r6/paper/citations/fixtures/paper/manuscript.md | 11 | 2026-12-04 | test fixture | KEEP in place (synthetic fixture) | 0/0/0/0/0/0/0/15 | - |  |

Verdict counts (md): KEEP 65, MERGE 1, MOVE 26

## Non-md files in docs/ (outside docs/lab)

| path | lines | last commit | verdict | refs cmake/tests/scripts/gh/src/CLAUDE/docs/lab | critical references |
|---|---|---|---|---|---|
| docs/architecture/dependency-rules.json | 82 | 2026-12-04 | KEEP (governance.architecture) | 0/0/2/0/0/0/3/1 | scripts/arch_check.py => governance.architecture; scripts/guide_facts_check.py => docs.guide_ai_composer,docs.guide_developer_architecture,docs.guide_facts_negative,docs.guide_privacy_security |
| docs/catalog/fixtures.json | 1759 | 2026-11-30 | KEEP (golden data; catalog.cli_reachability, test_catalog, lab_tool) | 2/12/0/0/0/0/3/2 | tests/catalog/CMakeLists.txt:48 => catalog.cli_reachability; tests/cli/catalog_reachability.cmake:3 => catalog.cli_reachability; tests/scripts/test_baseline_tool.py:19 => baseline_tool negative; tests/tools/baseline_tool.cpp:186 => baseline tool tests; tests/tools/catalog_tool.cpp:204 => catalog.integration/semantic_diversity/engine_limits (catalog_tool); tests/tools/catalog_tool.cpp:206 => catalog.integration/semantic_diversity/engine_limits (catalog_tool); tests/tools/catalog_tool.cpp:242 => catalog.integration/semantic_diversity/engine_limits (catalog_tool); tests/tools/lab_tool.cpp:173 => catalog.discovery_lab; tests/tools/lab_tool.cpp:182 => catalog.discovery_lab; tests/tools/regression_tool.cpp:432 => regression tool tests; tests/tools/regression_tool.cpp:434 => regression tool tests; tests/tools/regression_tool.cpp:444 => regression tool tests; tests/unit/test_catalog.cpp:76 => test_catalog; tests/unit/test_catalog.cpp:77 => test_catalog |
| docs/cli/schema/studio-envelope.schema.json | 28 | 2026-12-04 | KEEP (core.r6_studio_envelope, cli.r6_studio_*) | 2/1/0/0/0/0/1/11 | tests/cli/CMakeLists.txt:173 => cli.r6_studio_*; tests/cli/studio/core/studio_core_check.cpp:71 => core.r6_studio_*; tests/core/CMakeLists.txt:246 => core.r6_studio_envelope |
| docs/licenses/dependencies.json | 33 | 2026-12-03 | KEEP (sbom.py, src/export/package.cpp:549) | 0/0/1/0/1/0/3/3 | scripts/sbom.py => (no CTest); src/export/package.cpp:549 |
| docs/mcp/tool-registry.schema.json | 47 | 2026-11-30 | KEEP (test_mcp_registry, core.mcp_standalone) | 0/3/0/0/1/0/1/0 | include/midigenesis/mcp/tool_registry.h:3; tests/core_standalone/mcp_check.cpp:46 => core.mcp_standalone; tests/unit/test_mcp_registry.cpp:2 => test_mcp_registry; tests/unit/test_mcp_registry.cpp:92 => test_mcp_registry |
| docs/metrics/metric-registry.json | 3313 | 2026-12-04 | KEEP (generated; cli.analyze_all_metrics, governance.protocol, governance.r6_metric_validity_table, governance.r6_style_band_sources) | 2/4/3/0/0/0/2/2 | scripts/metric_validity_table.py => governance.r6_metric_validity_table; scripts/protocol_check.py => governance.protocol; tests/cli/CMakeLists.txt:63 => cli.analyze_all_metrics; tests/r6/style_bands/check_style_band_sources.py:28 => governance.r6_style_band_sources; tests/r6/style_bands/check_style_band_sources.py:5 => governance.r6_style_band_sources; tests/r6_metric_validity.cmake:10 => governance.r6_metric_validity_table; tests/scripts/analyze_all_check.py:5 => cli.analyze_all_metrics; tests/scripts/test_protocol_check.py:27 |
| docs/metrics/metric-schema-v1.json | 53 | 2026-12-04 | KEEP | 0/0/0/0/0/0/1/1 | - |
| docs/mgl/mgl-1.schema.json | 756 | 2026-12-03 | KEEP (generated; cli.mgl_schema_drift, docs.check) | 1/0/1/0/0/0/2/7 | scripts/docs_check.py => docs.check; tests/mgl/CMakeLists.txt:81 [cli.mgl_schema_drift] => cli.mgl_schema_drift |
| docs/samples/ambient_piano_sketch.mid | 8 | 2026-12-03 | KEEP (docs.check sample hashes) | 0/0/0/0/0/0/3/0 | - |
| docs/samples/cool_jazz_sketch.mid | 10 | 2026-12-03 | KEEP | 0/0/0/0/0/0/4/0 | - |
| docs/samples/folk_waltz_sketch.mid | 8 | 2026-12-03 | KEEP | 0/0/0/0/0/0/3/0 | - |
| docs/samples/morning_canon.mgl | 13 | 2026-12-03 | KEEP | 0/0/0/0/0/0/19/6 | - |
| docs/samples/morning_canon.mid | 2 | 2026-11-30 | KEEP | 0/0/0/0/0/0/5/0 | - |
| docs/samples/samples.json | 90 | 2026-12-03 | KEEP (docs.check) | 0/1/2/0/0/0/3/0 | scripts/docs_check.py => docs.check; tests/scripts/test_docs_check.py:59 => docs.check_negative |

## Directory-level references (break or change silently when files move)

| Reference | What it does | CTest / CI |
|---|---|---|
| scripts/docs_check.py:40 `DOC_DIRS = ["docs/guides","docs/mgl","docs/mcp","docs/catalog","docs/metrics","docs/samples"]`, :41 `DOC_FILES = ["README.md","examples/README.md"]`, :45 GENERATED mgl pages | verified commands, counts, links, sample hashes, removed-model rule; files moved to docs/lab leave this check | `docs.check`, `docs.check_negative` |
| scripts/arch_check.py:108 `docs/architecture/adr`, :135 `docs/architecture/dependency-rules.json` | ADR traceability of dependency rules | `governance.architecture`, `governance.architecture_negative` |
| scripts/guide_facts_check.py:363,386 ADR dirs (`docs/architecture/adr`, `docs/lab/engineering/rounds/round3/adr`), :432 base `docs/guides` | guide fact tables | `docs.guide_ai_composer`, `docs.guide_privacy_security`, `docs.guide_developer_architecture`, `docs.guide_facts_negative` |
| scripts/scope_check.py:21 scans `docs/guides`, `docs/licenses`, `docs/architecture`, `examples`, plus README.md/CLAUDE.md | removed-scope wording | `governance.active_scope` |
| scripts/accessibility_claims_check.py:54 `docs.rglob("*.md")` (skips rounds/archive and fixtures) + README.md | accessibility claims anywhere in docs/ incl. docs/lab | `governance.accessibility_claims` |
| tests/tools/metric_tool.cpp:472 `docs/metrics/<name>` | generated metric pages must equal registry | `core.metric_baseline` |
| tests/tools/catalog_tool.cpp (usage `catalog_tool <docs/catalog dir>`) and tests/catalog/CMakeLists.txt | regenerates strategies.md, fixtures.json, integration.md, semantic-diversity.md, engine-limits.md | `catalog.integration`, `catalog.semantic_diversity`, `catalog.engine_limits`, `catalog.cli_reachability` |
| scripts/round3_guides_check.py (quickstart, professional, workspace-format) | menu paths, keys, cited tests, screenshots | `docs.round3_guide_mg572/573/574`, `docs.round4_guide_mg604` |
| scripts/guide_audit_facts_check.py (song-and-album, troubleshooting, workspace-format anchors) | | `docs.guide_audit_facts` |
| scripts/owner_scripts_check.py:25, owner_walkthrough_check.py:30 (`docs/guides/owner-validation.md`) | | `governance.owner_scripts`, `governance.owner_walkthrough` |
| scripts/final_reconcile.py:109,119,128 (owner-validation, daw-import-checklist, listening-loop) | | `governance.final_reconcile` |
| scripts/song_album_guide_check.py | | `docs.song_album_guide_mg640` |
| tests/r6/claims_docs/check_claims_docs.py:10,39,42 (README status, engines guide) | | `governance.r6_readme_status`, `docs.r6_readme_loopback_wording`, `docs.r6_engines_determinism_scope` |
| cmake/MidiGenesisInstall.cmake:16-17 installs docs/licenses/THIRD_PARTY_NOTICES.md; :73 comment cites workspace-cli.md, song-and-album.md | package contents | install / `check_package.py` |
| src/export/production_midi.cpp:476 writes "see docs/production/daw-import-checklist.md" into every production export | user-visible text | none (but a move breaks the product's pointer) |
| src/cli/main.cpp:520, src/generators/engine_limits.cpp:57,131 name docs/catalog/engine-limits.md | user-visible message | `catalog.engine_limits` |
| **CI** .github/workflows/windows-ci.yml:9-12 and :14-17 `paths-ignore: 'docs/lab/**', 'specs/rp-*/**', '*.md'` | `'*.md'` matches root files only, so docs/guides etc. currently trigger CI; anything moved under docs/lab no longer triggers CI even when a CTest (e.g. governance.owner_scripts) reads it | windows-ci |

No CI workflow names any individual doc file.

## 1. Proposed final layout

Top level (keep): `README.md` (shortened status), `LICENSE`, `CLAUDE.md`, new `CONTRIBUTING.md`, new `SECURITY.md`, new `CHANGELOG.md`.

docs/ (keep, user and developer reference):
- `docs/README.md` (index, rewritten)
- `docs/guides/` user guides: quickstart, tutorial, ai-composer, professional, song-and-album, api-mcp-setup, provider-operations, provider-privacy-notice, privacy-security, workspace-cli, workspace-format, engines, genre-profiles, arrangement-templates, generator-browser, generator-pipelines, prompt-aliases, campaigns, instrument-preview, visual-bridge, daw-compatibility, troubleshooting, pairwise-judge, composer-session (or merged into ai-composer); developer guides: build, developer-architecture (+ boundaries merged), regression-library
- `docs/architecture/` adr/0001-0008, dependency-rules.json (ideally also the Round 3 ADR from docs/lab/engineering/rounds/round3/adr renumbered as 0009)
- `docs/mgl/`, `docs/mcp/`, `docs/metrics/`, `docs/cli/`, `docs/samples/`, `docs/licenses/`, `docs/production/` unchanged
- `docs/catalog/` README, strategies.md, engine-limits.md, fixtures.json; `docs/evolution/mutation-catalog.md` (optionally into docs/catalog/)
- `examples/README.md`; tests/r6/**/*.md stay as test data

docs/lab (existing subfolders): `README.md`, `cookbook/`, `cycles/`, `eng-support/`, `engineering/` (README, autocreator.md, benchmarks/, licenses-review/, metrics-studies/, protocol/, release/, reports/, research/, rounds/{archive,round2..round7}, security/), `ep-pilot/`, `mg621-sentence/`, `p1/`, `paper/`, `params/`, `pdf/`, `prompt-kit/`, `round6/`, `songs/`, `songs2/`, plus loose files (ai-songwriting-agenda.md, engine-cookbook.md, engineering-plan.md, literature-llm-composition.md, mcp-trial.md, pipeline-map.md, production-strategy.md, promoted.json, songwriter-guide.md).

Receiving folders for moves:
- `docs/lab/engineering/design/orchestration/` <- docs/orchestration/* (19)
- `docs/lab/engineering/process/` (new) <- docs/process/speckit.md, docs/guides/regression-and-ci.md
- `docs/lab/engineering/owner/` (new) <- docs/guides/owner-validation.md, docs/guides/listening-loop.md
- `docs/lab/engineering/reports/catalog/` <- docs/catalog/integration.md, semantic-diversity.md (catalog_tool output paths must change)
- `docs/lab/engineering/release/` <- docs/architecture/portability.md
- Out of docs/lab: `docs/lab/engineering/security/security.md` is linked from README L17 as the user security statement; promote a user-facing summary to `SECURITY.md`.

## 2. Missing standard docs

- No CONTRIBUTING.md (README L134-139 has 4 lines; build.md covers build/test; nothing explains the Spec Kit feature flow, `python -I` checks, `ctest -R "^(governance|docs)\."`, the ledger or how to add a feature).
- No CHANGELOG.md (history lives only in the ledger and feature-evidence.md).
- No SECURITY.md (security statement is under docs/lab/engineering/security/).
- No CODE_OF_CONDUCT, issue/PR templates or CODEOWNERS (.github has only workflows/).
- Developer onboarding: build.md + developer-architecture.md cover build and structure; running the checks is in regression-and-ci.md (internal gate procedure); making a feature is only in CLAUDE.md and docs/process/speckit.md.

## 3. Ten most serious inconsistencies in KEEP docs

1. README.md:57 "Rounds 2 to 5 are implemented and gated and Round 6 is active" vs README.md:69 "Round 6 is planned but not active".
2. .autonomy/ledger.json `current` = MG-582 (Round 4, state pass) while README.md:51 and CLAUDE.md:3 say Round 6 MG-644..MG-827 is active; CLAUDE.md:170-171 tells agents to resume from `current`.
3. docs/guides/build.md:51 "That preset has not been run in CI yet (MG-008 is blocked)"; the ledger has only MG-010 and MG-135 blocked (README.md:58 agrees with the ledger).
4. docs/guides/build.md:53 "100% tests passed out of 43" vs today's suite of about 1240 tests (commit 788d5f14: "full Release 1239/1240").
5. docs/guides/build.md:13-17 a duplicated prerequisites fragment: Qt row twice and Python "optional" (L14) vs "required for packaging" (L17).
6. docs/guides/song-and-album.md:250 "These Round 5 features are still in progress on 2026-12-03" (MG-633, 636, 637, 638, 641): all are pass in the ledger.
7. docs/guides/quickstart.md:158 "Screenshot pending (MG-609)"; MG-609 is pass.
8. docs/production/daw-import-checklist.md:5-6 says the import is pending until `.autonomy/evidence/MG-295/daw-import-record.json` exists; that file exists, and README.md:72 / daw-compatibility.md:16 report the REAPER import as observed (src/export/production_midi.cpp:474 still writes "pending human validation").
9. ADR numbering: docs/architecture/adr/0001-qt-free-network-free-core.md and docs/lab/engineering/rounds/round3/adr/0001-workspace.md both are "ADR 0001"; guide_facts_check reads both dirs, developer-architecture.md "ADR index" (L144) has to disambiguate.
10. CLAUDE.md:111 "at most 20 strict tools" per role vs code `kMaxRoleTools = 16` (include/midigenesis/orchestration/role_tools.h:26) and ai-composer.md:297. Also minor: README.md:138 `python scripts/feature_evidence.py` vs CLAUDE.md:5 `python -I scripts/feature_evidence.py`; CLAUDE.md:124 and build.md:149 still give `windows-msvc-core-debug` as the core proof while gates use the Release core; engines.md:100 "Round 2 uses ..." and developer-architecture.md:3 "in Round 3" date the text.


## Appendix: every inbound reference line (by area)

### CLAUDE.md

- scripts (7):
  - `scripts/handoff_check.py:9:  H3 "## One-shot prompt for the next session" has a fenced block naming CLAUDE.md, the ledger and the checkpoint,`
  - `scripts/handoff_check.py:62:PROMPT_NAMES = ("CLAUDE.md", ".autonomy/ledger.json", ".autonomy/checkpoints/")`
  - `scripts/handoff_check.py:409:        ("prompt with attribution", "H3", lambda r: edit(r, HANDOFF, "Read CLAUDE.md", "Co-" + "Authored-" + "By: x\nRead CLAUDE.md")),`
  - `scripts/round5_handoff_check.py:52:PROMPT_NAMES = ("CLAUDE.md", ".autonomy/ledger.json", "docs/lab/engineering/rounds/round5/round5-plan.md")`
  - `scripts/round5_handoff_check.py:257:Read CLAUDE.md, .autonomy/ledger.json and docs/lab/engineering/rounds/round5/round5-plan.md.`
  - `scripts/scope_check.py:22:INCLUDE_FILES = ["README.md", "CLAUDE.md", "CMakeLists.txt", "CMakePresets.json"]`
  - `scripts/scope_check.py:30:    "CLAUDE.md": "states the removal rule for agents",`
- docs/other (1):
  - `.specify/memory/constitution.md:92:the plan's complexity tracking. Runtime guidance for agents lives in 'CLAUDE.md'; the execution`
- lab (54):
  - `docs/lab/eng-support/claims-code-delta.md:57:Round 4 pending". Code (ledger and CLAUDE.md on 1e7fa694): 611 records (MG-611), Round 5 MG-612..643 is active and 28 of 32 pass. Fix: update the`
  - `docs/lab/eng-support/process-friction.md:13:- Lower bounds: usage-limit stops are recorded only in a CLAUDE.md lesson ('e0efad1c'), not in the ledger.`
  - `docs/lab/eng-support/process-friction.md:36:| Usage-limit interruption | 0 in the ledger; at least 3 agents restarted (lower bound) | CLAUDE.md lesson 'e0efad1c' |`
  - `docs/lab/eng-support/process-friction.md:115:- Acceptance criteria: the script exits non-zero on a branch that edits a gated 'specs/*/spec.md' (replay on 'f1176d624e^' must fail) or that leaves an unt`
  - `docs/lab/eng-support/rp173-data.json:14043:   "text": "The Resume section MUST hold a fenced block with the resume commands, including the Round 5 handoff checker; the one-shot prompt MUST name CLAUDE`
  - `docs/lab/eng-support/source-register-validator-spec.md:42:Id allocation note: 4 of the 7 remaining conflicts are two branches taking the same next free id. Agents should merge main immediately before `
  - `docs/lab/eng-support/source-register-validator-spec.md:67:Text mentions in 511 files at origin/main (the readers above plus historic specs, Round 3/4 research notes, the source-register.md header link`
  - `docs/lab/eng-support/tools/rp167_mine.py:344:    # ---- lessons (CLAUDE.md commits that added each lesson)`
  - `docs/lab/eng-support/tools/rp167_mine.py:350:        _, o = git("log", rev, "--format=%h %cI", "-S", needle, "--", "CLAUDE.md")`
  - `docs/lab/engineering/autocreator.md:41:These rules carry over from the archived plans and 'CLAUDE.md'; the archived sections hold the full text.`
  - `docs/lab/engineering/autocreator.md:938:**Dependency:** MG-684, MG-685, MG-696, MG-688, MG-686, MG-689, MG-690, MG-691, MG-697, MG-731, MG-651, MG-652. **Spec slug:** mg-732-cli-gui-service-seam-parit`
  - `docs/lab/engineering/research/research.md:9:README at baseline documents 292 strategies, 52 genre profiles, 126 MGL constructs, 110 metrics, 69 MCP tools, Windows x64/Qt6 studio and Qt-free/network-fr`
  - `docs/lab/engineering/research/research.md:20:Use a separate research/paper worktree/branch or existing dedicated research branch, independent ledger, isolated caches and build/output directories. Neve`
  - `docs/lab/engineering/research/research.md:27:Read CLAUDE.md research-lead rules, docs/lab/engineering/research/research.md and docs/lab/paper/*, README, autocreator, architecture ADRs, MGL, orchestrat`
  - `docs/lab/engineering/rounds/archive/autocreator-round1.md:45:CLAUDE.md`
  - `docs/lab/engineering/rounds/archive/autocreator-round1.md:2430:Open the local MidiGenesis checkout in Claude Code desktop, select a capable coding model and high reasoning effort when available; avoid`
  - `docs/lab/engineering/rounds/archive/autocreator-round1.md:2435:You are the lead C++/Qt6 engineering agent for MidiGenesis. Open the existing local Coastrnaut/MidiGenesis checkout and read autocreator.`
  - `docs/lab/engineering/rounds/archive/autocreator-round1.md:2437:Preflight native Windows x64: confirm Visual Studio MSVC, SDK, CMake, matching Qt6 MSVC ABI, Git, available disk and optional GPU/model c`
  - `docs/lab/engineering/rounds/archive/autocreator-round2.md:3096:Open the existing Windows checkout in Claude Code Desktop, use a capable coding model and available reasoning effort, verify workspace, G`
  - `docs/lab/engineering/rounds/archive/autocreator-round2.md:3101:You are the lead engineering and music research agent for the existing MidiGenesis C++20/Qt6 native Windows MSVC repository. Read autocre`
  - `docs/lab/engineering/rounds/archive/autocreator-round3.md:81:P0: research and architecture contracts, workspace migration, durability and stale-update tests, shared orchestration and provider pipeline`
  - `docs/lab/engineering/rounds/archive/autocreator-round3.md:5195:You are the lead C++20/Qt6 native Windows MSVC engineering and human-factors agent for MidiGenesis. Read the current repo HEAD, git statu`
  - `docs/lab/engineering/rounds/archive/autocreator-round3.md:5205:Use actual installed SpecKit skills, bind with python -I scripts/speckit_feature.py MG-XXX and invoke all eight prompts for each feature `
  - `docs/lab/engineering/rounds/archive/autocreator-round4.md:38:These rules carry over from the archived plans and 'CLAUDE.md'; the archived sections hold the full text.`
  - `docs/lab/engineering/rounds/archive/autocreator-round4.md:166:**Dependency:** MG-584. **Spec slug:** mg-585-online-offer-default-policy. **Scope:** Owner amendment 2026-12-01: the app offers AI genera`
  - `docs/lab/engineering/rounds/archive/autocreator-round4.md:169:/speckit-specify MG-585 Online-offer default policy: Owner amendment 2026-12-01: the app offers AI generation first and connects only afte`
  - `docs/lab/engineering/rounds/archive/autocreator-round4.md:171:/speckit-plan MG-585: Inspect current implementation and research references; design Owner amendment 2026-12-01: the app offers AI generat`
  - `docs/lab/engineering/rounds/archive/autocreator-round4.md:173:/speckit-tasks MG-585: Produce ordered test-first tasks for Owner amendment 2026-12-01: the app offers AI generation first and connects on`
  - `docs/lab/engineering/rounds/archive/autocreator-round4.md:175:/speckit-implement MG-585: Execute scoped work for Owner amendment 2026-12-01: the app offers AI generation first and connects only after `
  - `docs/lab/engineering/rounds/archive/autocreator-round5.md:36:These rules carry over from the archived plans and 'CLAUDE.md'; the archived sections hold the full text.`
  - `docs/lab/engineering/rounds/round3/handoff.md:50:You are the lead agent for MidiGenesis (native Windows x64, C++20, MSVC, CMake presets, Qt 6 Widgets). Read CLAUDE.md,`
  - `docs/lab/engineering/rounds/round3/research/mg-581-handoff-and-next-steps.md:5:the MG-568 failure register; the MG-570 CI verification; the MG-571, MG-579 and MG-580 outputs; the CLAUDE.md resume`
  - `docs/lab/engineering/rounds/round3/research/mg-581-handoff-and-next-steps.md:13:| Resume block plus one-shot prompt without attribution | CLAUDE.md resume procedure; no-attribution rule | prose instru`
  - `docs/lab/engineering/rounds/round4/handoff.md:76:You are the lead agent for MidiGenesis (native Windows x64, C++20, MSVC, CMake presets, Qt 6 Widgets). Read CLAUDE.md,`
  - `docs/lab/engineering/rounds/round4/ledger-append.json:97:      "scope": "Owner amendment 2026-12-01: the app offers AI generation first and connects only after the person accepts and consents; visible`
  - `docs/lab/engineering/rounds/round4/research/mg-589-local-model-auto-detect.md:13:| No probe before acceptance | CLAUDE.md owner amendment (Round 4, MG-585) | probing at launch "because it is local" | `
  - `docs/lab/engineering/rounds/round4/research/mg-590-connection-status-and-fallback.md:11:| Retry = one check of the same provider, never a resend | CLAUDE.md (no automatic resend of uncertain requests,`
  - `docs/lab/engineering/rounds/round4/research/mg-591-key-and-account-management.md:12:| Key only in the credential store; password echo; cleared input; redaction with the key | CLAUDE.md (secure Windows`
  - `docs/lab/engineering/rounds/round4/research/onboarding-and-ia.md:189:- OD-R4-1 versus the current offline-default rule (CLAUDE.md and the constitution): offering AI first is compatible`
  - `docs/lab/engineering/rounds/round4/round4-plan.md:93:**Dependency:** MG-584. **Spec slug:** mg-585-online-offer-default-policy. **Scope:** Owner amendment 2026-12-01: the app offers AI generation firs`
  - `docs/lab/engineering/rounds/round4/round4-plan.md:96:/speckit-specify MG-585 Online-offer default policy: Owner amendment 2026-12-01: the app offers AI generation first and connects only after the per`
  - `docs/lab/engineering/rounds/round4/round4-plan.md:98:/speckit-plan MG-585: Inspect current implementation and research references; design Owner amendment 2026-12-01: the app offers AI generation first`
  - `docs/lab/engineering/rounds/round4/round4-plan.md:100:/speckit-tasks MG-585: Produce ordered test-first tasks for Owner amendment 2026-12-01: the app offers AI generation first and connects only after`
  - `docs/lab/engineering/rounds/round4/round4-plan.md:102:/speckit-implement MG-585: Execute scoped work for Owner amendment 2026-12-01: the app offers AI generation first and connects only after the pers`
  - `docs/lab/engineering/rounds/round5/handoff.md:131:You are the lead agent for MidiGenesis (native Windows x64, C++20, MSVC, CMake presets, Qt 6 Widgets). Read CLAUDE.md,`
  - `docs/lab/engineering/rounds/round6/bootstrap-dry-run.md:4:Round 6 active: the repository ledger, 'docs/lab/engineering/autocreator.md' and CLAUDE.md are unchanged.`
  - `docs/lab/engineering/rounds/round6/bootstrap-dry-run.md:99:7. CLAUDE.md "Authoritative scope" line: 'docs/lab/engineering/autocreator.md' (827 cumulative; Round 6`
  - `docs/lab/engineering/rounds/round6/ledger-append.json:3368:      "scope": "Parity is checked at the seam both routes share, the one Song Workspace Service (CLAUDE.md Round 3 rule), not by GUI automati`
  - `docs/lab/engineering/rounds/round6/round6-plan.md:657:**Dependency:** MG-684, MG-685, MG-696, MG-688, MG-686, MG-689, MG-690, MG-691, MG-697, MG-731, MG-651, MG-652. **Spec slug:** mg-732-cli-gui-serv`
  - `docs/lab/paper/archive/reread-audit/reread-C10.json:1853:   "gap": "not checked; per-role curated tool subsets exist per CLAUDE.md, per-task narrowing not checked",`
  - `docs/lab/paper/evidence/literature/C11.json:637:     "response": "Bears because MidiGenesis admits approved OpenAI-compatible HTTPS endpoints (CLAUDE.md offline rule). Verified: OpenAlex W7165658646, sha256 29049a7a,`
  - `docs/lab/round6/ledger-proposal.json:3712:      "scope": "Parity is checked at the seam both routes share, the one Song Workspace Service (CLAUDE.md Round 3 rule), not by GUI automation (lead decision`
  - `docs/lab/round6/prompts.md:5121:/speckit-plan {mg_id} (R6-071), preamble S3. Design: Parity is checked at the seam both routes share, the one Song Workspace Service (CLAUDE.md Round 3 rule), not by GU`
  - `docs/lab/round6/tools/blocks/a0_studio_cli.py:505:  "Parity is checked at the seam both routes share, the one Song Workspace Service (CLAUDE.md Round 3 rule), not by "`

### README.md

- tests (11):
  - `tests/fixtures/r6/manifest.json:10:    "statement": "The briefs and songs were written for MidiGenesis by a Claude Code agent session (MG-659, R6-004); they are LLM-written plans, and every experiment`
  - `tests/r6/claims_docs/check_claims_docs.py:39:README = "README.md"`
  - `tests/r6/fixture_manifest/check_fixture_manifest.py:61:                  "lyrics or text and no artist imitation; provenance per file in README.md."),`
  - `tests/scripts/test_docs_check.py:81:    write(root, "README.md", CLEAN_README.replace("{n}", str(strategy_count(exe))))`
  - `tests/scripts/test_docs_check.py:108:            ("DRIFT", "examples", lambda r: edit(r, "README.md", "wrote a.mid bars=4", "wrote a.mid bars=5")),`
  - `tests/scripts/test_docs_check.py:109:            ("EXIT", "examples", lambda r: edit(r, "README.md", "[exit 3]", "[exit 0]")),`
  - `tests/scripts/test_docs_check.py:110:            ("FOREIGN", "examples", lambda r: edit(r, "README.md", "$ midigenesis validate a.mid", "$ cmd /c echo hi")),`
  - `tests/scripts/test_docs_check.py:111:            ("COUNT", "counts", lambda r: edit(r, "README.md", "-->", "-->1")),`
  - `tests/scripts/test_docs_check.py:112:            ("COUNT-KIND", "counts", lambda r: edit(r, "README.md", "count:strategies", "count:widgets")),`
  - `tests/scripts/test_docs_check.py:116:            ("ANCHOR", "links", lambda r: edit(r, "README.md", "#second-heading", "#third-heading")),`
  - `tests/scripts/test_release_readiness.py:61:    (dst / "README.md").write_text("fixture\n", encoding="utf-8", newline="\n")`
- scripts (15):
  - `scripts/accessibility_claims_check.py:7:Scans every Markdown file under docs/ (except docs/lab/engineering/rounds/archive/ and fixture folders), README.md, the specs of the`
  - `scripts/accessibility_claims_check.py:60:    if (root / "README.md").is_file():`
  - `scripts/accessibility_claims_check.py:61:        yield root / "README.md", "md"`
  - `scripts/accessibility_claims_check.py:91:        "doc conforms": ("README.md", "MidiGenesis conforms to WCAG.\n"),`
  - `scripts/docs_check.py:41:DOC_FILES = ["README.md", "examples/README.md"]`
  - `scripts/evaluation_protocol_check.py:6:Reads docs/lab/engineering/rounds/round3/evaluation/protocol.md, every docs/lab/engineering/rounds/round3/evaluation/records/*.md except README.md, and`
  - `scripts/evaluation_protocol_check.py:272:        records = sorted(p for p in rec_dir.glob("*.md") if p.name != "README.md")`
  - `scripts/release_docs_check.py:6:Checks docs/lab/engineering/release/packaging.md and README.md against the build files, the ledger and the owner scripts:`
  - `scripts/release_docs_check.py:34:README = "README.md"`
  - `scripts/scope_check.py:22:INCLUDE_FILES = ["README.md", "CLAUDE.md", "CMakeLists.txt", "CMakePresets.json"]`
  - `scripts/screenshot_inventory.py:13:      when they fit, else a representative set). MG-609 also writes a README.md template when none exists.`
  - `scripts/screenshot_inventory.py:408:        if not (ev / "README.md").exists():`
  - `scripts/screenshot_inventory.py:409:            (ev / "README.md").write_text(README_609, encoding="utf-8")`
  - `scripts/screenshot_inventory.py:507:    readme = d / "README.md"`
  - `scripts/screenshot_inventory.py:509:        errs.append("README.md missing")`
- docs/other (1):
  - `docs/guides/daw-compatibility.md:20:'.autonomy/evidence/MG-104/reaper-20261201T2020Z/' (version 1, first run). Each holds README.md, reports/ and`
- lab (33):
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:4:Docs read in full: README.md, docs/guides/quickstart.md, tutorial.md, troubleshooting.md, song-and-album.md,`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:117:- Reproduction (trace): README.md status paragraph "Rounds 2 to 5 are implemented and gated and Round 6 is active" versus table row "Not yet started |`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:120:- Location: README.md, "Not done or not verified" table, first row`
  - `docs/lab/eng-support/claims-code-delta.md:38:Code: the registry has 118 ('README.md:24', 'docs/metrics/README.md:5'); 'analyze' emits 47 ('src/cli/main.cpp:208-226').`
  - `docs/lab/eng-support/claims-code-delta.md:42:presets". Code: 'docs/mgl/coverage-matrix.md:3' lists 129 constructs; 'README.md:21' and 'docs/catalog/README.md:5'`
  - `docs/lab/eng-support/claims-code-delta.md:56:**N6. README round status is stale** (user-visible). Claim: 'README.md:48-52,63' "Round 4 plan ... 610 cumulative ...`
  - `docs/lab/eng-support/claims-code-delta.md:65:**N8. Loopback probe on opening AI settings** (user-visible, wording). Claim: 'README.md:13-14' "networking is off`
  - `docs/lab/eng-support/rp167-data.json:1069:     "README.md",`
  - `docs/lab/engineering/autocreator.md:334:**Dependency:** MG-644. **Spec slug:** mg-650-claims-code-alignment-readme-guides-and-spec-tex. **Scope:** Align four user-facing statements with the code, each`
  - `docs/lab/engineering/autocreator.md:1628:**Dependency:** MG-770, MG-771, MG-772, MG-773, MG-774, MG-775, MG-777, MG-778, MG-779, MG-780, MG-781, MG-782, MG-783, MG-784, MG-785, MG-662, MG-786, MG-790,`
  - `docs/lab/engineering/protocol/human-study/status.json:10:    "information sheet, consent text, instructions, questionnaire and usability questionnaire (README.md)",`
  - `docs/lab/engineering/rounds/archive/autocreator-round1.md:47:README.md`
  - `docs/lab/engineering/rounds/round4/screenshots.md:65:Step 3 writes 'manifest.json' and a 'README.md' template into the evidence folder. Edit the README to record how the`
  - `docs/lab/engineering/rounds/round6/id-map.json:162:        "README.md",`
  - `docs/lab/engineering/rounds/round6/ledger-append.json:235:      "scope": "Align four user-facing statements with the code, each with a check: (1) README.md:48-52 and :63 still describe Round 4 as pend`
  - `docs/lab/engineering/rounds/round6/ledger-append.json:253:        "R6 proposal files: [\"README.md\",\"docs/guides/engines.md\",\"specs/215-mg-215-genre-specialist/spec.md\",\"tests/r6/claims_docs/\"]`
  - `docs/lab/engineering/rounds/round6/ledger-append.json:7394:      "scope": "The final step of the Round 6 deliverable, the Paper v2 evidence pack (lead decision D1): 'python -I scripts/r6/pipeline/rele`
  - `docs/lab/engineering/rounds/round6/ledger-append.json:7395:      "acceptance": "The release manifest lists every registered entry with weight, family, raw and adjusted p and a result or a 'not_run' re`
  - `docs/lab/engineering/rounds/round6/round6-plan.md:53:**Dependency:** MG-644. **Spec slug:** mg-650-claims-code-alignment-readme-guides-and-spec-tex. **Scope:** Align four user-facing statements with t`
  - `docs/lab/engineering/rounds/round6/round6-plan.md:1347:**Dependency:** MG-770, MG-771, MG-772, MG-773, MG-774, MG-775, MG-777, MG-778, MG-779, MG-780, MG-781, MG-782, MG-783, MG-784, MG-785, MG-662, M`
  - `docs/lab/round6/ledger-proposal.json:4349:      "scope": "The final step of the Round 6 deliverable, the Paper v2 evidence pack (lead decision D1): 'python -I scripts/r6/pipeline/release.py' runs the `
  - `docs/lab/round6/ledger-proposal.json:4350:      "acceptance": "The release manifest lists every registered entry with weight, family, raw and adjusted p and a result or a 'not_run' reason; the content`
  - `docs/lab/round6/ledger-proposal.json:9607:      "scope": "Align four user-facing statements with the code, each with a check: (1) README.md:48-52 and :63 still describe Round 4 as pending with 610 rec`
  - `docs/lab/round6/ledger-proposal.json:9635:        "README.md",`
  - `docs/lab/round6/prompts.md:6039:Acceptance scenarios: The release manifest lists every registered entry with weight, family, raw and adjusted p and a result or a 'not_run' reason; the content root has`
  - `docs/lab/round6/prompts.md:6057:/speckit-plan {mg_id} (R6-090), preamble S3. Design: The final step of the Round 6 deliverable, the Paper v2 evidence pack (lead decision D1): 'python -I scripts/r6/pip`
  - `docs/lab/round6/prompts.md:14280:/speckit-plan {mg_id} (R6-247), preamble S3. Design: Align four user-facing statements with the code, each with a check: (1) README.md:48-52 and :63 still describe Rou`
  - `docs/lab/round6/prompts.md:14281:Files: README.md, docs/guides/engines.md, specs/215-mg-215-genre-specialist/spec.md, tests/r6/claims_docs/. Boundary (P2): no src/ code (scripts, tests and docs only).`
  - `docs/lab/round6/tools/blocks/a11_claims_alignment.py:30:  ["README.md", "docs/guides/engines.md", "specs/215-mg-215-genre-specialist/spec.md", "tests/r6/claims_docs/"],`
  - `docs/lab/round6/tools/blocks/a11_claims_alignment.py:31:  "Align four user-facing statements with the code, each with a check: (1) README.md:48-52 and :63 still describe "`
  - `docs/lab/round6/tools/blocks/a11_claims_alignment.py:33:  "compares the README round name and record count with .autonomy/ledger.json (RP-168 N6); (2) README.md:13-14 says "`
  - `docs/lab/round6/tools/blocks/a1_evidence_pipeline.py:560:  "cli.md and README.md. It depends on every experiment feature of the round, so it runs only after each entry has a "`
  - `docs/lab/round6/tools/blocks/a1_evidence_pipeline.py:569:  "registered primaries and a not_run member enters its family with p = 1; README.md links the claim table, reproduce.py and the CLI reference;`

### docs/README.md

- docs/other (2):
  - `README.md:113:| [Documentation index](docs/README.md) | What docs/ holds; plans, round records, release and security records are in docs/lab/engineering |`
  - `docs/guides/daw-compatibility.md:20:'.autonomy/evidence/MG-104/reaper-20261201T2020Z/' (version 1, first run). Each holds README.md, reports/ and`
- lab (29):
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:265:Missing docs a user would need: a single "Start here" page for a person who has not built software (today README, docs/README.md, quickstart.md and tu`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:4:Docs read in full: README.md, docs/guides/quickstart.md, tutorial.md, troubleshooting.md, song-and-album.md,`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:117:- Reproduction (trace): README.md status paragraph "Rounds 2 to 5 are implemented and gated and Round 6 is active" versus table row "Not yet started |`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:120:- Location: README.md, "Not done or not verified" table, first row`
  - `docs/lab/eng-support/claims-code-delta.md:38:Code: the registry has 118 ('README.md:24', 'docs/metrics/README.md:5'); 'analyze' emits 47 ('src/cli/main.cpp:208-226').`
  - `docs/lab/eng-support/claims-code-delta.md:42:presets". Code: 'docs/mgl/coverage-matrix.md:3' lists 129 constructs; 'README.md:21' and 'docs/catalog/README.md:5'`
  - `docs/lab/eng-support/claims-code-delta.md:56:**N6. README round status is stale** (user-visible). Claim: 'README.md:48-52,63' "Round 4 plan ... 610 cumulative ...`
  - `docs/lab/eng-support/claims-code-delta.md:65:**N8. Loopback probe on opening AI settings** (user-visible, wording). Claim: 'README.md:13-14' "networking is off`
  - `docs/lab/engineering/README.md:6:who use or build MidiGenesis stays in [docs/](../../README.md).`
  - `docs/lab/engineering/autocreator.md:334:**Dependency:** MG-644. **Spec slug:** mg-650-claims-code-alignment-readme-guides-and-spec-tex. **Scope:** Align four user-facing statements with the code, each`
  - `docs/lab/engineering/autocreator.md:1628:**Dependency:** MG-770, MG-771, MG-772, MG-773, MG-774, MG-775, MG-777, MG-778, MG-779, MG-780, MG-781, MG-782, MG-783, MG-784, MG-785, MG-662, MG-786, MG-790,`
  - `docs/lab/engineering/protocol/human-study/status.json:10:    "information sheet, consent text, instructions, questionnaire and usability questionnaire (README.md)",`
  - `docs/lab/engineering/rounds/round4/screenshots.md:65:Step 3 writes 'manifest.json' and a 'README.md' template into the evidence folder. Edit the README to record how the`
  - `docs/lab/engineering/rounds/round6/ledger-append.json:235:      "scope": "Align four user-facing statements with the code, each with a check: (1) README.md:48-52 and :63 still describe Round 4 as pend`
  - `docs/lab/engineering/rounds/round6/ledger-append.json:7394:      "scope": "The final step of the Round 6 deliverable, the Paper v2 evidence pack (lead decision D1): 'python -I scripts/r6/pipeline/rele`
  - `docs/lab/engineering/rounds/round6/ledger-append.json:7395:      "acceptance": "The release manifest lists every registered entry with weight, family, raw and adjusted p and a result or a 'not_run' re`
  - `docs/lab/engineering/rounds/round6/round6-plan.md:53:**Dependency:** MG-644. **Spec slug:** mg-650-claims-code-alignment-readme-guides-and-spec-tex. **Scope:** Align four user-facing statements with t`
  - `docs/lab/engineering/rounds/round6/round6-plan.md:1347:**Dependency:** MG-770, MG-771, MG-772, MG-773, MG-774, MG-775, MG-777, MG-778, MG-779, MG-780, MG-781, MG-782, MG-783, MG-784, MG-785, MG-662, M`
  - `docs/lab/round6/ledger-proposal.json:4349:      "scope": "The final step of the Round 6 deliverable, the Paper v2 evidence pack (lead decision D1): 'python -I scripts/r6/pipeline/release.py' runs the `
  - `docs/lab/round6/ledger-proposal.json:4350:      "acceptance": "The release manifest lists every registered entry with weight, family, raw and adjusted p and a result or a 'not_run' reason; the content`
  - `docs/lab/round6/ledger-proposal.json:9607:      "scope": "Align four user-facing statements with the code, each with a check: (1) README.md:48-52 and :63 still describe Round 4 as pending with 610 rec`
  - `docs/lab/round6/prompts.md:6039:Acceptance scenarios: The release manifest lists every registered entry with weight, family, raw and adjusted p and a result or a 'not_run' reason; the content root has`
  - `docs/lab/round6/prompts.md:6057:/speckit-plan {mg_id} (R6-090), preamble S3. Design: The final step of the Round 6 deliverable, the Paper v2 evidence pack (lead decision D1): 'python -I scripts/r6/pip`
  - `docs/lab/round6/prompts.md:14280:/speckit-plan {mg_id} (R6-247), preamble S3. Design: Align four user-facing statements with the code, each with a check: (1) README.md:48-52 and :63 still describe Rou`
  - `docs/lab/round6/prompts.md:14281:Files: README.md, docs/guides/engines.md, specs/215-mg-215-genre-specialist/spec.md, tests/r6/claims_docs/. Boundary (P2): no src/ code (scripts, tests and docs only).`
  - `docs/lab/round6/tools/blocks/a11_claims_alignment.py:31:  "Align four user-facing statements with the code, each with a check: (1) README.md:48-52 and :63 still describe "`
  - `docs/lab/round6/tools/blocks/a11_claims_alignment.py:33:  "compares the README round name and record count with .autonomy/ledger.json (RP-168 N6); (2) README.md:13-14 says "`
  - `docs/lab/round6/tools/blocks/a1_evidence_pipeline.py:560:  "cli.md and README.md. It depends on every experiment feature of the round, so it runs only after each entry has a "`
  - `docs/lab/round6/tools/blocks/a1_evidence_pipeline.py:569:  "registered primaries and a not_run member enters its family with p = 1; README.md links the claim table, reproduce.py and the CLI reference;`

### docs/architecture/adr/0001-qt-free-network-free-core.md

- docs/other (2):
  - `docs/architecture/boundaries.md:54:- [ADR 0001](adr/0001-qt-free-network-free-core.md): the core is Qt-free and network-free.`
  - `docs/guides/developer-architecture.md:148:| ADR 0001 | [Qt-free, network-free core](../architecture/adr/0001-qt-free-network-free-core.md) |`

### docs/architecture/adr/0002-mgl-in-core.md

- docs/other (2):
  - `docs/architecture/boundaries.md:55:- [ADR 0002](adr/0002-mgl-in-core.md): MGL lives in the core.`
  - `docs/guides/developer-architecture.md:149:| ADR 0002 | [MGL in the core](../architecture/adr/0002-mgl-in-core.md) |`

### docs/architecture/adr/0003-orchestration-state-in-core.md

- docs/other (2):
  - `docs/architecture/boundaries.md:56:- [ADR 0003](adr/0003-orchestration-state-in-core.md): orchestration state lives in the core; providers are reached through an interface.`
  - `docs/guides/developer-architecture.md:150:| ADR 0003 | [Orchestration state in the core](../architecture/adr/0003-orchestration-state-in-core.md) |`

### docs/architecture/adr/0004-provider-transport-in-service-layer.md

- docs/other (2):
  - `docs/architecture/boundaries.md:57:- [ADR 0004](adr/0004-provider-transport-in-service-layer.md): provider transport lives in the Qt service layer.`
  - `docs/guides/developer-architecture.md:151:| ADR 0004 | [Provider transport in the service layer](../architecture/adr/0004-provider-transport-in-service-layer.md) |`

### docs/architecture/adr/0005-mcp-tool-service-process.md

- docs/other (2):
  - `docs/architecture/boundaries.md:58:- [ADR 0005](adr/0005-mcp-tool-service-process.md): the MCP tool service is a separate headless process.`
  - `docs/guides/developer-architecture.md:152:| ADR 0005 | [MCP tool service as a separate process](../architecture/adr/0005-mcp-tool-service-process.md) |`

### docs/architecture/adr/0006-cli-and-studio-composition.md

- docs/other (2):
  - `docs/architecture/boundaries.md:59:- [ADR 0006](adr/0006-cli-and-studio-composition.md): the CLI uses the core only; the studio composes all layers.`
  - `docs/guides/developer-architecture.md:153:| ADR 0006 | [Command line and studio composition](../architecture/adr/0006-cli-and-studio-composition.md) |`

### docs/architecture/adr/0007-unified-provider-factory.md

- docs/other (1):
  - `docs/guides/developer-architecture.md:154:| ADR 0007 | [Unified provider factory](../architecture/adr/0007-unified-provider-factory.md) |`

### docs/architecture/adr/0008-workspace-single-authority.md

- docs/other (1):
  - `docs/guides/developer-architecture.md:155:| ADR 0008 | [Workspace single authority and checked boundaries](../architecture/adr/0008-workspace-single-authority.md) |`

### docs/architecture/boundaries.md

- docs/other (3):
  - `docs/README.md:11:| [architecture/](architecture/boundaries.md) | Module boundaries, dependency rules, portability and architecture decision records |`
  - `docs/guides/developer-architecture.md:7:(CTest 'governance.architecture'). The original layer picture is in [boundaries.md](../architecture/boundaries.md).`
  - `docs/guides/developer-architecture.md:168:- [Architecture boundaries](../architecture/boundaries.md) and [edit-path inventory](../lab/engineering/rounds/round3/architecture/edit-paths.md).`

### docs/architecture/portability.md

- lab (1):
  - `docs/lab/engineering/reports/final-report.md:98:- **Platforms:** Windows x64 MSVC is the only built and tested platform. See [portability.md](../../reference/architecture/portability.md).`

### docs/catalog/README.md

- docs/other (4):
  - `README.md:120:| [Strategy catalog](docs/catalog/README.md) | Every strategy and genre profile, with fixtures |`
  - `docs/README.md:12:| [catalog/](catalog/README.md) | Generator strategy catalog, engine limits and fixtures |`
  - `docs/guides/engines.md:13:[docs/catalog/strategies.md](../catalog/strategies.md); the [catalog overview](../catalog/README.md) has worked`
  - `docs/guides/tutorial.md:140:The catalog is described in [the strategy catalog](../catalog/README.md); plans in MGL are covered in the`
- lab (1):
  - `docs/lab/eng-support/claims-code-delta.md:42:presets". Code: 'docs/mgl/coverage-matrix.md:3' lists 129 constructs; 'README.md:21' and 'docs/catalog/README.md:5'`

### docs/catalog/engine-limits.md

- tests (2):
  - `tests/tools/catalog_tool.cpp:16://                                               span; compares docs/catalog/engine-limits.md`
  - `tests/tools/catalog_tool.cpp:842:        if (!fresh) std::fprintf(stderr, "docs/catalog/engine-limits.md is stale: run catalog_tool limits-report <repo root>\n");`
- src (4):
  - `include/midigenesis/generators/engine_limits.h:35:// Ordered fallback engines per role (documented on docs/catalog/engine-limits.md). Each is measured at 1 bar.`
  - `src/cli/main.cpp:520:    // MG-636: measured limits on the catalog fixture (docs/catalog/engine-limits.md describes the probe).`
  - `src/generators/engine_limits.cpp:57:    // Chosen from the measurement on docs/catalog/engine-limits.md: first a conventional engine of the role that works at`
  - `src/generators/engine_limits.cpp:131:           " semitones; docs/catalog/engine-limits.md); lengthen the section, widen the register or choose another engine";`
- docs/other (2):
  - `docs/catalog/README.md:13:| [engine-limits.md](engine-limits.md) | Measured minimum section bars and register span of every engine, and the per-section fallback chains (MG-636, freshness-tested) |`
  - `docs/catalog/README.md:43:measured limits on that fixture ([engine-limits.md](engine-limits.md)); in a whole song a section where the engine`

### docs/catalog/integration.md

- cmake (1):
  - `tests/catalog/CMakeLists.txt:21:# references, docs/catalog/integration.md freshness) and its negative self-test; Qt-free, every preset.`
- tests (3):
  - `tests/tools/catalog_tool.cpp:7://                                               profile references; compares docs/catalog/integration.md; exit 1 on gaps`
  - `tests/tools/catalog_tool.cpp:8://   catalog_tool integration-report <repo root> MG-252: same checks, writes docs/catalog/integration.md`
  - `tests/tools/catalog_tool.cpp:296:    if (!fresh) std::fprintf(stderr, "docs/catalog/integration.md is stale: run catalog_tool integration-report <repo root>\n");`
- docs/other (1):
  - `docs/catalog/README.md:11:| [integration.md](integration.md) | Catalog integration report: metadata, vocabulary, fixture runs, MGL reachability (MG-252, freshness-tested) |`

### docs/catalog/semantic-diversity.md

- cmake (1):
  - `tests/catalog/CMakeLists.txt:27:# instability; docs/catalog/semantic-diversity.md freshness; negative self-test. Qt-free, every preset.`
- tests (2):
  - `tests/tools/catalog_tool.cpp:12://                                               docs/catalog/semantic-diversity.md`
  - `tests/tools/catalog_tool.cpp:685:    if (!fresh) std::fprintf(stderr, "docs/catalog/semantic-diversity.md is stale: run catalog_tool diversity-report <repo root>\n");`
- docs/other (1):
  - `docs/catalog/README.md:12:| [semantic-diversity.md](semantic-diversity.md) | Multi-seed diversity, near-duplicates and coverage matrix (MG-253, freshness-tested) |`

### docs/catalog/strategies.md

- tests (4):
  - `tests/unit/test_mcp_generators.cpp:2:// direct registry run on the catalog fixture input and to docs/catalog/strategies.md), parameter and context validation,`
  - `tests/unit/test_mcp_generators.cpp:57:    std::istringstream in(mgtest::readText(std::string(MG_DOCS_DIR) + "/catalog/strategies.md"));`
  - `tests/unit/test_mcp_generators.cpp:163:            QVERIFY2(fp.rfind(d->second, 0) == 0, (info.id + " differs from docs/catalog/strategies.md").c_str());`
  - `tests/unit/test_mcp_generators.cpp:170:    qInfo("reached %zu strategies; %zu fingerprints also matched docs/catalog/strategies.md", reached, docChecked);`
- docs/other (5):
  - `docs/guides/engines.md:13:[docs/catalog/strategies.md](../catalog/strategies.md); the [catalog overview](../catalog/README.md) has worked`
  - `docs/mcp/protocol.md:182:  seed → identical result; with the catalog fixture context the fingerprint equals 'docs/catalog/strategies.md'.`
  - `docs/catalog/README.md:10:| [strategies.md](strategies.md) | Every strategy with roles, parameters, provenance and fixture hash (generated by 'catalog_tool') |`
  - `docs/catalog/README.md:41:'fixture_sha256' equals the hash in [strategies.md](strategies.md). 'preview' renders it on its own into a MIDI file;`
  - `docs/catalog/engine-limits.md:7:- Input: the catalogue fixture (D minor, 128 BPM, 4/4, i-VI-III-VII, seed 2026, default parameters, the engine's first role and that role's fixture register), the same `
- lab (2):
  - `docs/lab/eng-support/rp167-data.json:1071:     "docs/catalog/strategies.md",`
  - `docs/lab/eng-support/rp173-data.json:8804:   "text": "The generated catalogue document (docs/catalog/strategies.md) MUST list the new parameters, and the MGL reference MUST describe 'chord_snap', 'den`

### docs/cli/studio-cli.md

- cmake (1):
  - `tests/core/CMakeLists.txt:250:add_test(NAME core.r6_exit_table_unified COMMAND mg_core_tests r6_studio_core_check exit_table "${PROJECT_SOURCE_DIR}/docs/cli/studio-cli.md")`
- tests (1):
  - `tests/cli/studio/core/studio_core_check.cpp:7://   r6_studio_core_check exit_table  <docs/cli/studio-cli.md>`
- src (2):
  - `src/cli/studio_core.cpp:304:         "10 provider failure (see docs/cli/studio-cli.md)\n";`
  - `src/cli/studio_core.h:2:// Studio command family 'mg.studio.cli/1' (MG-662, R6-061). Contract: docs/cli/studio-cli.md and`
- docs/other (1):
  - `docs/guides/workspace-cli.md:205:[the studio command line guide](../cli/studio-cli.md).`
- lab (10):
  - `docs/lab/engineering/rounds/round6/id-map.json:438:        "docs/cli/studio-cli.md",`
  - `docs/lab/engineering/rounds/round6/id-map.json:450:        "docs/cli/studio-cli.md",`
  - `docs/lab/engineering/rounds/round6/ledger-append.json:692:        "R6 proposal evidence_expected: [\"docs/cli/studio-cli.md\",\"cli.r6_studio_deterministic transcript\",\".autonomy/evidence/<MG>/studi`
  - `docs/lab/engineering/rounds/round6/ledger-append.json:693:        "R6 proposal files: [\"src/cli/studio_core.cpp\",\"src/cli/studio_core.h\",\"src/cli/studio_sources.cmake\",\"src/cli_ws/studio_host.c`
  - `docs/lab/round6/ledger-proposal.json:3243:        "docs/cli/studio-cli.md",`
  - `docs/lab/round6/ledger-proposal.json:3255:        "docs/cli/studio-cli.md",`
  - `docs/lab/round6/prompts.md:4337:Files: src/cli/studio_core.cpp, src/cli/studio_core.h, src/cli/studio_sources.cmake, src/cli_ws/studio_host.cpp, src/cli_ws/CMakeLists.txt, src/cli/studio_core_host_mai`
  - `docs/lab/round6/prompts.md:4340:Deliverables: docs/cli/studio-cli.md. Evidence: cli.r6_studio_deterministic transcript, .autonomy/evidence/{mg_id}/studio-core-link-check.txt.`
  - `docs/lab/round6/tools/blocks/a0_studio_cli.py:88:   "src/cli_ws/CMakeLists.txt", "src/cli/studio_core_host_main.cpp", "src/CMakeLists.txt", "docs/cli/studio-cli.md", "docs/cli/schema/studio-envelope.s`
  - `docs/lab/round6/tools/blocks/a0_studio_cli.py:123:  ["docs/cli/studio-cli.md", "cli.r6_studio_deterministic transcript", ".autonomy/evidence/<MG>/studio-core-link-check.txt"],`

### docs/evolution/mutation-catalog.md

- src (1):
  - `src/evolution/mutation_catalog.cpp:1:// MG-277 mutation catalog: 66 named operators with exact postconditions (see docs/evolution/mutation-catalog.md).`
- docs/other (1):
  - `docs/README.md:16:| [evolution/](evolution/mutation-catalog.md) | Mutation operators used by evolutionary search |`
- lab (1):
  - `docs/lab/engineering/research/round2-musical-intelligence.md:112:- **MG-277 Mutation catalog:** 66 named operators (motif 19, rhythm 15, harmony 11, arrangement 7, expression 14) next to the 6 frozen `

### docs/guides/ai-composer.md

- scripts (3):
  - `scripts/guide_facts_check.py:40:        "path": "docs/guides/ai-composer.md",`
  - `scripts/online_offer_docs_check.py:32:    "docs/guides/ai-composer.md": [`
  - `scripts/release_docs_check.py:58:                "docs/guides/professional.md", "docs/guides/ai-composer.md", "docs/guides/privacy-security.md",`
- docs/other (7):
  - `README.md:41:  [AI composer](docs/guides/ai-composer.md), [privacy and security](docs/guides/privacy-security.md),`
  - `docs/guides/composer-session.md:7:[AI composer guide](ai-composer.md).`
  - `docs/guides/developer-architecture.md:169:- [AI composer guide](ai-composer.md) and [privacy and security guide](privacy-security.md).`
  - `docs/guides/privacy-security.md:203:- [AI composer guide](ai-composer.md): local or cloud, modes, what is saved and when.`
  - `docs/guides/provider-operations.md:11:[AI composer guide](ai-composer.md) first.`
  - `docs/guides/quickstart.md:195:- [AI composer guide](ai-composer.md): modes, roles and providers, consent, cost, what is saved and interrupted work.`
  - `docs/guides/song-and-album.md:307:- [Quickstart](quickstart.md), [AI composer guide](ai-composer.md), [MGL guide](../mgl/README.md),`
- lab (2):
  - `docs/lab/eng-support/claims-code-delta.md:47:cap ('docs/guides/ai-composer.md:297,300'). Fix: say "at most 16 per role (20 per request)". Acceptance: the text`
  - `docs/lab/round6/paper-code-mismatches.md:115:    'critique-iteration.md', 'docs/guides/ai-composer.md', header comments): seeded regeneration, not located repair;`

### docs/guides/api-mcp-setup.md

- docs/other (6):
  - `README.md:30:  replay apply ([API and MCP setup](docs/guides/api-mcp-setup.md)). A real local-model run is recorded (MG-128).`
  - `README.md:118:| [API and MCP setup](docs/guides/api-mcp-setup.md) | Claude and local model providers; registering the MCP server in a host |`
  - `docs/mgl/README.md:168:- The MCP server exposes 'mgl.validate', 'mgl.lint' and 'mgl.format' and the transactional edit tools ([API and MCP setup](../guides/api-mcp-setup.md)).`
  - `docs/guides/ai-composer.md:269:- [API and MCP setup](api-mcp-setup.md): enabling providers and the MCP tool server.`
  - `docs/guides/engines.md:101:[API and MCP setup](api-mcp-setup.md) and [provider operations](provider-operations.md).`
  - `docs/guides/engines.md:113:- **MCP.** The 'midigenesis_mcp' server lets an MCP host call MidiGenesis tools directly ([API and MCP setup](api-mcp-setup.md)).`
- lab (7):
  - `docs/lab/eng-support/bug-audit/area-6-cli-mcp.md:221:- docs/guides/api-mcp-setup.md covers only midigenesis_mcp; midigenesis_ws_mcp (its flags, '--grant-propose', '--grant-merge') is only in workspace`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:100:- Location: docs/guides/api-mcp-setup.md:43`
  - `docs/lab/engineering/licenses-review/distribution-claims.json:189:      "evidence": ["docs/guides/provider-operations.md", "docs/guides/api-mcp-setup.md", "docs/lab/engineering/research/source-registe`
  - `docs/lab/engineering/rounds/round3/research/provider-privacy-review.md:48:   'docs/guides/api-mcp-setup.md') with the sources and listed every difference as a follow-up.`
  - `docs/lab/engineering/rounds/round3/research/provider-privacy-review.md:80:   scope by the privacy guide feature. 'docs/guides/api-mcp-setup.md' has no blanket wording.`
  - `docs/lab/engineering/rounds/round3/research/provider-privacy-review.md:91:| F5 | Link the notice from the provider operations and API/MCP setup guides | docs/guides/provider-operations.md, docs/guides`
  - `docs/lab/paper/baseline.md:63:**MCP discrepancy.** README and 'docs/guides/api-mcp-setup.md' say 69; the generated 'docs/mcp/tool-catalog.md' and the`

### docs/guides/arrangement-templates.md

- tests (2):
  - `tests/unit/test_arrangement_templates.cpp:353:        std::ifstream in(std::string(MG_FIXTURE_DIR) + "/../../docs/guides/arrangement-templates.md");`
  - `tests/unit/test_arrangement_templates.cpp:354:        QVERIFY2(in.good(), "docs/guides/arrangement-templates.md missing");`
- docs/other (1):
  - `docs/guides/engines.md:70:'"lead": "contour_arch"'. [Arrangement templates](arrangement-templates.md) describe the section forms.`
- lab (1):
  - `docs/lab/engineering/research/round2-musical-intelligence.md:164:'docs/guides/arrangement-templates.md'). Durations are computed (bars x metre / tempo) and must fall inside the`

### docs/guides/build.md

- docs/other (6):
  - `README.md:79:Full walkthrough: [build guide](docs/guides/build.md). You need Visual Studio 2026 (or 2022) with the C++ workload,`
  - `README.md:114:| [Build and install](docs/guides/build.md) | Fresh Windows 11 setup, presets, tests, install, ZIP package |`
  - `docs/guides/developer-architecture.md:170:- [Build guide](build.md) and [workspace command line](workspace-cli.md).`
  - `docs/guides/quickstart.md:16:[build guide](build.md)). Anytime: **Help > Keyboard reference** (<kbd>F1</kbd>) lists every key,`
  - `docs/guides/troubleshooting.md:40:  ('cmake --install ...', see the [build guide](build.md#5-install-and-package)).`
  - `docs/guides/tutorial.md:3:This tutorial assumes a Release build ([build guide](build.md)). Every command block marked as a console session`
- lab (2):
  - `docs/lab/eng-support/rp167-data.json:2310:     "docs/guides/build.md"`
  - `docs/lab/engineering/licenses-review/packaging-review.md:139:'build/windows-msvc/package/MidiGenesis-<version>-win64.zip' (see 'docs/guides/build.md') built from the commit under test with`

### docs/guides/campaigns.md

(no inbound references)

### docs/guides/composer-session.md

- docs/other (2):
  - `docs/guides/ai-composer.md:47:- **Composer session panel** (the older dock described in the [composer session guide](composer-session.md)). It runs`
  - `docs/guides/ai-composer.md:267:- [Composer session panel](composer-session.md): the older in-memory session dock.`

### docs/guides/daw-compatibility.md

- scripts (1):
  - `scripts/owner_walkthrough_check.py:207:        "guide link": (lambda t: t.replace("(../../../../../guides/owner-validation.md#", "(../../../../../guides/daw-compatibility.md#"), None),`
- docs/other (3):
  - `README.md:72:| DAW import | REAPER 7.86 import observed (MG-104, MG-295); other DAWs are not checked. See [DAW compatibility](docs/guides/daw-compatibility.md) |`
  - `README.md:127:| [DAW compatibility](docs/guides/daw-compatibility.md) | Automated checks and the manual import procedure |`
  - `docs/guides/tutorial.md:105:checks this bundle in CTest. Importing into a DAW has not been observed yet ([DAW compatibility](daw-compatibility.md)).`
- lab (5):
  - `docs/lab/eng-support/bug-audit/area-3-midi-render.md:28:| W3-17 | DAW compatibility doc vs behaviour (docs/guides/daw-compatibility.md) | yes (doc vs runs) | partial | governance.daw_reaper_reports; d`
  - `docs/lab/eng-support/bug-audit/area-3-midi-render.md:63:- Impact: a user who exports with 'midigenesis_ws export', 'midigenesis generate --out', 'midigenesis midi-export' (the DAW/"production MIDI" ex`
  - `docs/lab/eng-support/bug-audit/verification.md:84:| W3-17 | DAW compatibility doc vs behaviour (docs/guides/daw-compatibility.md) | partial | governance.daw_reaper_reports; doc claim "the rewrite is r`
  - `docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md:31:| AU4 | Optional: export MIDI (File > Guided export...) and open it in your own DAW. | Which DAW and version; whether tracks, temp`
  - `docs/lab/engineering/rounds/round3/migration.md:17:remain pending in 'docs/guides/daw-compatibility.md'.`

### docs/guides/developer-architecture.md

- scripts (2):
  - `scripts/guide_facts_check.py:462:    "path": "docs/guides/developer-architecture.md",`
  - `scripts/release_docs_check.py:59:                "docs/guides/workspace-format.md", "docs/guides/developer-architecture.md"]`
- docs/other (2):
  - `README.md:42:  [workspace format](docs/guides/workspace-format.md), [developer architecture](docs/guides/developer-architecture.md).`
  - `docs/architecture/boundaries.md:4:every dependency rule with its ADR), see the [developer architecture guide](../guides/developer-architecture.md).`

### docs/guides/engines.md

- tests (2):
  - `tests/r6/claims_docs/check_claims_docs.py:10:  engines        docs/guides/engines.md scopes byte-identical MIDI to the same build   docs.r6_engines_determinism_scope`
  - `tests/r6/claims_docs/check_claims_docs.py:42:GUIDE = "docs/guides/engines.md"`
- docs/other (6):
  - `README.md:23:  expression, transitions) and <!--count:presets-->57 genre profiles. See the [engines guide](docs/guides/engines.md).`
  - `README.md:117:| [Engines](docs/guides/engines.md) | Strategy families, genre profiles, seeds and reproduction, optional models, extension SDK |`
  - `examples/README.md:37:| 'preset' | 'progressive_trance' | a genre profile id ('midigenesis presets' lists them; see the [engines guide](../docs/guides/engines.md#genre-presets-and-profiles)) |`
  - `docs/guides/api-mcp-setup.md:35:'engine=algorithmic' ([engines guide](engines.md#prompts)).`
  - `docs/guides/troubleshooting.md:15:| 5 | validation | 'generate --preset nope' ('unknown preset 'nope''); 'validate' found errors; 'reproduce' printed 'not reproduced' | run 'midigenesis catalog' or se`
  - `docs/guides/tutorial.md:27:  [engines guide](engines.md#genre-presets-and-profiles)).`
- lab (13):
  - `docs/lab/eng-support/claims-code-delta.md:51:'docs/guides/engines.md:74-77' "platform-independent" randomness and byte-identical MIDI. Code: the generators call`
  - `docs/lab/eng-support/rp167-data.json:1072:     "docs/guides/engines.md",`
  - `docs/lab/engineering/autocreator.md:334:**Dependency:** MG-644. **Spec slug:** mg-650-claims-code-alignment-readme-guides-and-spec-tex. **Scope:** Align four user-facing statements with the code, each`
  - `docs/lab/engineering/rounds/round6/id-map.json:163:        "docs/guides/engines.md",`
  - `docs/lab/engineering/rounds/round6/ledger-append.json:235:      "scope": "Align four user-facing statements with the code, each with a check: (1) README.md:48-52 and :63 still describe Round 4 as pend`
  - `docs/lab/engineering/rounds/round6/ledger-append.json:253:        "R6 proposal files: [\"README.md\",\"docs/guides/engines.md\",\"specs/215-mg-215-genre-specialist/spec.md\",\"tests/r6/claims_docs/\"]`
  - `docs/lab/engineering/rounds/round6/round6-plan.md:53:**Dependency:** MG-644. **Spec slug:** mg-650-claims-code-alignment-readme-guides-and-spec-tex. **Scope:** Align four user-facing statements with t`
  - `docs/lab/round6/ledger-proposal.json:9607:      "scope": "Align four user-facing statements with the code, each with a check: (1) README.md:48-52 and :63 still describe Round 4 as pending with 610 rec`
  - `docs/lab/round6/ledger-proposal.json:9636:        "docs/guides/engines.md",`
  - `docs/lab/round6/prompts.md:14280:/speckit-plan {mg_id} (R6-247), preamble S3. Design: Align four user-facing statements with the code, each with a check: (1) README.md:48-52 and :63 still describe Rou`
  - `docs/lab/round6/prompts.md:14281:Files: README.md, docs/guides/engines.md, specs/215-mg-215-genre-specialist/spec.md, tests/r6/claims_docs/. Boundary (P2): no src/ code (scripts, tests and docs only).`
  - `docs/lab/round6/tools/blocks/a11_claims_alignment.py:30:  ["README.md", "docs/guides/engines.md", "specs/215-mg-215-genre-specialist/spec.md", "tests/r6/claims_docs/"],`
  - `docs/lab/round6/tools/blocks/a11_claims_alignment.py:36:  "reads probeAllowed's allowed triggers (RP-168 N8); (3) docs/guides/engines.md:74-77 calls the randomness "`

### docs/guides/generator-browser.md

- docs/other (1):
  - `docs/catalog/README.md:16:| [Generator browser](../guides/generator-browser.md), [pipelines](../guides/generator-pipelines.md) | Searching, previewing and chaining strategies |`

### docs/guides/generator-pipelines.md

- docs/other (2):
  - `docs/catalog/README.md:16:| [Generator browser](../guides/generator-browser.md), [pipelines](../guides/generator-pipelines.md) | Searching, previewing and chaining strategies |`
  - `docs/guides/engines.md:29:'midigenesis preview ID', or chain several with a [generator pipeline](generator-pipelines.md).`
- lab (1):
  - `docs/lab/engineering/research/round2-musical-intelligence.md:459:  'docs/guides/generator-pipelines.md'.`

### docs/guides/genre-profiles.md

- tests (2):
  - `tests/unit/test_genre_profiles.cpp:274:        std::ifstream in(std::string(MG_FIXTURE_DIR) + "/../../docs/guides/genre-profiles.md");`
  - `tests/unit/test_genre_profiles.cpp:275:        QVERIFY2(in.good(), "docs/guides/genre-profiles.md missing");`
- docs/other (3):
  - `docs/catalog/README.md:15:| [Genre profiles](../guides/genre-profiles.md) | Every profile: family, metre, tempo, form and engines |`
  - `docs/guides/engines.md:42:'midigenesis presets' lists them (id, family, metre, default tempo, name); [genre profiles](genre-profiles.md)`
  - `docs/guides/song-and-album.md:310:  [genre profiles](genre-profiles.md).`
- lab (1):
  - `docs/lab/engineering/research/round2-musical-intelligence.md:146:('include/midigenesis/generators/genre_profiles.h', user table in 'docs/guides/genre-profiles.md'). Parameters are`

### docs/guides/instrument-preview.md

- docs/other (5):
  - `README.md:35:  SoundFont ([instrument preview](docs/guides/instrument-preview.md)).`
  - `README.md:124:| [Instrument preview](docs/guides/instrument-preview.md), [visual bridge](docs/guides/visual-bridge.md) | FluidSynth preview and the projectM feed |`
  - `docs/licenses/THIRD_PARTY_NOTICES.md:75:'docs/guides/instrument-preview.md' and 'docs/lab/engineering/licenses-review/review-register.md' (rows 14 and 15).`
  - `docs/guides/engines.md:121:  ([instrument-preview.md](instrument-preview.md)); the command-line tool always uses the oscillator.`
  - `docs/guides/tutorial.md:64:([instrument preview](instrument-preview.md)).`

### docs/guides/listening-loop.md

- scripts (1):
  - `scripts/final_reconcile.py:128:     "docs/guides/listening-loop.md"),`
- docs/other (2):
  - `docs/guides/song-and-album.md:161:   ([listening loop](listening-loop.md)). This is the only quality judgement in the chapter.`
  - `docs/guides/song-and-album.md:309:  [pairwise judge](pairwise-judge.md), [listening loop](listening-loop.md), [prompt aliases](prompt-aliases.md),`
- lab (6):
  - `docs/lab/engineering/release/final-reconciliation.json:1700:    "Owner: Round 5 owner check BLIND-LISTENING-R5 (Owner blind A/B listening of the Round 5 songs with the preference loop) is owner-pendin`
  - `docs/lab/engineering/release/final-reconciliation.json:1964:        "source": "docs/guides/listening-loop.md",`
  - `docs/lab/engineering/release/final-reconciliation.md:114:| BLIND-LISTENING-R5 | Owner blind A/B listening of the Round 5 songs with the preference loop | none | owner-pending | 'docs/guides/listening-`
  - `docs/lab/engineering/release/final-reconciliation.md:582:207. Owner: Round 5 owner check BLIND-LISTENING-R5 (Owner blind A/B listening of the Round 5 songs with the preference loop) is owner-pending; `
  - `docs/lab/engineering/rounds/round5/handoff.md:36:  'docs/guides/listening-loop.md').`
  - `docs/lab/engineering/rounds/round5/handoff.md:99:| BLIND-LISTENING-R5 | blind A/B listening of the Round 5 songs | the owner listens with the preference loop ('docs/guides/listening-loop.md'); no ledg`

### docs/guides/owner-validation.md

- scripts (8):
  - `scripts/final_reconcile.py:109:     "docs/guides/owner-validation.md"),`
  - `scripts/owner/hyperv-clean-vm.ps1:34:  the VM with -KeepVm (see docs/guides/owner-validation.md), or any listening result.`
  - `scripts/owner_scripts_check.py:175:        problems.append("missing docs/guides/owner-validation.md")`
  - `scripts/owner_walkthrough_check.py:7:Reads docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md and docs/guides/owner-validation.md. Rejects:`
  - `scripts/owner_walkthrough_check.py:30:GUIDE = Path("docs/guides/owner-validation.md")`
  - `scripts/owner_walkthrough_check.py:174:    if "](../../../../../guides/owner-validation.md" not in sec.get("## Part D - Hardware and installation", ""):`
  - `scripts/owner_walkthrough_check.py:175:        err("Part D must link to docs/guides/owner-validation.md")`
  - `scripts/owner_walkthrough_check.py:207:        "guide link": (lambda t: t.replace("(../../../../../guides/owner-validation.md#", "(../../../../../guides/daw-compatibility.md#"), None),`
- lab (15):
  - `docs/lab/engineering/README.md:49:'docs/guides/owner-validation.md' also stays: it is the owner's step-by-step guide, and the frozen ledger records of`
  - `docs/lab/engineering/release/final-reconciliation.json:1694:    "Owner: Round 4 owner check LISTENING (Owner listening with approved instruments and speakers) is owner-pending; procedure: docs/guides/`
  - `docs/lab/engineering/release/final-reconciliation.json:1880:        "source": "docs/guides/owner-validation.md",`
  - `docs/lab/engineering/release/final-reconciliation.md:84:| LISTENING | Owner listening with approved instruments and speakers | MG-092, MG-127, MG-294 | owner-pending | 'docs/guides/owner-validation.md`
  - `docs/lab/engineering/release/final-reconciliation.md:576:201. Owner: Round 4 owner check LISTENING (Owner listening with approved instruments and speakers) is owner-pending; procedure: docs/guides/own`
  - `docs/lab/engineering/release/packaging.md:105:[owner validation guide](../../../guides/owner-validation.md).`
  - `docs/lab/engineering/reports/feature-evidence.md:330:| MG-299 | [Packaging and licensing](../../../../specs/299-mg-299-packaging-and-licensing) | pass | '.*' | [MG-301/20261130T221924Z](../../../../.a`
  - `docs/lab/engineering/reports/feature-evidence.md:382:| MG-351 | [Power-loss testing](../../../../specs/351-mg-351-power-loss-testing) | pass | '.*' | [MG-386/20261201T094218Z](../../../../.autonomy/ev`
  - `docs/lab/engineering/research/register/sources/S972.json:18:  "test": "docs/guides/owner-validation.md Windows Sandbox section; scripts/release_docs_check.py (owner-only rows owner-pending)",`
  - `docs/lab/engineering/research/source-register.md:6217:- Test: docs/guides/owner-validation.md Windows Sandbox section; scripts/release_docs_check.py (owner-only rows owner-pending)`
  - `docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md:64:| HW1 | GPU console check at the machine's own screen (not over Remote Desktop). | GPU, driver and the summary line. | 'scripts/ow`
  - `docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md:65:| HW2 | Clean Windows VM install check (administrator, Hyper-V). | Result lines and anything you did by hand with '-KeepVm'. | 'sc`
  - `docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md:66:| HW3 | MIDI device check (output phrase, input keys, optional round trip). | Device, what it did, round-trip result. | 'scripts/o`
  - `docs/lab/engineering/rounds/round3/handoff.md:152:| Owner validation | Clean VM, devices, GPU console, speakers, Narrator and listening are owner-only and not performed; automation is not user researc`
  - `docs/lab/engineering/rounds/round4/handoff.md:163:| Owner validation | Clean VM, devices, GPU console, speakers, Narrator and listening are owner-only and not performed; automation is not user researc`

### docs/guides/pairwise-judge.md

- docs/other (2):
  - `docs/guides/song-and-album.md:156:   disagreement becomes a tie ([pairwise judge](pairwise-judge.md)).`
  - `docs/guides/song-and-album.md:309:  [pairwise judge](pairwise-judge.md), [listening loop](listening-loop.md), [prompt aliases](prompt-aliases.md),`

### docs/guides/privacy-security.md

- tests (1):
  - `tests/tools/real_validation.h:19:// Listed in docs/guides/privacy-security.md ("Recorded fields"), checked by docs.audit_fields and by`
- scripts (5):
  - `scripts/audit_fields_doc_check.py:10:proves that docs/guides/privacy-security.md documents exactly the same lists: every table under the heading`
  - `scripts/audit_fields_doc_check.py:21:DOC = "docs/guides/privacy-security.md"`
  - `scripts/guide_facts_check.py:141:    "path": "docs/guides/privacy-security.md",`
  - `scripts/online_offer_docs_check.py:25:    "docs/guides/privacy-security.md": [`
  - `scripts/release_docs_check.py:58:                "docs/guides/professional.md", "docs/guides/ai-composer.md", "docs/guides/privacy-security.md",`
- src (1):
  - `include/midigenesis/ai/audit.h:35:// and the redaction flag. latency_ms is omitted when unknown (format 1). docs/guides/privacy-security.md`
- docs/other (3):
  - `README.md:41:  [AI composer](docs/guides/ai-composer.md), [privacy and security](docs/guides/privacy-security.md),`
  - `docs/guides/developer-architecture.md:169:- [AI composer guide](ai-composer.md) and [privacy and security guide](privacy-security.md).`
  - `docs/guides/quickstart.md:198:- [Privacy and security guide](privacy-security.md) and [troubleshooting](troubleshooting.md).`
- lab (4):
  - `docs/lab/engineering/README.md:29:| 'docs/security.md' | 'docs/lab/engineering/security/security.md' | Security trust summary (users: 'docs/guides/privacy-security.md') |`
  - `docs/lab/engineering/security/security.md:133:[privacy and security guide](../../../guides/privacy-security.md) (MG-576). Its threat table maps the Round 3 register threats`
  - `docs/lab/paper/manuscript.md:867:| 18 (and 4): per-call records | The product audit held no latency; only the developer wire log recorded wall time and the provider's stop reason (Section 3.4) | 71c30`
  - `docs/lab/round6/paper-code-mismatches.md:39:   'docs/guides/privacy-security.md' ("Recorded fields") and checked by CTest 'docs.audit_fields'; the paper now says`

### docs/guides/professional.md

- scripts (2):
  - `scripts/release_docs_check.py:58:                "docs/guides/professional.md", "docs/guides/ai-composer.md", "docs/guides/privacy-security.md",`
  - `scripts/round3_guides_check.py:52:    "MG-574": ("docs/guides/professional.md", ["menus", "keys", "tests", "trace", "links"]),`
- docs/other (2):
  - `README.md:40:  [quickstart](docs/guides/quickstart.md), [professional](docs/guides/professional.md),`
  - `docs/guides/quickstart.md:197:- [Professional guide](professional.md): the piano roll in depth, arrangement, versions, alternatives and shortcuts.`

### docs/guides/prompt-aliases.md

- docs/other (1):
  - `docs/guides/song-and-album.md:309:  [pairwise judge](pairwise-judge.md), [listening loop](listening-loop.md), [prompt aliases](prompt-aliases.md),`
- lab (7):
  - `docs/lab/engineering/rounds/round5/handoff.md:40:  announced fallback and analysis weights for every preset (MG-634, 'docs/guides/prompt-aliases.md'); five genre`
  - `docs/lab/engineering/rounds/round5/research/prompt-aliases.md:19:  fixed normalisation (see docs/guides/prompt-aliases.md). Earliest phrase wins, then the longer phrase; every other`
  - `docs/lab/engineering/rounds/round6/id-map.json:2403:        "docs/guides/prompt-aliases.md"`
  - `docs/lab/engineering/rounds/round6/ledger-append.json:3851:        "R6 proposal files: [\"src/ai/ai.cpp\",\"include/midigenesis/ai/ai.h\",\"src/cli/main.cpp\",\"src/evolution/comparative_benchmark.cpp`
  - `docs/lab/round6/ledger-proposal.json:9593:        "docs/guides/prompt-aliases.md"`
  - `docs/lab/round6/prompts.md:14204:Files: src/ai/ai.cpp, include/midigenesis/ai/ai.h, src/cli/main.cpp, src/evolution/comparative_benchmark.cpp, tests/core_standalone/prompt_key_check.cpp, docs/guides/p`
  - `docs/lab/round6/tools/blocks/a10_recorded_llm.py:707:   "tests/core_standalone/prompt_key_check.cpp", "docs/guides/prompt-aliases.md"],`

### docs/guides/provider-operations.md

- tests (2):
  - `tests/tools/hybrid_run.cpp:3:// API keys, no remote hosts, no downloads. See docs/guides/provider-operations.md ("Real local run, MG-128").`
  - `tests/tools/provider_smoke.cpp:5:// docs/guides/provider-operations.md ("Real provider smoke, MG-181").`
- scripts (1):
  - `scripts/online_offer_docs_check.py:29:    "docs/guides/provider-operations.md": [`
- src (1):
  - `src/ai/response_isolation.cpp:23:// Fixed, documented list (docs/guides/provider-operations.md); extend only with tests.`
- docs/other (15):
  - `README.md:123:| [Provider operations](docs/guides/provider-operations.md) | Keys, budgets, resilience, LM Studio, privacy, audit and replay |`
  - `docs/guides/ai-composer.md:24:For the full reference of every provider layer, see [provider operations](provider-operations.md). For what each`
  - `docs/guides/ai-composer.md:264:- [Provider operations](provider-operations.md): every pipeline layer, budgets, failover, audit, transcripts and resume`
  - `docs/guides/ai-composer.md:265:  in reference depth, including [resume after an interruption](provider-operations.md#resume-after-an-interruption-mg-494).`
  - `docs/guides/api-mcp-setup.md:8:| Model providers (Claude over the official API, a local OpenAI-compatible server such as LM Studio, approved compatible HTTPS hosts) | MidiGenesis studio calls a model `
  - `docs/guides/api-mcp-setup.md:20:   outside version control ([key files](provider-operations.md#claude-api-keys-from-a-key-file-mg-169mg-172-amendment)).`
  - `docs/guides/api-mcp-setup.md:24:   the LM Studio preset ([local models with LM Studio](provider-operations.md#local-models-with-lm-studio-mg-178)). A`
  - `docs/guides/api-mcp-setup.md:28:   [cost and rate budget](provider-operations.md#cost-and-rate-budget-mg-176) and`
  - `docs/guides/api-mcp-setup.md:29:   [resilience](provider-operations.md#provider-resilience-mg-177). A provider is never used as a silent fallback.`
  - `docs/guides/api-mcp-setup.md:31:   [privacy and retention](provider-operations.md#privacy-and-retention-mg-179) and`
  - `docs/guides/api-mcp-setup.md:32:   [session audit and replay](provider-operations.md#session-audit-and-replay-mg-180).`
  - `docs/guides/engines.md:101:[API and MCP setup](api-mcp-setup.md) and [provider operations](provider-operations.md).`
  - `docs/guides/privacy-security.md:205:- [Provider operations](provider-operations.md): every pipeline layer in reference depth.`
  - `docs/guides/provider-privacy-notice.md:11:  approve the request (consent gate and payload preview, see [provider operations](provider-operations.md)).`
  - `docs/guides/provider-privacy-notice.md:100:[provider operations](provider-operations.md)).`
- lab (10):
  - `docs/lab/engineering/licenses-review/distribution-claims.json:129:      "evidence": ["docs/guides/provider-operations.md"]`
  - `docs/lab/engineering/licenses-review/distribution-claims.json:139:      "evidence": ["docs/guides/provider-operations.md"]`
  - `docs/lab/engineering/licenses-review/distribution-claims.json:189:      "evidence": ["docs/guides/provider-operations.md", "docs/guides/api-mcp-setup.md", "docs/lab/engineering/research/source-registe`
  - `docs/lab/engineering/rounds/archive/autocreator-round3.md:23:- [provider operations](https://github.com/Coastrnaut/MidiGenesis/blob/e91417cec592f6e0dcdf88d46a01fad811782e66/docs/guides/provider-operat`
  - `docs/lab/engineering/rounds/round3/research/human-ai-guidelines.md:66:estimate and provider-usage handling in 'src/ai/budget.cpp' and 'docs/guides/provider-operations.md' (G2, G16, G17:`
  - `docs/lab/engineering/rounds/round3/research/provider-privacy-review.md:47:3. Compared the in-app disclosure and the existing guides ('docs/guides/provider-operations.md',`
  - `docs/lab/engineering/rounds/round3/research/provider-privacy-review.md:77:6. 'docs/guides/provider-operations.md' paraphrases the Anthropic ZDR arrangement on a line without a source ID`
  - `docs/lab/engineering/rounds/round3/research/provider-privacy-review.md:90:| F4 | Add source IDs or scope to the ZDR paraphrase and the hybrid_run reasoning-text sentence | docs/guides/provider-operati`
  - `docs/lab/engineering/rounds/round3/research/provider-privacy-review.md:91:| F5 | Link the notice from the provider operations and API/MCP setup guides | docs/guides/provider-operations.md, docs/guides`
  - `docs/lab/engineering/security/security.md:79:  your own machine. Guide: 'docs/guides/provider-operations.md'.`

### docs/guides/provider-privacy-notice.md

- tests (1):
  - `tests/scripts/test_provider_privacy_check.py:20:NOTICE = Path("docs/guides/provider-privacy-notice.md")`
- scripts (2):
  - `scripts/provider_privacy_check.py:6:Reads docs/guides/provider-privacy-notice.md, docs/lab/engineering/rounds/round3/research/provider-privacy-review.md and`
  - `scripts/provider_privacy_check.py:30:NOTICE = Path("docs/guides/provider-privacy-notice.md")`
- docs/other (4):
  - `docs/guides/ai-composer.md:25:provider says it keeps, see the [provider privacy notice](provider-privacy-notice.md).`
  - `docs/guides/ai-composer.md:266:- [Provider privacy notice](provider-privacy-notice.md): recipients and what each provider says it keeps.`
  - `docs/guides/privacy-security.md:11:[provider privacy notice](provider-privacy-notice.md).`
  - `docs/guides/privacy-security.md:204:- [Provider privacy notice](provider-privacy-notice.md): recipients and what each provider says it keeps.`
- lab (2):
  - `docs/lab/engineering/rounds/round3/evaluation/protocol.md:126:(docs/guides/provider-privacy-notice.md); the cancelled request is not sent; budget use is shown or labelled unknown.`
  - `docs/lab/engineering/rounds/round3/research/provider-privacy-review.md:4:provider). User-facing result: [provider privacy notice](../../../../../guides/provider-privacy-notice.md). Validate with`

### docs/guides/quickstart.md

- scripts (3):
  - `scripts/release_docs_check.py:57:README_LINKS = ["docs/lab/engineering/release/packaging.md", "docs/lab/engineering/release/release-readiness.md", "docs/guides/quickstart.md",`
  - `scripts/round3_guides_check.py:51:    "MG-573": ("docs/guides/quickstart.md", ["menus", "keys", "tests", "shots", "links"]),`
  - `scripts/round3_guides_check.py:53:    "MG-604": ("docs/guides/quickstart.md", ["menus", "keys", "tests", "trace", "shots", "links", "flow", "obsolete"]),`
- docs/other (7):
  - `README.md:40:  [quickstart](docs/guides/quickstart.md), [professional](docs/guides/professional.md),`
  - `docs/README.md:4:[quickstart](guides/quickstart.md) or the [tutorial](guides/tutorial.md).`
  - `docs/guides/ai-composer.md:4:[quickstart](quickstart.md#the-ai-first-path) (open, Compose with AI, accept, connect, brief, plan, generate, approve,`
  - `docs/guides/professional.md:4:edit in depth. Start with the [quickstart](quickstart.md) if you have not made a song yet. How songs are stored is in`
  - `docs/guides/song-and-album.md:25:  [quickstart](quickstart.md) shows the start screen, the connection dialog and every menu key.`
  - `docs/guides/song-and-album.md:307:- [Quickstart](quickstart.md), [AI composer guide](ai-composer.md), [MGL guide](../mgl/README.md),`
  - `docs/guides/tutorial.md:145:The studio walkthrough moved to the [quickstart](quickstart.md) (MG-573): it follows the Studio 2.0 layout that the`
- lab (6):
  - `docs/lab/eng-support/bug-audit/area-6-cli-mcp.md:224:- docs/guides/quickstart.md has no command-line section; it covers only the studio.`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:4:Docs read in full: README.md, docs/guides/quickstart.md, tutorial.md, troubleshooting.md, song-and-album.md,`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:160:- Location: docs/guides/quickstart.md, step 11`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:227:- Reproduction (trace): docs/guides/quickstart.md:30, :58, :158 ("Screenshot pending (MG-609)"), :80, :92, :127 (MG-302 captures "before Round 4"); MG`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:230:- Location: docs/guides/quickstart.md:30`
  - `docs/lab/eng-support/rp167-data.json:2451:     "docs/guides/quickstart.md",`

### docs/guides/regression-and-ci.md

- docs/other (1):
  - `docs/guides/build.md:125:  Actions cache; see [Regression and CI](regression-and-ci.md). The same presets work locally from a Developer`
- lab (2):
  - `docs/lab/engineering/rounds/round3/handoff.md:146:| CI Qt version | The hosted CI workflow went back to Qt 6.8.3 (commit 2f72788f: aqtinstall 3.3.0 cannot read the Qt 6.11 repository layout) while nat`
  - `docs/lab/engineering/rounds/round3/handoff.md:162:3. Restore green hosted CI: settle the Qt version ('.github/workflows/windows-ci.yml' vs 'docs/guides/regression-and-ci.md') and fix the hosted-only a`

### docs/guides/regression-library.md

(no inbound references)

### docs/guides/song-and-album.md

- scripts (5):
  - `scripts/guide_audit_facts_check.py:6:  F8-02  docs/guides/song-and-album.md, section "## Budget": cites the recorded real song run`
  - `scripts/guide_audit_facts_check.py:25:SONG_GUIDE = "docs/guides/song-and-album.md"`
  - `scripts/song_album_guide_check.py:2:"""MG-640: check the song and album guide (docs/guides/song-and-album.md) against the live product catalogues.`
  - `scripts/song_album_guide_check.py:43:GUIDE = Path("docs/guides/song-and-album.md")`
  - `scripts/song_album_guide_check.py:204:    def __init__(self, cat, rel="docs/guides/song-and-album.md"):`
- docs/other (1):
  - `docs/guides/quickstart.md:196:- [Making a full song and an album](song-and-album.md): the song stages, guards, budget, blind listening and the album.`
- lab (11):
  - `docs/lab/eng-support/bug-audit/area-4-mgl.md:106:- Location: src/mcp/mgl_tools.cpp:84-120 (lint output, runLint); docs/guides/song-and-album.md:97`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:47:- Reproduction (trace): docs/guides/song-and-album.md:232-238 versus .autonomy/evidence/MG-642/real-song/summary.json 'campaign_totals.claude' = 6 requ`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:50:- Location: docs/guides/song-and-album.md:230`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:80:- Location: src/export/export_assistant.cpp:47 ('production.no_parent'); docs/guides/song-and-album.md:166`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:90:- Location: docs/guides/song-and-album.md:77`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:107:- Reproduction (trace): docs/guides/song-and-album.md:241-251 lists MG-633, MG-636, MG-637, MG-638, MG-641, MG-642; all six are 'pass' in .autonomy/le`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:110:- Location: docs/guides/song-and-album.md:241`
  - `docs/lab/eng-support/bug-audit/summary.md:57:| F8-02 | major | The song cost estimate in the song-and-album guide is about 4 to 9 times lower than the recorded real run, and the guide says no real run`
  - `docs/lab/eng-support/bug-audit/verification.md:30:| F8-02 cost estimate 4-9x below the recorded run | trace: docs/guides/song-and-album.md:234 "about 0.10 to 0.25 USD" per song versus .autonomy/eviden`
  - `docs/lab/eng-support/bug-audit/verification.md:32:| F8-04 installed package lacks two programs the guides use | trace: cmake/MidiGenesisInstall.cmake names no 'midigenesis_ws_mcp' or 'midigenesis_visu`
  - `docs/lab/eng-support/rp173-data.json:13198:   "text": "The repository MUST contain one guide chapter 'docs/guides/song-and-album.md' covering the song stages S0-S8 (with the S1.5 lint), the album work`

### docs/guides/troubleshooting.md

- scripts (2):
  - `scripts/guide_audit_facts_check.py:10:  F8-03  docs/guides/troubleshooting.md: no outdated "cannot recover" text; links`
  - `scripts/guide_audit_facts_check.py:26:TROUBLE = "docs/guides/troubleshooting.md"`
- docs/other (4):
  - `README.md:125:| [Troubleshooting](docs/guides/troubleshooting.md) | Exit codes, Qt problems, recovery journal, library database |`
  - `docs/guides/build.md:39:[troubleshooting](troubleshooting.md#qt-not-found-at-configure).`
  - `docs/guides/quickstart.md:198:- [Privacy and security guide](privacy-security.md) and [troubleshooting](troubleshooting.md).`
  - `docs/guides/workspace-format.md:220:- [Troubleshooting](troubleshooting.md).`
- lab (7):
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:57:- Reproduction (trace): docs/guides/troubleshooting.md "Recovery journal" (last changed 2026-11-30) versus src/gui/mainwindow.cpp:206-208 (launch calls`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:60:- Location: docs/guides/troubleshooting.md, section "Recovery journal"`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:140:- Location: docs/guides/troubleshooting.md, "CLI exit codes" table`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:147:- Reproduction (trace): docs/guides/troubleshooting.md "Library database": "In 0.1.0 the studio does not add compositions to the library on its own" v`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:150:- Location: docs/guides/troubleshooting.md, section "Library database"`
  - `docs/lab/eng-support/bug-audit/summary.md:58:| F8-03 | major | Troubleshooting tells users after a crash that the studio cannot recover their work, and does not describe workspace recovery at all | 'd`
  - `docs/lab/eng-support/bug-audit/verification.md:31:| F8-03 troubleshooting says the studio cannot recover after a crash | trace: docs/guides/troubleshooting.md:62-64 ("does not offer the *Recover* prom`

### docs/guides/tutorial.md

- docs/other (6):
  - `README.md:116:| [Tutorial](docs/guides/tutorial.md) | Your first song with the command line and in the studio |`
  - `docs/README.md:4:[quickstart](guides/quickstart.md) or the [tutorial](guides/tutorial.md).`
  - `docs/samples/README.md:50:style. See the [tutorial](../guides/tutorial.md) for the full workflow and the [MGL reference](../mgl/README.md) for`
  - `examples/README.md:42:'midigenesis generate' (see the [tutorial](../docs/guides/tutorial.md)). If any item fails, the command`
  - `docs/guides/api-mcp-setup.md:4:both are off until you turn them on, and neither is needed for anything in the [tutorial](tutorial.md).`
  - `docs/guides/song-and-album.md:130:  meter, section, role and pitch-class item as met or not, with its region ([tutorial](tutorial.md)); over MCP`
- lab (4):
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:187:- Reproduction (trace): docs/guides/tutorial.md "Part 2: the studio" versus src/shell/pages.cpp:22-25 (Create, Review) and quickstart.md step 10.`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:190:- Location: docs/guides/tutorial.md, Part 2`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:200:- Location: docs/guides/tutorial.md, section 1 prompt example; src/cli/main.cpp export output`
  - `docs/lab/eng-support/rp167-data.json:1073:     "docs/guides/tutorial.md",`

### docs/guides/visual-bridge.md

- docs/other (3):
  - `README.md:45:  installed projectM can render ([visual bridge](docs/guides/visual-bridge.md)).`
  - `README.md:124:| [Instrument preview](docs/guides/instrument-preview.md), [visual bridge](docs/guides/visual-bridge.md) | FluidSynth preview and the projectM feed |`
  - `docs/guides/tutorial.md:120:the projectM bridge ([visual bridge](visual-bridge.md)):`

### docs/guides/workspace-cli.md

- tests (1):
  - `tests/cli/studio/core/studio_cli_check.py:129:    # are SQLite's own and may change, docs/guides/workspace-cli.md "Safety rules").`
- src (1):
  - `src/cli_ws/ws_cli.cpp:116:         "  midigenesis_ws library rebuild|list|resolve|opened|forget ... --index FILE   (see docs/guides/workspace-cli.md)\n"`
- docs/other (8):
  - `docs/cli/studio-cli.md:101:'midigenesis_ws' always gave them (see [the workspace command line guide](../guides/workspace-cli.md)).`
  - `docs/guides/ai-composer.md:268:- [Workspace command line](workspace-cli.md): workspace projects from the command line.`
  - `docs/guides/developer-architecture.md:170:- [Build guide](build.md) and [workspace command line](workspace-cli.md).`
  - `docs/guides/song-and-album.md:145:[workspace command line](workspace-cli.md#composing-a-song-with-revision-rounds). 'evolve.refine' previews a`
  - `docs/guides/song-and-album.md:174:every command are in the [workspace command line guide](workspace-cli.md#albums-mg-629); a 4-track example is`
  - `docs/guides/song-and-album.md:308:  [MCP protocol](../mcp/protocol.md), [workspace command line](workspace-cli.md),`
  - `docs/guides/workspace-format.md:5:for getting a song back from a backup. The commands are in the [workspace command line guide](workspace-cli.md); this`
  - `docs/guides/workspace-format.md:219:- [Workspace command line](workspace-cli.md): every 'midigenesis_ws' command and exit code.`
- lab (7):
  - `docs/lab/eng-support/bug-audit/area-2-workspace.md:74:- Fix: add the three commands over the existing Qt-free/workspace_qt implementations (src/workspace/backup.cpp, archive.cpp, archive_import.cpp, r`
  - `docs/lab/eng-support/bug-audit/area-2-workspace.md:80:- Reproduction (run): redo past the top → 'exit 3 {"code": "ws.service.undo", "message": "nothing to redo on this branch"}'; 'revision.restore' wi`
  - `docs/lab/eng-support/bug-audit/area-2-workspace.md:119:- Impact: docs/guides/workspace-cli.md says 'command' runs "one mg.workspace.command/1 request" but lists no command names, parameters, change ki`
  - `docs/lab/eng-support/bug-audit/area-2-workspace.md:120:- Reproduction (run): '{"command":"checkpoint.create","params":{"branch":"main","reason":"periodic"}}' → 'exit 4 {"code": "ws.command.param", "me`
  - `docs/lab/eng-support/bug-audit/area-6-cli-mcp.md:113:- Expected: either not listed without the grant (as song.merge), or the usage text (src/cli_ws/mcp_main.cpp:47-50) and docs/guides/workspace-cli.md`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:40:- Location: src/cli_ws/ws_cli.cpp:422 (openForWrite; used by compose at :1357 and the album write session); docs/guides/workspace-cli.md, "Composing a `
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:170:- Location: docs/guides/workspace-cli.md, "Albums (MG-629)" table; src/cli_ws/ws_cli.cpp usage text`

### docs/guides/workspace-format.md

- scripts (3):
  - `scripts/guide_audit_facts_check.py:27:WS_FORMAT = "docs/guides/workspace-format.md"`
  - `scripts/release_docs_check.py:59:                "docs/guides/workspace-format.md", "docs/guides/developer-architecture.md"]`
  - `scripts/round3_guides_check.py:50:    "MG-572": ("docs/guides/workspace-format.md", ["schema", "menus", "keys", "tests", "links"]),`
- docs/other (5):
  - `README.md:42:  [workspace format](docs/guides/workspace-format.md), [developer architecture](docs/guides/developer-architecture.md).`
  - `docs/guides/professional.md:5:the [workspace format guide](workspace-format.md); AI composer sessions with providers have their own guide (MG-575).`
  - `docs/guides/troubleshooting.md:70:The details are in [After a crash](workspace-format.md#after-a-crash) of the workspace format page`
  - `docs/guides/tutorial.md:149:saved and restored is in the [workspace format guide](workspace-format.md).`
  - `docs/guides/workspace-cli.md:8:and the restore procedure are in the [workspace format guide](workspace-format.md).`
- lab (1):
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:57:- Reproduction (trace): docs/guides/troubleshooting.md "Recovery journal" (last changed 2026-11-30) versus src/gui/mainwindow.cpp:206-208 (launch calls`

### docs/licenses/THIRD_PARTY_NOTICES.md

- cmake (2):
  - `cmake/MidiGenesisInstall.cmake:16:if(EXISTS "${PROJECT_SOURCE_DIR}/docs/licenses/THIRD_PARTY_NOTICES.md")`
  - `cmake/MidiGenesisInstall.cmake:17:    install(FILES "${PROJECT_SOURCE_DIR}/docs/licenses/THIRD_PARTY_NOTICES.md" DESTINATION ${CMAKE_INSTALL_DATADIR}/midigenesis)`
- scripts (2):
  - `scripts/distribution_check.py:281:        problems.append(f"{PACKAGED_NOTICES} differs from docs/licenses/THIRD_PARTY_NOTICES.md (stale notices)")`
  - `scripts/sbom.py:63:# First match wins. Keep in sync with docs/licenses/THIRD_PARTY_NOTICES.md and review-register.md.`
- docs/other (3):
  - `README.md:129:| [Licenses](docs/licenses/THIRD_PARTY_NOTICES.md) | Third-party notices and [dependencies](docs/licenses/dependencies.json) |`
  - `docs/README.md:19:| [licenses/](licenses/THIRD_PARTY_NOTICES.md) | Third-party notices and the dependency manifest |`
  - `docs/guides/instrument-preview.md:68:License review: 'docs/lab/engineering/licenses-review/review-register.md' rows 14-15 and 'docs/licenses/THIRD_PARTY_NOTICES.md'.`
- lab (3):
  - `docs/lab/eng-support/rp167-data.json:1140:     "docs/licenses/THIRD_PARTY_NOTICES.md",`
  - `docs/lab/engineering/README.md:46:Kept in 'docs/' because users or developers read them: 'docs/licenses/THIRD_PARTY_NOTICES.md' (installed with the`
  - `docs/lab/engineering/licenses-review/distribution-claims.json:53:      "evidence": ["docs/licenses/THIRD_PARTY_NOTICES.md", ".autonomy/evidence/MG-299/owner-decisions/owner-decisions-2026-11-30.md"]`

### docs/mcp/end-to-end.md

- tests (1):
  - `tests/core_standalone/mcp_check.cpp:462:    const std::string doc = mgtest::readText(std::string(MG_DOCS_DIR) + "/mcp/end-to-end.md");`
- docs/other (3):
  - `docs/mcp/host-configuration.md:5:compatibility matrix: [protocol.md](protocol.md). End-to-end session and recipes: [end-to-end.md](end-to-end.md) (MG-201).`
  - `docs/mcp/protocol.md:89:| 19 | Scripted host, both eras on one process, stdin kept open: compose, analyze, revise, export (MG-201) | 19 tool calls answered in turn; exports as content; workspace uncha`
  - `docs/mcp/protocol.md:474:See [end-to-end.md](end-to-end.md): scripted-host CTest 'mcp.end_to_end' (both eras, compose-analyze-revise-export, offline) kept apart from the real Claude Code evidence, plu`

### docs/mcp/host-configuration.md

- src (3):
  - `include/midigenesis/mcp/host_config.h:3:// guide: docs/mcp/host-configuration.md. Builds copy-pasteable registration text for Claude Code ('claude mcp add' command and a`
  - `src/mcp/host_config.cpp:1:// MG-198 host configuration generator (see header and docs/mcp/host-configuration.md). Facts used (official pages accessed`
  - `src/mcp/host_config.cpp:200:                               "rebuild fails while a host keeps the server open): see docs/mcp/host-configuration.md");`
- docs/other (6):
  - `docs/guides/song-and-album.md:217:Register 'midigenesis_mcp' as shown in [registering the server](../mcp/host-configuration.md); for a song workspace use`
  - `docs/mcp/end-to-end.md:3:Feature MG-201. Host setup: [host-configuration.md](host-configuration.md). Protocol and bounds: [protocol.md](protocol.md).`
  - `docs/mcp/end-to-end.md:42:1. Install a copy of the server and register it (see host-configuration.md), with the grants this session needs:`
  - `docs/mcp/protocol.md:75:| 11 | Claude Code 2.1.312 (headless, Windows, 2026-11-30) | handshake, tools/list and six read-only tool calls served | **observed** by the owner: '.autonomy/evidence/MG-201/r`
  - `docs/mcp/protocol.md:536:See [host-configuration.md](host-configuration.md): install a copy outside the build tree, then`
  - `docs/mcp/tool-catalog.md:5:Code): 'mcp__midigenesis__<tool>' with dots replaced by underscores (see host-configuration.md).`

### docs/mcp/protocol.md

- tests (6):
  - `tests/core_standalone/mcp_check.cpp:34:    CHECK(mgtest::documentedRevisions(mgtest::readText(std::string(MG_DOCS_DIR) + "/mcp/protocol.md")) == mcp::supportedRevisions());`
  - `tests/fixtures/mcp/version_cases.json:4:  "note": "MG-182 oracle. Client message shapes adapted from the official MCP examples (modelcontextprotocol.io, accessed 2026-11-30): 2026-07-28 basic/index _m`
  - `tests/support/mcp_test_support.h:20:// Revisions listed on the "Supported revisions:" line of docs/mcp/protocol.md (comma separated, backticks ignored).`
  - `tests/unit/test_mcp_protocol.cpp:2:// research record in docs/mcp/protocol.md; version selection and JSON-RPC envelope rules follow the official examples in`
  - `tests/unit/test_mcp_protocol.cpp:38:    const std::string doc = mgtest::readText(std::string(MG_DOCS_DIR) + "/mcp/protocol.md");`
  - `tests/unit/test_mcp_protocol.cpp:39:    QVERIFY2(!doc.empty(), "docs/mcp/protocol.md missing");`
- src (7):
  - `include/midigenesis/mcp/protocol.h:3:// compatibility matrix: docs/mcp/protocol.md. Dual-era server: modern revision 2026-07-28 (per-request _meta version,`
  - `include/midigenesis/mcp/protocol.h:18:// Newest first. The single product definition of the supported revisions (mirrored in docs/mcp/protocol.md).`
  - `include/midigenesis/mcp/quotas.h:3:// docs/mcp/protocol.md "Bounds, quotas and fuzzing (MG-199)". Before a permitted tool runs, the server checks the size of its`
  - `include/midigenesis/mcp/server.h:3:// compatibility matrix: docs/mcp/protocol.md. Transport-independent message handler: one JSON-RPC line in, at most one`
  - `src/mcp/main.cpp:3:// no listener, no child processes, no shell. Protocol pin and client recipes: docs/mcp/protocol.md.`
  - `src/mcp/protocol.cpp:1:// MG-182 MCP protocol pin. Rules: docs/mcp/protocol.md and specs/182-mg-182-mcp-protocol-research/contracts/protocol.md.`
  - `src/mcp/server.cpp:1:// MG-184 MCP stdio server core (see header and docs/mcp/protocol.md "Version selection").`
- docs/other (8):
  - `docs/README.md:10:| [mcp/](mcp/protocol.md) | The MCP tool server: protocol, host configuration, tool catalog and schema |`
  - `docs/guides/api-mcp-setup.md:9:| MCP server 'midigenesis_mcp' | An MCP host (for example Claude Desktop or Claude Code) calls MidiGenesis tools | The host's MCP configuration | [MCP protocol pin and t`
  - `docs/guides/api-mcp-setup.md:53:[the protocol page](../mcp/protocol.md#tools-mg-183).`
  - `docs/guides/api-mcp-setup.md:56:Desktop and Claude Code is in [registering the server](../mcp/protocol.md#registering-the-server-mg-198).`
  - `docs/guides/song-and-album.md:308:  [MCP protocol](../mcp/protocol.md), [workspace command line](workspace-cli.md),`
  - `docs/mcp/tool-registry.schema.json:4:  "description": "Document produced by mg::mcp::ToolRegistry::exportDocument(). Written in the bounded JSON Schema subset that the product validator supports (docs`
  - `docs/mcp/end-to-end.md:3:Feature MG-201. Host setup: [host-configuration.md](host-configuration.md). Protocol and bounds: [protocol.md](protocol.md).`
  - `docs/mcp/host-configuration.md:5:compatibility matrix: [protocol.md](protocol.md). End-to-end session and recipes: [end-to-end.md](end-to-end.md) (MG-201).`

### docs/mcp/tool-catalog.md

- cmake (3):
  - `tests/cmake/mcp_catalog_test.cmake:1:# MG-200: 'midigenesis_mcp --print-catalog' must print exactly docs/mcp/tool-catalog.md (CR ignored), so the committed catalog`
  - `tests/cmake/mcp_catalog_test.cmake:11:    message(FATAL_ERROR "docs/mcp/tool-catalog.md is stale; regenerate it with: midigenesis_mcp --print-catalog > docs/mcp/tool-catalog.md")`
  - `tests/mcp/CMakeLists.txt:104:    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis_mcp> "-DDOC=${PROJECT_SOURCE_DIR}/docs/mcp/tool-catalog.md"`
- tests (3):
  - `tests/core_standalone/mcp_check.cpp:452:    CHECK(mgtest::readText(std::string(MG_DOCS_DIR) + "/mcp/tool-catalog.md").find("Tool contracts") != std::string::npos);`
  - `tests/unit/test_mcp_catalog.cpp:119:        const std::string doc = readFile(std::string(MG_DOCS_DIR) + "/mcp/tool-catalog.md");`
  - `tests/unit/test_mcp_catalog.cpp:123:        QVERIFY2(doc == gen, "docs/mcp/tool-catalog.md is stale: regenerate with midigenesis_mcp --print-catalog");`
- src (2):
  - `include/midigenesis/mcp/catalog.h:3:// document: docs/mcp/tool-catalog.md (midigenesis_mcp --print-catalog). Counts are reported per kind and never summed: tool`
  - `src/mcp/main.cpp:104:        } else if (a == "--print-catalog") {  // MG-200: the generated tool catalog (docs/mcp/tool-catalog.md)`
- docs/other (1):
  - `docs/mcp/protocol.md:463:[tool-catalog.md](tool-catalog.md) is generated by 'midigenesis_mcp --print-catalog' ('include/midigenesis/mcp/catalog.h') and`
- lab (3):
  - `docs/lab/eng-support/bug-audit/area-6-cli-mcp.md:176:- Fix: add optional 'hint' (string) to the diagnostic item schema and fill it from 'Diagnostic::hint'; regenerate docs/mcp/tool-catalog.md.`
  - `docs/lab/eng-support/rp167-data.json:2521:     "docs/mcp/tool-catalog.md",`
  - `docs/lab/paper/baseline.md:63:**MCP discrepancy.** README and 'docs/guides/api-mcp-setup.md' say 69; the generated 'docs/mcp/tool-catalog.md' and the`

### docs/metrics/README.md

- docs/other (4):
  - `README.md:27:  view ([metrics](docs/metrics/README.md)); evolution, mutation and crossover catalogs and resumable campaigns.`
  - `README.md:121:| [Metrics](docs/metrics/README.md) | Metric catalog, calibration, ranking and evaluation view |`
  - `docs/README.md:13:| [metrics/](metrics/README.md) | Metric catalog, registry, schema, evaluation view, ranking, preferences and calibration |`
  - `docs/guides/tutorial.md:62:judgements of quality ([metrics](../metrics/README.md)). 'render' uses the built-in oscillator synth`
- lab (2):
  - `docs/lab/eng-support/claims-code-delta.md:23:| 13 | C13 | open | CLI 'analyze' emits the 39 'metricCatalog()' metrics plus 8 song descriptors ('src/cli/main.cpp:208-226'; 'analysis.cpp:165-205'); the `
  - `docs/lab/eng-support/claims-code-delta.md:38:Code: the registry has 118 ('README.md:24', 'docs/metrics/README.md:5'); 'analyze' emits 47 ('src/cli/main.cpp:208-226').`

### docs/metrics/calibration.md

- tests (1):
  - `tests/unit/test_calibration.cpp:184:        // stated expectation for these synthetic pieces (measured value recorded in docs/metrics/calibration.md)`
- docs/other (1):
  - `docs/metrics/README.md:14:| [calibration.md](calibration.md), [ranking.md](ranking.md) | Calibration bands and multiobjective ranking |`
- lab (2):
  - `docs/lab/engineering/metrics-studies/round2-families.md:507:symbolic metrics are documented in [calibration.md](../../reference/metrics/calibration.md). The MG-261 advisory style table is unchanged;`
  - `docs/lab/engineering/research/round2-musical-intelligence.md:108:- **MG-273 Metric calibration:** Use original/admissible reference music, genre-specific target distributions and sensitivity sweeps. G`

### docs/metrics/evaluation-view.md

- docs/other (1):
  - `docs/metrics/README.md:15:| [evaluation-view.md](evaluation-view.md) | The studio's Evaluation dock (self-similarity, tension and energy curves) |`
- lab (1):
  - `docs/lab/engineering/metrics-studies/round2-families.md:531:[evaluation-view.md](../../reference/metrics/evaluation-view.md).`

### docs/metrics/metric-catalog.md

- docs/other (2):
  - `docs/metrics/README.md:10:| [metric-catalog.md](metric-catalog.md) | Every registered metric: formula, units, target range, scope, confidence, when it is unknown, overlap, source (generated; 'core.met`
  - `docs/metrics/README.md:40:without '--all'. The metrics are documented in [metric-catalog.md](metric-catalog.md) and`
- lab (4):
  - `docs/lab/engineering/metrics-studies/baseline-audit.md:6:in the generated [metric-catalog.md](../../reference/metrics/metric-catalog.md) and [metric-registry.json](../../../metrics/metric-registry.json)`
  - `docs/lab/engineering/metrics-studies/round2-families.md:4:[metric-catalog.md](../../reference/metrics/metric-catalog.md). Every new metric reports a raw value in physical units, a`
  - `docs/lab/engineering/metrics-studies/round2-families.md:524:[metric-catalog.md](../../reference/metrics/metric-catalog.md#catalog-target-mg-275). Metric values are estimates of measurable properties,`
  - `docs/lab/engineering/rounds/round5/research/song-level-metrics.md:5:catalogue: 'docs/metrics/metric-catalog.md'); this note records why each exists, where its rules come from and its`

### docs/metrics/preferences.md

- docs/other (1):
  - `docs/metrics/README.md:16:| [preferences.md](preferences.md) | Optional local preference model |`
- lab (1):
  - `docs/lab/engineering/research/round2-musical-intelligence.md:118:- **MG-283 Preference modeling:** local store of pairwise choices with provenance (user / synthetic), genre ratings, L2-regularized Bra`

### docs/metrics/ranking.md

- docs/other (1):
  - `docs/metrics/README.md:14:| [calibration.md](calibration.md), [ranking.md](ranking.md) | Calibration bands and multiobjective ranking |`
- lab (4):
  - `docs/lab/engineering/metrics-studies/round2-families.md:513:vectors are documented in [ranking.md](../../reference/metrics/ranking.md). The round-1 composite score and weight profiles are unchanged.`
  - `docs/lab/engineering/research/round2-musical-intelligence.md:109:- **MG-274 Multiobjective ranking:** Implement Pareto front, diversity archive, normalized metrics and preference-aware scoring. Gate: `
  - `docs/lab/round6/paper-code-mismatches.md:55:   Status: docs fixed, no behaviour change (6bb94756, merged 872a6615, 2026-12-03): 'docs/metrics/ranking.md' and`
  - `docs/lab/round6/paper-code-mismatches.md:247:'docs/pdf/' is noted in a dated line under that entry. 'docs/metrics/ranking.md', 'docs/guides/*', 'docs/mgl/*' and`

### docs/mgl/README.md

- tests (2):
  - `tests/r6/holdout_sealed/check_holdout_sealed.py:467:                  "date": "2026-12-04", "files_read": ["docs/mgl/README.md", "docs/samples/a.mgl"],`
  - `tests/r6/holdout_sealed/check_holdout_sealed.py:620:                "docs/mgl/README.md"):`
- docs/other (7):
  - `README.md:25:  ([MGL reference](docs/mgl/README.md)); MGL 1 has <!--count:mgl-constructs-->129 constructs.`
  - `README.md:119:| [MGL reference](docs/mgl/README.md) | The plan language, its commands and generated reference pages |`
  - `docs/README.md:9:| [mgl/](mgl/README.md) | The MGL music language: reference, coverage matrix and JSON schema |`
  - `docs/guides/song-and-album.md:103:'PARAM chord_snap = 1' to move off-chord strong-beat notes to chord tones (see the [MGL guide](../mgl/README.md)).`
  - `docs/guides/song-and-album.md:307:- [Quickstart](quickstart.md), [AI composer guide](ai-composer.md), [MGL guide](../mgl/README.md),`
  - `docs/guides/tutorial.md:141:[MGL reference](../mgl/README.md), and short pieces made this way are in [sample compositions](../samples/README.md).`
  - `docs/samples/README.md:50:style. See the [tutorial](../guides/tutorial.md) for the full workflow and the [MGL reference](../mgl/README.md) for`
- lab (24):
  - `docs/lab/eng-support/bug-audit/area-4-mgl.md:74:- Expected: same-path output refused like 'mgl registers' ('registers.same_path', docs/mgl/README.md), or at least refused when comments would be droppe`
  - `docs/lab/eng-support/bug-audit/area-4-mgl.md:122:- Impact: scripts that test for exit 4 (parse) miss non-plan files: a UTF-16 file exits 4, a binary or Markdown file exits 5 because the 'mgl.too_many_`
  - `docs/lab/eng-support/bug-audit/area-4-mgl.md:192:- Impact: 'midigenesis mgl' usage lists 'mgl validate PLAN' without '--lint [--json]' (documented in docs/mgl/README.md); 'mgl format --help' says 'err`
  - `docs/lab/eng-support/rp167-data.json:2581:     "docs/mgl/README.md",`
  - `docs/lab/engineering/autocreator.md:326:**Dependency:** MG-644. **Spec slug:** mg-649-sealed-holdout-authoring. **Scope:** Research-only, done by a fresh agent the lead spawns with this prompt and no `
  - `docs/lab/engineering/autocreator.md:1082:**Dependency:** MG-656, MG-662, MG-724, MG-726, MG-734, MG-735, MG-750, MG-651, MG-652. **Spec slug:** mg-751-agent-facing-mgl-studio-commands-and-grammar-bun.`
  - `docs/lab/engineering/rounds/round6/id-map.json:2576:        "docs/mgl/README.md"`
  - `docs/lab/engineering/rounds/round6/ledger-append.json:199:      "scope": "Research-only, done by a fresh agent the lead spawns with this prompt and no other context, and without access to the instrume`
  - `docs/lab/engineering/rounds/round6/ledger-append.json:4123:      "scope": "Group 'mgl' in the R6-061 studio table, so every MGL instrument an experiment uses is a 'midigenesis_ws studio mgl <verb>' co`
  - `docs/lab/engineering/rounds/round6/ledger-append.json:4141:        "R6 proposal files: [\"src/cli/studio_mgl.cpp\",\"src/mcp/mgl_tools.cpp\",\"tests/r6/mgl/cli/\",\"docs/mgl/README.md\"]",`
  - `docs/lab/engineering/rounds/round6/round6-plan.md:45:**Dependency:** MG-644. **Spec slug:** mg-649-sealed-holdout-authoring. **Scope:** Research-only, done by a fresh agent the lead spawns with this p`
  - `docs/lab/engineering/rounds/round6/round6-plan.md:801:**Dependency:** MG-656, MG-662, MG-724, MG-726, MG-734, MG-735, MG-750, MG-651, MG-652. **Spec slug:** mg-751-agent-facing-mgl-studio-commands-and`
  - `docs/lab/round6/ledger-proposal.json:7404:      "scope": "Group 'mgl' in the R6-061 studio table, so every MGL instrument an experiment uses is a 'midigenesis_ws studio mgl <verb>' command: 'grammar -`
  - `docs/lab/round6/ledger-proposal.json:7436:        "docs/mgl/README.md"`
  - `docs/lab/round6/ledger-proposal.json:9520:      "scope": "Research-only, done by a fresh agent the lead spawns with this prompt and no other context, and without access to the instruments: it reads no`
  - `docs/lab/round6/paper-code-mismatches.md:226:    'scripts/check_mgl_grammar_doc.py' (CTest 'docs.mgl_grammar_complete'), and 'docs/mgl/README.md' points to it;`
  - `docs/lab/round6/prompts.md:10368:Q3: Semantic rules? A: Out of the grammar; each production lists the semantic and lint codes that can follow, with a pointer to docs/mgl/README.md.`
  - `docs/lab/round6/prompts.md:10920:/speckit-plan {mg_id} (R6-173), preamble S3. Design: Group 'mgl' in the R6-061 studio table, so every MGL instrument an experiment uses is a 'midigenesis_ws studio mgl`
  - `docs/lab/round6/prompts.md:10921:Files: src/cli/studio_mgl.cpp, src/mcp/mgl_tools.cpp, tests/r6/mgl/cli/, docs/mgl/README.md. Boundary (P2): Qt-free non-core: cli, mcp.`
  - `docs/lab/round6/prompts.md:14126:/speckit-plan {mg_id} (R6-245), preamble S3. Design: Research-only, done by a fresh agent the lead spawns with this prompt and no other context, and without access to `
  - `docs/lab/round6/tools/blocks/a10_recorded_llm.py:54:MGL_DOCS = "docs/mgl/README.md, docs/mgl/mgl-1.schema.json and the docs/samples/*.mgl examples"`
  - `docs/lab/round6/tools/blocks/a8_mgl_theory.py:176:    "pointer to docs/mgl/README.md."),`
  - `docs/lab/round6/tools/blocks/a8_mgl_theory.py:362:  ["src/cli/studio_mgl.cpp", "src/mcp/mgl_tools.cpp", "tests/r6/mgl/cli/", "docs/mgl/README.md"],`
  - `docs/lab/round6/tools/blocks/a8_mgl_theory.py:372:  "docs/mgl/README.md points to the bundle so a Claude Code session can write valid MGL from the grammar instead of "`

### docs/mgl/coverage-matrix.md

- cmake (1):
  - `tests/mgl/CMakeLists.txt:91:add_test(NAME cli.mgl_coverage_drift COMMAND ${CMAKE_COMMAND} -E compare_files --ignore-eol "${MG_MGL_OUT}/coverage-matrix.md" "${PROJECT_SOURCE_DIR}/docs/mgl/coverage-matr`
- tests (2):
  - `tests/scripts/test_docs_check.py:83:    for sub, rel in (("examples", "docs/mgl/model-reference.md"), ("coverage", "docs/mgl/coverage-matrix.md")):`
  - `tests/scripts/test_docs_check.py:113:            ("GENERATED", "generated", lambda r: append(r, "docs/mgl/coverage-matrix.md", "stale line\n")),`
- scripts (1):
  - `scripts/docs_check.py:45:GENERATED = [("docs/mgl/model-reference.md", "examples"), ("docs/mgl/coverage-matrix.md", "coverage"),`
- docs/other (2):
  - `docs/mgl/README.md:11:| [coverage-matrix.md](coverage-matrix.md) | Every construct with its realization (compiled, validated or recorded) | 'midigenesis mgl coverage' |`
  - `docs/mgl/grammar.md:7:recorded only) is in [coverage-matrix.md](coverage-matrix.md); the JSON form is defined by`
- lab (2):
  - `docs/lab/eng-support/claims-code-delta.md:42:presets". Code: 'docs/mgl/coverage-matrix.md:3' lists 129 constructs; 'README.md:21' and 'docs/catalog/README.md:5'`
  - `docs/lab/eng-support/rp167-data.json:2568:     "docs/mgl/coverage-matrix.md",`

### docs/mgl/grammar.md

- cmake (1):
  - `tests/governance/CMakeLists.txt:279:    # MG-149 follow-up: docs/mgl/grammar.md names every lexer keyword (src/mgl/lexer.cpp) and every mgl example in it`
- tests (2):
  - `tests/core_standalone/mgl_check.cpp:318:        // Paper/code mismatch item 23: the quick reference states BPM, CLEAR, LOCK and TENSION as docs/mgl/grammar.md does.`
  - `tests/core_standalone/songwriter_guide_check.cpp:37:// docs/mgl/grammar.md does, and TENSION/CADENCE as realised (VOICING alone no-effect); plan.system and guide unchanged. MG-637 pins:`
- scripts (2):
  - `scripts/check_mgl_grammar_doc.py:6:Checks docs/mgl/grammar.md against the MGL lexer:`
  - `scripts/check_mgl_grammar_doc.py:26:DOC = "docs/mgl/grammar.md"`
- src (1):
  - `include/midigenesis/mgl/examples.h:18:// Paper/code mismatch item 23 (BPM, harmony LOCK and PATCH CLEAR as in docs/mgl/grammar.md; TENSION and CADENCE as`
- docs/other (4):
  - `docs/mgl/README.md:9:| [grammar.md](grammar.md) | Complete text grammar: every keyword (including 'BPM', 'CLEAR', 'LOCK', 'TENSION') and statement form with a validated example | written by hand, chec`
  - `docs/mgl/README.md:19:[grammar.md](grammar.md#keyword-index) lists every keyword with its full grammar.`
  - `docs/mgl/README.md:162:- Themes, phrases and PATCH notes are never changed by either. [grammar.md](grammar.md#section) and`
  - `docs/mgl/README.md:163:  [grammar.md](grammar.md#harmony) give the exact rules.`
- lab (5):
  - `docs/lab/eng-support/bug-audit/area-4-mgl.md:5:from docs/mgl/grammar.md, docs/mgl/model-reference.md and docs/samples/morning_canon.mgl), 'err/' (53 typical-mistake`
  - `docs/lab/eng-support/bug-audit/area-4-mgl.md:176:- Location: src/mgl/examples.cpp (examples source of model-reference.md); docs/mgl/grammar.md examples`
  - `docs/lab/eng-support/claims-code-delta.md:29:| 23 | MGL grammar | partly fixed | 'docs/mgl/grammar.md' complete (a68a277c) | 'docs/mgl/model-reference.md' still has no BPM, CLEAR, LOCK or TENSION (0 g`
  - `docs/lab/paper/manuscript.md:869:| 23 (in part): written grammar | The MG-149 grammar contract named 32 of 53 lexer keywords (Section 3.2) | a68a277c: 'docs/mgl/grammar.md' documents all 53 keywords, `
  - `docs/lab/round6/paper-code-mismatches.md:225:    (2026-12-03): 'docs/mgl/grammar.md' documents all 53 lexer keywords with validated examples, checked by`

### docs/mgl/model-reference.md

- cmake (1):
  - `tests/mgl/CMakeLists.txt:82:add_test(NAME cli.mgl_examples_drift COMMAND ${CMAKE_COMMAND} -E compare_files --ignore-eol "${MG_MGL_OUT}/model-reference.md" "${PROJECT_SOURCE_DIR}/docs/mgl/model-referen`
- tests (1):
  - `tests/scripts/test_docs_check.py:83:    for sub, rel in (("examples", "docs/mgl/model-reference.md"), ("coverage", "docs/mgl/coverage-matrix.md")):`
- scripts (2):
  - `scripts/docs_check.py:16:  generated  docs/mgl/model-reference.md, coverage-matrix.md, mgl-1.schema.json equal 'midigenesis mgl ...' output.`
  - `scripts/docs_check.py:45:GENERATED = [("docs/mgl/model-reference.md", "examples"), ("docs/mgl/coverage-matrix.md", "coverage"),`
- docs/other (3):
  - `docs/mgl/README.md:10:| [model-reference.md](model-reference.md) | Rules and eight worked examples (the quick reference given to models) | 'midigenesis mgl examples' |`
  - `docs/mgl/README.md:169:- Model providers receive [model-reference.md](model-reference.md) as the language description.`
  - `docs/mgl/grammar.md:6:to models are in [model-reference.md](model-reference.md); how each construct is realized (compiled, validated or`
- lab (9):
  - `docs/lab/eng-support/bug-audit/area-4-mgl.md:5:from docs/mgl/grammar.md, docs/mgl/model-reference.md and docs/samples/morning_canon.mgl), 'err/' (53 typical-mistake`
  - `docs/lab/eng-support/claims-code-delta.md:29:| 23 | MGL grammar | partly fixed | 'docs/mgl/grammar.md' complete (a68a277c) | 'docs/mgl/model-reference.md' still has no BPM, CLEAR, LOCK or TENSION (0 g`
  - `docs/lab/eng-support/rp167-data.json:2569:     "docs/mgl/model-reference.md",`
  - `docs/lab/round6/ledger-proposal.json:10007:        "docs/mgl/model-reference.md",`
  - `docs/lab/round6/paper-code-mismatches.md:218:    'docs/mgl/model-reference.md' does not mention BPM, CLEAR, LOCK or TENSION. (The reported "31 of 51" is a`
  - `docs/lab/round6/paper-code-mismatches.md:227:    'docs/mgl/model-reference.md' is generated by 'src/mgl/examples.cpp' and still lacks BPM, CLEAR, LOCK and TENSION.`
  - `docs/lab/round6/prompts.md:14889:Files: src/mgl/, src/mcp/, docs/mgl/model-reference.md, tests/r6/mgl_parity/. Boundary (P2): mg_core (Qt-free): mgl; Qt-free non-core: mcp.`
  - `docs/lab/round6/tools/blocks/a12_end_user_fixes.py:105:  ["src/mgl/", "src/mcp/", "docs/mgl/model-reference.md", "tests/r6/mgl_parity/"],`
  - `docs/lab/songwriter-guide.md:9:1. **Brief → plan.** Write an MGL plan (see [docs/mgl/model-reference.md](../mgl/model-reference.md)): KEY, TEMPO,`

### docs/orchestration/agent-coordination.md

(no inbound references)

### docs/orchestration/bass-specialist.md

(no inbound references)

### docs/orchestration/composition-state.md

(no inbound references)

### docs/orchestration/context-compression.md

(no inbound references)

### docs/orchestration/counterpoint-specialist.md

(no inbound references)

### docs/orchestration/critique-iteration.md

(no inbound references)

### docs/orchestration/expression-specialist.md

(no inbound references)

### docs/orchestration/form-specialist.md

(no inbound references)

### docs/orchestration/genre-specialist.md

(no inbound references)

### docs/orchestration/harmony-specialist.md

(no inbound references)

### docs/orchestration/independent-critic.md

(no inbound references)

### docs/orchestration/lead-composer.md

(no inbound references)

### docs/orchestration/melody-specialist.md

(no inbound references)

### docs/orchestration/music-theorist.md

(no inbound references)

### docs/orchestration/orchestrator.md

- docs/other (1):
  - `docs/README.md:14:| [orchestration/](orchestration/orchestrator.md) | The composer roles and how they coordinate |`

### docs/orchestration/percussion-specialist.md

(no inbound references)

### docs/orchestration/revision-specialist.md

- src (1):
  - `include/midigenesis/orchestration/revision_specialist.h:16:// or intent constraint. See docs/orchestration/revision-specialist.md.`
- docs/other (2):
  - `docs/guides/ai-composer.md:89:  'docs/orchestration/revision-specialist.md').`
  - `docs/orchestration/critique-iteration.md:16:   engine (generate and test, see [revision-specialist.md](revision-specialist.md#what-the-reviser-is-and-what-it-is-not)),`
- lab (1):
  - `docs/lab/round6/paper-code-mismatches.md:114:    Status: docs fixed at 184cb886 (merged 872a6615, 2026-12-03; 'docs/orchestration/revision-specialist.md',`

### docs/orchestration/rhythm-specialist.md

(no inbound references)

### docs/orchestration/transition-specialist.md

(no inbound references)

### docs/process/speckit.md

- docs/other (1):
  - `docs/README.md:17:| [process/](process/speckit.md) | The Spec Kit feature workflow used to develop MidiGenesis |`
- lab (1):
  - `docs/lab/engineering/reports/feature-evidence.md:36:| MG-005 | [SpecKit bootstrap](../../../../specs/005-mg-005-speckit-bootstrap) | pass | full CTest suite (see manifest) | [MG-002/20261130T022535Z](`

### docs/production/daw-import-checklist.md

- cmake (1):
  - `tests/generators/CMakeLists.txt:72:# human-only (docs/production/daw-import-checklist.md) and never a CTest result.`
- scripts (1):
  - `scripts/final_reconcile.py:119:     "docs/production/daw-import-checklist.md"),`
- src (1):
  - `src/export/production_midi.cpp:476:      << "Procedure: see docs/production/daw-import-checklist.md (Ableton Live 12: drag '" << m["song"]["file"].asString()`
- docs/other (1):
  - `docs/production/midi-production-export.md:72:- Real DAW import: human-only, see [daw-import-checklist.md](daw-import-checklist.md).`
- lab (5):
  - `docs/lab/engineering/release/final-reconciliation.json:1699:    "Owner: Round 4 owner check ABLETON-IMPORT (Ableton Live manual import of the production exports (no ledger sub-gate; MG-295 note)) is o`
  - `docs/lab/engineering/release/final-reconciliation.json:1926:        "source": "docs/production/daw-import-checklist.md",`
  - `docs/lab/engineering/release/final-reconciliation.md:89:| ABLETON-IMPORT | Ableton Live manual import of the production exports (no ledger sub-gate; MG-295 note) | none | owner-pending | 'docs/product`
  - `docs/lab/engineering/release/final-reconciliation.md:581:206. Owner: Round 4 owner check ABLETON-IMPORT (Ableton Live manual import of the production exports (no ledger sub-gate; MG-295 note)) is owne`
  - `docs/lab/engineering/rounds/round4/handoff.md:129:| ABLETON-IMPORT | Ableton Live manual import (no ledger sub-gate; MG-295 note) | import the production exports per 'docs/production/daw-import-checkl`

### docs/production/midi-production-export.md

- docs/other (1):
  - `docs/README.md:15:| [production/](production/midi-production-export.md) | MIDI production export and the DAW import checklist |`

### docs/samples/README.md

- docs/other (6):
  - `README.md:106:Short pieces made this way, with their exact commands and hashes, are in [sample compositions](docs/samples/README.md).`
  - `README.md:122:| [Sample compositions](docs/samples/README.md) | Four short pieces generated by MidiGenesis, reproducible by SHA-256 |`
  - `docs/README.md:18:| [samples/](samples/README.md) | Sample compositions (MGL and MIDI), regenerated byte-identically by the docs check |`
  - `docs/guides/tutorial.md:141:[MGL reference](../mgl/README.md), and short pieces made this way are in [sample compositions](../samples/README.md).`
  - `docs/mgl/README.md:91:$ midigenesis mgl validate samples/README.md`
  - `docs/mgl/README.md:92:samples/README.md: 1:1: error mgl.lex.unexpected_char: unexpected character '#' ...`
- lab (1):
  - `docs/lab/eng-support/bug-audit/area-4-mgl.md:123:- Reproduction (run): 'midigenesis mgl validate err/utf16.mgl' → exit 4 (2 'mgl.lex.invalid_utf8'); 'midigenesis mgl validate err/junk_binary.mgl' → ex`

### examples/README.md

- scripts (1):
  - `scripts/docs_check.py:41:DOC_FILES = ["README.md", "examples/README.md"]`
- docs/other (3):
  - `README.md:107:Batch examples: [examples/](examples/README.md).`
  - `docs/guides/tutorial.md:5:an empty folder that holds a copy of [examples/](../../examples/README.md); the output lines shown are checked, and`
  - `docs/guides/tutorial.md:117:See [examples/](../../examples/README.md) for the config format. Batch bundles skip 'preview.wav'.`

### tests/r6/critique/stored/README.md

- lab (5):
  - `docs/lab/engineering/rounds/round6/id-map.json:684:        "tests/r6/critique/stored/README.md"`
  - `docs/lab/engineering/rounds/round6/ledger-append.json:1070:        "R6 proposal evidence_expected: [\"tests/r6/critique/stored/manifest.json\",\"tests/r6/critique/stored/README.md\"]",`
  - `docs/lab/round6/ledger-proposal.json:6837:        "tests/r6/critique/stored/README.md"`
  - `docs/lab/round6/prompts.md:9983:Deliverables: tests/r6/critique/stored/manifest.json, tests/r6/critique/stored/README.md. Evidence: test logs.`
  - `docs/lab/round6/tools/blocks/a6_cost_critique.py:303:  ["tests/r6/critique/stored/manifest.json", "tests/r6/critique/stored/README.md"],`

### tests/r6/paper/citations/fixtures/paper/SOURCES.md

(no inbound references)

### tests/r6/paper/citations/fixtures/paper/manuscript.md

- lab (15):
  - `docs/lab/eng-support/claims-code-delta.md:33:**N1. Runnable roles: 14, not 9** (paper-relevant). Claim: 'docs/lab/paper/manuscript.md:126,237,282,1273' "9 run".`
  - `docs/lab/engineering/autocreator.md:1614:**Dependency:** MG-821, MG-651, MG-652. **Spec slug:** mg-824-manuscript-drift-check. **Scope:** 'python -I scripts/r6/paper/drift_check.py --manuscript docs/l`
  - `docs/lab/engineering/research/research.md:13:- [Seed literature](../../paper/seed-literature.md), [evidence register](../../paper/evidence-register.json), [ledger](../../paper/ledger.json), [manuscrip`
  - `docs/lab/engineering/rounds/round6/ledger-append.json:7224:      "scope": "'python -I scripts/r6/paper/drift_check.py --manuscript docs/lab/paper/manuscript.md --tables docs/lab/engineering/rounds/rou`
  - `docs/lab/engineering/rounds/round6/round6-plan.md:1333:**Dependency:** MG-821, MG-651, MG-652. **Spec slug:** mg-824-manuscript-drift-check. **Scope:** 'python -I scripts/r6/paper/drift_check.py --man`
  - `docs/lab/paper/archive/reread-audit/READER-BRIEF.md:40:- Manuscript at the pin: 'git -C <worktree> show 541a5aa63529c2e68a7f053bdf3e2947de6f44e3:docs/lab/paper/manuscript.md'`
  - `docs/lab/paper/manuscript-node-audit.md:3:Scope: docs/lab/paper/manuscript.md (research/paper worktree) against docs/lab/paper/argument-nodes/C01-C20.md`
  - `docs/lab/paper/tools/reread_audit.py:13:next line; the reported line is the one holding the surname. Line numbers refer to docs/lab/paper/manuscript.md at`
  - `docs/lab/paper/tools/reread_audit.py:14:the manifest pin (read with 'git show <pin>:docs/lab/paper/manuscript.md'; the working file is used only when git`
  - `docs/lab/paper/tools/reread_audit.py:33:MANUSCRIPT_REL = "docs/lab/paper/manuscript.md"`
  - `docs/lab/round6/ledger-proposal.json:4124:      "scope": "'python -I scripts/r6/paper/drift_check.py --manuscript docs/lab/paper/manuscript.md --tables docs/lab/engineering/rounds/round6/evidence-rele`
  - `docs/lab/round6/prompts.md:5820:/speckit-plan {mg_id} (R6-083), preamble S3. Design: 'python -I scripts/r6/paper/drift_check.py --manuscript docs/lab/paper/manuscript.md --tables docs/lab/engineering/`
  - `docs/lab/round6/prompts.md:5822:Data and fixtures: Fixture manuscripts built from a copy of docs/lab/paper/manuscript.md with synthetic fragments in tests/r6/paper/drift/fixtures/.`
  - `docs/lab/round6/tools/blocks/a1_evidence_pipeline.py:336:  "'python -I scripts/r6/paper/drift_check.py --manuscript docs/lab/paper/manuscript.md --tables "`
  - `docs/lab/round6/tools/blocks/a1_evidence_pipeline.py:355:  "Fixture manuscripts built from a copy of docs/lab/paper/manuscript.md with synthetic fragments in "`

### docs/architecture/dependency-rules.json

- scripts (2):
  - `scripts/arch_check.py:7:edges in every CMakeLists.txt against docs/architecture/dependency-rules.json, with link rules applied`
  - `scripts/guide_facts_check.py:382:RULES_FILE = "docs/architecture/dependency-rules.json"`
- docs/other (3):
  - `docs/guides/developer-architecture.md:6:machine-readable rule file 'docs/architecture/dependency-rules.json', which 'python -I scripts/arch_check.py' enforces`
  - `docs/guides/developer-architecture.md:119:Every rule of 'docs/architecture/dependency-rules.json', with the ADR that decides it.`
  - `docs/architecture/boundaries.md:41:service. The layer contract is machine-readable in [dependency-rules.json](dependency-rules.json) and`
- lab (1):
  - `docs/lab/eng-support/rp167-data.json:1517:     "docs/architecture/dependency-rules.json",`

### docs/catalog/fixtures.json

- cmake (2):
  - `tests/catalog/CMakeLists.txt:48:    "-DFIXTURES=${PROJECT_SOURCE_DIR}/docs/catalog/fixtures.json" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/catalog_reachability.cmake")`
  - `tests/cli/catalog_reachability.cmake:3:# (docs/catalog/fixtures.json, read here with CMake's own JSON parser, independent of the C++ code).`
- tests (12):
  - `tests/scripts/test_baseline_tool.py:19:        for rel in ("docs/lab/engineering/benchmarks/round1-baseline.json", "docs/catalog/fixtures.json"):`
  - `tests/tools/baseline_tool.cpp:186:        auto fixtures = readText(repo + "/docs/catalog/fixtures.json");`
  - `tests/tools/catalog_tool.cpp:204:    if (!readFile(catalogDir(root) / "fixtures.json", fixturesText)) { std::fprintf(stderr, "docs/catalog/fixtures.json missing\n"); return 1; }`
  - `tests/tools/catalog_tool.cpp:206:    if (!fj) { std::fprintf(stderr, "docs/catalog/fixtures.json does not parse\n"); return 1; }`
  - `tests/tools/catalog_tool.cpp:242:    md += "- Committed fixture matches ('docs/catalog/fixtures.json'): " + std::to_string(fixtureMatches) + "\n";`
  - `tests/tools/lab_tool.cpp:173:        if (!j) problems.push_back("docs/catalog/fixtures.json unreadable");`
  - `tests/tools/lab_tool.cpp:182:    } else problems.push_back("docs/catalog/fixtures.json missing");`
  - `tests/tools/regression_tool.cpp:432:    if (!readText(repo / "docs/catalog/fixtures.json", text)) { fail("docs/catalog/fixtures.json unreadable"); return failed; }`
  - `tests/tools/regression_tool.cpp:434:    if (!cj) { fail("docs/catalog/fixtures.json does not parse"); return failed; }`
  - `tests/tools/regression_tool.cpp:444:            fail(std::string("catalog.") + id + ": differs from docs/catalog/fixtures.json");`
  - `tests/unit/test_catalog.cpp:76:        std::ifstream f(std::string(MG_FIXTURE_DIR) + "/../../docs/catalog/fixtures.json", std::ios::binary);`
  - `tests/unit/test_catalog.cpp:77:        QVERIFY2(f.good(), "docs/catalog/fixtures.json missing (generate with catalog_tool)");`
- docs/other (3):
  - `docs/catalog/integration.md:11:- Committed fixture matches ('docs/catalog/fixtures.json'): 292`
  - `docs/guides/regression-library.md:40:'docs/catalog/fixtures.json'. A missing file or entry fails the check.`
  - `docs/catalog/README.md:14:| [fixtures.json](fixtures.json) | Fixture fingerprint of every strategy; 'catalog.cli_reachability' reruns each id from the CLI |`
- lab (2):
  - `docs/lab/eng-support/rp167-data.json:1070:     "docs/catalog/fixtures.json",`
  - `docs/lab/round6/inventory.md:715:| R1 | **Pinning removes one failure class; X1 one machine.** X1: 72/72 'generate' and 60/60 'mgl compile' pairs byte-identical on one machine, one build. Cross-machin`

### docs/cli/schema/studio-envelope.schema.json

- cmake (2):
  - `tests/cli/CMakeLists.txt:173:        --schema "${PROJECT_SOURCE_DIR}/docs/cli/schema/studio-envelope.schema.json")`
  - `tests/core/CMakeLists.txt:246:         "${PROJECT_SOURCE_DIR}/docs/cli/schema/studio-envelope.schema.json" "${_mg_r6_song}" "${_mg_r6_work}/envelope")`
- tests (1):
  - `tests/cli/studio/core/studio_core_check.cpp:71:// Minimal JSON-schema validator for the keywords docs/cli/schema/studio-envelope.schema.json uses.`
- docs/other (1):
  - `docs/cli/studio-cli.md:52:Response (schema: [schema/studio-envelope.schema.json](schema/studio-envelope.schema.json)):`
- lab (11):
  - `docs/lab/engineering/autocreator.md:426:**Dependency:** MG-644, MG-645, MG-651, MG-652. **Spec slug:** mg-662-studio-cli-core-command-family-json-envelope-exi. **Scope:** Add the 'midigenesis_ws studi`
  - `docs/lab/engineering/rounds/round6/id-map.json:451:        "docs/cli/schema/studio-envelope.schema.json",`
  - `docs/lab/engineering/rounds/round6/ledger-append.json:676:      "acceptance": "Envelope validates against docs/cli/schema/studio-envelope.schema.json; every error code maps to exactly one documented e`
  - `docs/lab/engineering/rounds/round6/ledger-append.json:693:        "R6 proposal files: [\"src/cli/studio_core.cpp\",\"src/cli/studio_core.h\",\"src/cli/studio_sources.cmake\",\"src/cli_ws/studio_host.c`
  - `docs/lab/engineering/rounds/round6/round6-plan.md:145:**Dependency:** MG-644, MG-645, MG-651, MG-652. **Spec slug:** mg-662-studio-cli-core-command-family-json-envelope-exi. **Scope:** Add the 'midige`
  - `docs/lab/round6/ledger-proposal.json:3220:      "acceptance": "Envelope validates against docs/cli/schema/studio-envelope.schema.json; every error code maps to exactly one documented exit code and a r`
  - `docs/lab/round6/ledger-proposal.json:3256:        "docs/cli/schema/studio-envelope.schema.json",`
  - `docs/lab/round6/prompts.md:4318:Acceptance scenarios: Envelope validates against docs/cli/schema/studio-envelope.schema.json; every error code maps to exactly one documented exit code and a registered`
  - `docs/lab/round6/prompts.md:4337:Files: src/cli/studio_core.cpp, src/cli/studio_core.h, src/cli/studio_sources.cmake, src/cli_ws/studio_host.cpp, src/cli_ws/CMakeLists.txt, src/cli/studio_core_host_mai`
  - `docs/lab/round6/tools/blocks/a0_studio_cli.py:88:   "src/cli_ws/CMakeLists.txt", "src/cli/studio_core_host_main.cpp", "src/CMakeLists.txt", "docs/cli/studio-cli.md", "docs/cli/schema/studio-envelope.s`
  - `docs/lab/round6/tools/blocks/a0_studio_cli.py:114:  "Envelope validates against docs/cli/schema/studio-envelope.schema.json; every error code maps to exactly one "`

### docs/licenses/dependencies.json

- scripts (1):
  - `scripts/sbom.py:8:  * docs/licenses/dependencies.json  runtime dependencies and build tools (facts, versions, licenses)`
- src (1):
  - `src/export/package.cpp:549:    j["dependencies"] = "see docs/licenses/dependencies.json";`
- docs/other (3):
  - `README.md:129:| [Licenses](docs/licenses/THIRD_PARTY_NOTICES.md) | Third-party notices and [dependencies](docs/licenses/dependencies.json) |`
  - `docs/guides/visual-bridge.md:128:  official GLEW 2.3.1 Windows binaries); see 'docs/licenses/dependencies.json'.`
  - `docs/licenses/THIRD_PARTY_NOTICES.md:60:development host: libprojectM 4.1.8, GLEW 2.3.1 (see 'dependencies.json').`
- lab (3):
  - `docs/lab/eng-support/rp167-data.json:1141:     "docs/licenses/dependencies.json",`
  - `docs/lab/engineering/README.md:47:package) and 'docs/licenses/dependencies.json' (named in package manifests and the SBOM), the guides, MGL, MCP,`
  - `docs/lab/engineering/reports/feature-evidence.md:34:| MG-003 | [Dependency manifest](../../../../specs/003-mg-003-dependency-manifest) | pass | full CTest suite (see manifest) | [MG-002/20261130T02253`

### docs/mcp/tool-registry.schema.json

- tests (3):
  - `tests/core_standalone/mcp_check.cpp:46:    auto schema = mg::Json::parse(mgtest::readText(std::string(MG_DOCS_DIR) + "/mcp/tool-registry.schema.json"));`
  - `tests/unit/test_mcp_registry.cpp:2:// output schema, closed capability set, one side-effect class). The export validates against docs/mcp/tool-registry.schema.json;`
  - `tests/unit/test_mcp_registry.cpp:92:    const Json schema = loadJson(std::string(MG_DOCS_DIR) + "/mcp/tool-registry.schema.json");`
- src (1):
  - `include/midigenesis/mcp/tool_registry.h:3:// docs/mcp/tool-registry.schema.json. Every tool is a typed musical contract: stable name, title, description, version,`
- docs/other (1):
  - `docs/mcp/protocol.md:103:['tool-registry.schema.json'](tool-registry.schema.json) (tests validate every export against it).`

### docs/metrics/metric-registry.json

- cmake (2):
  - `tests/cli/CMakeLists.txt:63:           $<TARGET_FILE:midigenesis> "${MG_CLI_OUT}/ref.mgproj" "${PROJECT_SOURCE_DIR}/docs/metrics/metric-registry.json")`
  - `tests/r6_metric_validity.cmake:10:# from docs/metrics/metric-registry.json (kept equal to the registry by core.metric_baseline); negative self-checks.`
- tests (4):
  - `tests/r6/style_bands/check_style_band_sources.py:5:(docs/metrics/metric-registry.json) and the built-in C++ table (src/analysis/metric_style.cpp):`
  - `tests/r6/style_bands/check_style_band_sources.py:28:REGISTRY = ROOT / "docs/metrics/metric-registry.json"`
  - `tests/scripts/analyze_all_check.py:5:metric of the registry export (docs/metrics/metric-registry.json, kept in sync by core.metric_baseline), with the same`
  - `tests/scripts/test_protocol_check.py:27:        self.write("docs/metrics/metric-registry.json", json.dumps({"metrics": [{"id": "harmony.cadence_strength"}, {"id": "melody.stepwise_ratio"}]}))`
- scripts (3):
  - `scripts/metric_validity_table.py:3:Renders docs/lab/engineering/rounds/round6/metric-validity.md from the registry export docs/metrics/metric-registry.json`
  - `scripts/metric_validity_table.py:66:        "Generated by 'python -I scripts/metric_validity_table.py write' from 'docs/metrics/metric-registry.json' "`
  - `scripts/protocol_check.py:9:        against docs/metrics/metric-registry.json, arms, analysis plan, original prompt sets (disjoint by id`
- docs/other (2):
  - `docs/metrics/metric-schema-v1.json:5:  "description": "Schema of docs/metrics/metric-registry.json, generated by metric_tool from src/analysis/metric_registry.cpp. Metric values are explained estimate`
  - `docs/metrics/README.md:11:| [metric-registry.json](metric-registry.json), [metric-schema-v1.json](metric-schema-v1.json) | Machine-readable registry and its schema |`
- lab (2):
  - `docs/lab/engineering/metrics-studies/baseline-audit.md:6:in the generated [metric-catalog.md](../../reference/metrics/metric-catalog.md) and [metric-registry.json](../../../metrics/metric-registry.json)`
  - `docs/lab/engineering/rounds/round6/metric-validity.md:3:Generated by 'python -I scripts/metric_validity_table.py write' from 'docs/metrics/metric-registry.json' (the registry export, kept equal to 'sr`

### docs/metrics/metric-schema-v1.json

- docs/other (1):
  - `docs/metrics/README.md:11:| [metric-registry.json](metric-registry.json), [metric-schema-v1.json](metric-schema-v1.json) | Machine-readable registry and its schema |`
- lab (1):
  - `docs/lab/engineering/metrics-studies/baseline-audit.md:7:(schema: [metric-schema-v1.json](../../../metrics/metric-schema-v1.json)).`

### docs/mgl/mgl-1.schema.json

- cmake (1):
  - `tests/mgl/CMakeLists.txt:81:add_test(NAME cli.mgl_schema_drift COMMAND ${CMAKE_COMMAND} -E compare_files --ignore-eol "${MG_MGL_OUT}/mgl-1.schema.json" "${PROJECT_SOURCE_DIR}/docs/mgl/mgl-1.schema.jso`
- scripts (1):
  - `scripts/docs_check.py:46:             ("docs/mgl/mgl-1.schema.json", "schema")]`
- docs/other (2):
  - `docs/mgl/README.md:12:| [mgl-1.schema.json](mgl-1.schema.json) | JSON Schema of the JSON form of MGL 1 | 'midigenesis mgl schema' |`
  - `docs/mgl/grammar.md:8:[mgl-1.schema.json](mgl-1.schema.json).`
- lab (7):
  - `docs/lab/engineering/autocreator.md:326:**Dependency:** MG-644. **Spec slug:** mg-649-sealed-holdout-authoring. **Scope:** Research-only, done by a fresh agent the lead spawns with this prompt and no `
  - `docs/lab/engineering/rounds/round6/ledger-append.json:199:      "scope": "Research-only, done by a fresh agent the lead spawns with this prompt and no other context, and without access to the instrume`
  - `docs/lab/engineering/rounds/round6/round6-plan.md:45:**Dependency:** MG-644. **Spec slug:** mg-649-sealed-holdout-authoring. **Scope:** Research-only, done by a fresh agent the lead spawns with this p`
  - `docs/lab/round6/ledger-proposal.json:9520:      "scope": "Research-only, done by a fresh agent the lead spawns with this prompt and no other context, and without access to the instruments: it reads no`
  - `docs/lab/round6/prompts.md:14126:/speckit-plan {mg_id} (R6-245), preamble S3. Design: Research-only, done by a fresh agent the lead spawns with this prompt and no other context, and without access to `
  - `docs/lab/round6/tools/blocks/a10_recorded_llm.py:54:MGL_DOCS = "docs/mgl/README.md, docs/mgl/mgl-1.schema.json and the docs/samples/*.mgl examples"`
  - `docs/lab/round6/tools/blocks/a8_mgl_theory.py:34:  failure checks; MG-163 ships the JSON Schema (docs/mgl/mgl-1.schema.json, 'mgl schema'); MG-156 ships the canonical`

### docs/samples/ambient_piano_sketch.mid

- docs/other (3):
  - `docs/samples/README.md:8:| [ambient_piano_sketch.mid](ambient_piano_sketch.mid) | genre profile 'ambient_piano' | 16 | 2 | 300 |`
  - `docs/samples/README.md:29:$ midigenesis generate --preset ambient_piano --form a:8,b:8 --seed 300 --title "Ambient piano sketch" --out ambient_piano_sketch.mid`
  - `docs/samples/README.md:30:wrote ambient_piano_sketch.mid bars=16 tracks=2 notes=108 seconds=58.1818 engine=algorithmic`

### docs/samples/cool_jazz_sketch.mid

- docs/other (4):
  - `docs/metrics/README.md:26:$ midigenesis analyze samples/cool_jazz_sketch.mid --weights jazz`
  - `docs/samples/README.md:10:| [cool_jazz_sketch.mid](cool_jazz_sketch.mid) | genre profile 'cool_jazz' | 16 | 4 | 302 |`
  - `docs/samples/README.md:33:$ midigenesis generate --preset cool_jazz --form a1:8,a2:8 --seed 302 --title "Cool jazz sketch" --out cool_jazz_sketch.mid`
  - `docs/samples/README.md:34:wrote cool_jazz_sketch.mid bars=16 tracks=4 notes=559 seconds=32 engine=algorithmic`

### docs/samples/folk_waltz_sketch.mid

- docs/other (3):
  - `docs/samples/README.md:9:| [folk_waltz_sketch.mid](folk_waltz_sketch.mid) | genre profile 'folk_waltz' (3/4) | 16 | 3 | 301 |`
  - `docs/samples/README.md:31:$ midigenesis generate --preset folk_waltz --form verse:8,chorus:8 --seed 301 --title "Folk waltz sketch" --out folk_waltz_sketch.mid`
  - `docs/samples/README.md:32:wrote folk_waltz_sketch.mid bars=16 tracks=3 notes=222 seconds=30 engine=algorithmic`

### docs/samples/morning_canon.mgl

- docs/other (19):
  - `docs/guides/song-and-album.md:77:$ midigenesis mgl validate samples/morning_canon.mgl`
  - `docs/guides/song-and-album.md:78:ok samples/morning_canon.mgl warnings=0 notes=0`
  - `docs/guides/song-and-album.md:92:$ midigenesis mgl validate samples/morning_canon.mgl --lint`
  - `docs/guides/song-and-album.md:94:lint samples/morning_canon.mgl errors=... warnings=...`
  - `docs/guides/song-and-album.md:106:$ midigenesis mgl compile samples/morning_canon.mgl --seed 303 --out song.mid --project song.mgproj`
  - `docs/mgl/README.md:57:The sample plan [morning_canon.mgl](../samples/morning_canon.mgl) (written for this repository) is used below; the`
  - `docs/mgl/README.md:62:$ midigenesis mgl validate samples/morning_canon.mgl`
  - `docs/mgl/README.md:63:ok samples/morning_canon.mgl warnings=0 notes=0`
  - `docs/mgl/README.md:64:$ midigenesis mgl format samples/morning_canon.mgl --check`
  - `docs/mgl/README.md:65:canonical samples/morning_canon.mgl`
  - `docs/mgl/README.md:67:$ midigenesis mgl compile samples/morning_canon.mgl --seed 303 --out canon.mid --project canon.mgproj`
  - `docs/mgl/README.md:70:$ midigenesis mgl revision samples/morning_canon.mgl canon.mgproj`
  - `docs/mgl/README.md:79:$ midigenesis mgl compile samples/morning_canon.mgl --seed 303 --out canon.mid`
  - `docs/samples/README.md:41:$ midigenesis mgl validate samples/morning_canon.mgl`
  - `docs/samples/README.md:42:ok samples/morning_canon.mgl warnings=0 notes=0`
  - `docs/samples/README.md:43:$ midigenesis mgl compile samples/morning_canon.mgl --seed 303 --out morning_canon.mid`
  - `docs/samples/samples.json:78:        "samples/morning_canon.mgl",`
  - `docs/samples/README.md:11:| [morning_canon.mid](morning_canon.mid) | MGL plan [morning_canon.mgl](morning_canon.mgl) | 8 | 4 | 303 |`
  - `docs/samples/samples.json:87:      "notes": "MGL plan morning_canon.mgl written for this repository: a theme and its transposed retrograde over a pad and bass."`
- lab (6):
  - `docs/lab/eng-support/bug-audit/area-4-mgl.md:5:from docs/mgl/grammar.md, docs/mgl/model-reference.md and docs/samples/morning_canon.mgl), 'err/' (53 typical-mistake`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:85:### F8-06 [minor] The song-and-album guide uses 'samples/morning_canon.mgl', a path that does not exist for a user`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:86:- Impact: the S1, S1.5 and S3 commands fail with "cannot read" for anyone running them from the repository root or an install; the file is docs/samples`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:87:- Reproduction (trace): 'ls samples/morning_canon.mgl' at the repository root → no such file; 'find -name morning_canon.mgl' → ./docs/samples/morning_c`
  - `docs/lab/eng-support/bug-audit/area-8-docs.md:207:- Reproduction (run): 'midigenesis mgl validate samples/morning_canon.mgl --lint' → observed: 'lint samples/morning_canon.mgl errors=0 warnings=5' the`
  - `docs/lab/eng-support/bug-audit/summary.md:130:| F8-06 | minor | The song-and-album guide uses 'samples/morning_canon.mgl', a path that does not exist for a user | minor batch (chore list per area) |`

### docs/samples/morning_canon.mid

- docs/other (5):
  - `docs/guides/workspace-format.md:201:$ midigenesis_ws import samples/morning_canon.mid --into canon.mgworkspace --title "Canon"`
  - `docs/samples/README.md:11:| [morning_canon.mid](morning_canon.mid) | MGL plan [morning_canon.mgl](morning_canon.mgl) | 8 | 4 | 303 |`
  - `docs/samples/README.md:43:$ midigenesis mgl compile samples/morning_canon.mgl --seed 303 --out morning_canon.mid`
  - `docs/samples/README.md:44:wrote morning_canon.mid tracks=4 notes=144 bars=8 seed=303`
  - `docs/samples/README.md:45:$ midigenesis validate morning_canon.mid`

### docs/samples/samples.json

- tests (1):
  - `tests/scripts/test_docs_check.py:59:    write(root, "docs/samples/samples.json", json.dumps({"schema": "midigenesis.samples", "version": 1, "samples": samples}))`
- scripts (2):
  - `scripts/docs_check.py:19:  samples    docs/samples/samples.json: every sample regenerates byte-identically (SHA-256).`
  - `scripts/docs_check.py:382:        rel = "docs/samples/samples.json"`
- docs/other (3):
  - `.gitattributes:9:# MG-300 sample compositions: SHA-256 recorded in docs/samples/samples.json; the MGL plan is compiled as-is`
  - `docs/samples/README.md:13:Exact commands, SHA-256 and sizes are recorded in [samples.json](samples.json). The documentation checker`
  - `docs/samples/README.md:16:'samples.json' and commit both.`
