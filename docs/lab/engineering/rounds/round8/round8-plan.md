# Round 8 plan: MG-1000..MG-1110 (allocated on round8/integ)

Allocated by the lead on round8/integ, 2026-12-09, as the owner approved ("Keep all 102"). Source: `docs/lab/engineering/rounds/round8/planning/allocation-draft.md` at b86d937d8 on round8/plan-f27-f06; one entry per draft row, same id, scope, acceptance ids and predecessors. The acceptance ids are the R8Fnn-ACnn criteria of `round8-master-plan.md` section 6 (on round8/refactor). MG-994..MG-999 stay unused. mg_ledger reads this file after `docs/lab/engineering/autocreator.md`; the ledger records live only on round8/integ until the merge into main after the X06 closeout.

Extended 2026-12-09 from 102 to 104 features as the owner approved in the PM session ("Add MG-1102 and 1103 (Recommended)"): MG-1102 and MG-1103 are appended after MG-1101 from the research handoff `docs/lab/research-review-audit/rev10-round8-handoff.md` (on research/paper at 32c168faf; items S-2 + S-7 and S-10), so no earlier entry changes. Owner decision S-12 is option B: no chord export change and no feature for it.

Extended again 2026-12-09 from 104 to 109 features as the owner approved in the PM session ("Add all three (Recommended)" for MG-1104..MG-1106 from `docs/lab/research-review-audit/rev12-construct-checks.md` on research/paper at 51932a979; "Add both (Recommended)" for MG-1107 and MG-1108 from `docs/lab/paper/findings-backlog.md` FB-024 and FB-028 at c26ed7ecb): appended after MG-1103, so no earlier entry changes.

Extended a third time 2026-12-09 from 109 to 110 features as the owner approved in the PM session ("i agree, as you recommneded"): MG-1109 is appended after MG-1108 from `docs/lab/research-review-audit/option3-400-proposal.md` (research/paper at f0037281d) and `docs/lab/research-review-audit/design-gap-routes.md` (research/paper at d00a009aa), so no earlier entry changes.

Extended a fourth time 2026-12-09 from 110 to 111 features as the owner approved in the PM session ("Add MG-1110 (Recommended)"): MG-1110 is appended after MG-1109 from `docs/lab/paper/findings-backlog.md` FB-076 (research/paper at 88ef63c85), so no earlier entry changes.

Dependency lines name only earlier ids: the ledger validator refuses a predecessor that is not earlier in the plan. A draft predecessor with a later id, and every condition that is not an id (the four-digit chore, X06, research or owner decisions, run windows), is kept in the entry's scope under "Draft predecessors" and "Later-id ordering". Soft predecessors with earlier ids are listed in the Dependency line, because the draft needs them before pass.

### Phase — Round 8 wave 1, G1 governance tools (tools/ledger, new repo_check checks)

#### MG-1000 — F01-a MG-769 pass record check and owner authority matrix

**Dependency:** none. **Spec slug:** mg-1000-mg-769-pass-record-check. **Scope:** MG-769 pass record check (original T015-T023 + freeze-env); owner authority matrix before/after X06. Handle F01-a; group G1 (Wave 1). Start: PRE. Files: tools/repo_check/checks/freeze_pass.cpp (new), tests/governance/r8/ (creates the folder). Shared files: S1. Draft predecessors: chore. **Acceptance:** R8F01-AC03, AC04 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1001 — F01-b Ledger roundtrip, stale concurrent allocation refusal, status accounting

**Dependency:** none. **Spec slug:** mg-1001-ledger-roundtrip-status-accounting. **Scope:** old ledger roundtrip, concurrent allocation with stale ledger refused, status accounting (original pass, successor, retired). AC02 already belongs to the chore. Handle F01-b; group G1 (Wave 1). Start: PRE. Files: mg_ledger tests on fixtures (main ledger untouched). Shared files: S2. Draft predecessors: chore. **Acceptance:** R8F01-AC01, AC05, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1002 — F04 Integration review: ref drift, authorized cherry-picks, allowed paths

**Dependency:** none. **Spec slug:** mg-1002-integration-review. **Scope:** integration review: ref drift, authorized macOS cherry-picks only, unexpected file outside allowed paths; reuses the kept-branches audit. Handle F04; group G1 (Wave 1). Start: PRE. Files: cmake/integration_review.cmake (new), tests/governance/r8/integration_*. Shared files: S1. Draft predecessors: chore. **Acceptance:** R8F04-AC01, AC03, AC05 (AC02, AC04, AC06 runbook text drafted for the lead) (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1003 — F02-a Reachable spec history read API

**Dependency:** MG-1001. **Spec slug:** mg-1003-reachable-spec-history-read-api. **Scope:** reachable spec history read API (`spec_record`), citation mapping, squash negative control, shallow clone, missing metadata; spec reader census check. Handle F02-a; group G1 (Wave 1). Start: PRE. Files: tools/ledger/spec_history.* (new), tools/repo_check/checks/spec_readers.cpp (new), tests/ledger_cpp/spec_history/*. Shared files: S2. Draft predecessors: chore, MG-1001; MG-1006 (soft: dynamic read trace before the reader list is declared complete). Later-id ordering (kept out of the Dependency line): MG-1006. **Acceptance:** R8F02-AC01, AC02, AC03, AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1004 — F03-a Disposition table for every governance check

**Dependency:** MG-1000. **Spec slug:** mg-1004-disposition-table-every-governance-check. **Scope:** disposition table for every governance check (invariant, consumers, mutation group); oracle isolation negative configure; test honesty planted runners. Handle F03-a; group G1 (Wave 1). Start: PRE. Files: tests/governance/dispositions.json (new), tools/repo_check dispositions command. Shared files: S1, S11. Draft predecessors: MG-1005 (census baseline), MG-1000. Later-id ordering (kept out of the Dependency line): MG-1005. **Acceptance:** R8F03-AC05, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

### Phase — Round 8 wave 1, G2 census and baseline

#### MG-1005 — F05-a `mg_repo_check test-census` from the ctest json-v1 reader

**Dependency:** none. **Spec slug:** mg-1005-mg-repo-check-test-census. **Scope:** `mg_repo_check test-census` from the ctest json-v1 reader (the 2,007-test denominator), restricted paths. Handle F05-a; group G2 (Wave 1). Start: PRE (core/Linux/macOS lists from CI artifacts or with the lead's configure-only permission). Files: tools/repo_check/checks/test_census.cpp, helpers/ctest_json.cpp (new); windows_only_labels.cpp, test_honesty.cpp (reader swap only). Shared files: S1. Draft predecessors: chore. **Acceptance:** R8F05-AC02, AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1006 — F05-b LOC classification, docs-read trace, regex census, dependency graph

**Dependency:** MG-1005. **Spec slug:** mg-1006-loc-classification-docs-read-trace. **Scope:** LOC classification, dynamic docs-read trace, regex census, include/link dependency graph. Handle F05-b; group G2 (Wave 1). Start: PRE (trace on a dev build through the token). Files: loc/regex census checks, census data folder. Shared files: S1. Draft predecessors: MG-1005. **Acceptance:** R8F05-AC01, AC03, AC04, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1007 — F24-a Capability catalog TSV per preset/platform

**Dependency:** MG-1005. **Spec slug:** mg-1007-capability-catalog-tsv-per-preset. **Scope:** capability catalog TSV per preset/platform; coverage denominator; honesty checks. Handle F24-a; group G2 (Wave 1). Start: PRE. Files: catalog TSV beside the census output, tests/governance/r8/catalog_*. Shared files: S1. Draft predecessors: MG-1005. **Acceptance:** R8F24-AC01, AC05, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1008 — F27-F (F28) Build and generation timing tooling

**Dependency:** MG-1005. **Spec slug:** mg-1008-build-timing-tooling. **Scope:** clean/warm, edit-loop, full-gate, sketch, variant/export timing tooling; samples in a quiet window. Handle F27-F (F28); group G2 (Wave 1). Start: PRE (tooling); WIN (samples). Files: cmake/build_timing.cmake, cmake/perf_runner_common.cmake, timing presets (P9). Shared files: S4. Draft predecessors: MG-1005. **Acceptance:** R8F28-AC01..AC03 tooling, AC04..AC06 samples (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1009 — F06-a Repeatable baseline, timing hygiene, coverage denominator

**Dependency:** MG-1005, MG-1008. **Spec slug:** mg-1009-repeatable-baseline-timing-hygiene-coverage. **Scope:** repeatable baseline, timing hygiene, coverage denominator; timing summary. Handle F06-a; group G2 (Wave 1). Start: PRE (tooling); WIN (samples). Files: tools/repo_check/checks/timing_summary.cpp (new), tests/governance/r8/baseline_*. Shared files: S1. Draft predecessors: MG-1005, MG-1008. **Acceptance:** R8F06-AC01, AC02, AC03 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1010 — F06-b Musical, DAW and cost baselines

**Dependency:** MG-1009. **Spec slug:** mg-1010-musical-daw-cost-baselines. **Scope:** musical baseline (current outputs on dev fixtures, the parity arm for F13..F20), DAW baseline, cost baseline. Handle F06-b; group G2 (Wave 1). Start: PRE (AC04 on dev fixtures); WIN (AC05 DAW host and owner session); X06 (AC06). Files: baseline data (location per F06 Q1). Shared files: none. Draft predecessors: MG-1009. **Acceptance:** R8F06-AC04, AC05, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

### Phase — Round 8 wave 1, G3 build and CI

#### MG-1011 — F27-A CI signal: concurrency and cancel policy

**Dependency:** none. **Spec slug:** mg-1011-ci-signal-concurrency-cancel-policy. **Scope:** CI signal: concurrency and cancel policy (81 of the last 100 runs were cancelled), shard queueing, a cancelled compile shard must not turn a run red, macOS runtime, Linux job. Handle F27-A; group G3 (Wave 1). Start: PRE (on the branch; push cadence is the owner's decision). Files: .github/workflows/*.yml. Shared files: S3. Draft predecessors: chore. **Acceptance:** R8F27-AC04, AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1012 — F27-B Byte-equal release-folder manifest

**Dependency:** MG-1011. **Spec slug:** mg-1012-byte-equal-release-folder-manifest. **Scope:** byte-equal release-folder manifest ("sha256 size path") from two build folders, checked in CI. /Brepro is already on; the work adds path embedding (/d1trimfile, /PDBALTPATH, -ffile-prefix-map) and timestamps. Handle F27-B; group G3 (Wave 1). Start: PRE (implementation); WIN (localisation on new dev rebuilds, never out/r6-evidence); X06 (fixed build root, post-X06 study build only). Files: cmake/MidiGenesisCompilerFlags.cmake (repro block), cmake/repro_manifest.cmake (new), CI job. Shared files: S3, S5. Draft predecessors: MG-1011. **Acceptance:** R8F27 repro item (F27 note §5; master plan AC to be added in the amendment window) (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1013 — F27-C Tools, tests and research-tools build option split

**Dependency:** MG-1006. **Spec slug:** mg-1013-tools-tests-research-tools-build. **Scope:** tools/tests/research-tools option split (MIDIGENESIS_BUILD_RESEARCH_TOOLS), core-only build, oracle warning level, incremental rebuild, FP flags. The paid program split is MG-1081. Handle F27-C; group G3 (Wave 1). Start: PRE. Files: root CMakeLists.txt options, tools/CMakeLists.txt, cmake/MidiGenesisCompilerCache.cmake. Shared files: S5, S6. Draft predecessors: MG-1006 (link graph). **Acceptance:** R8F27-AC01, AC02, AC03, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1014 — F27-D (F26) Tiers T0 fast, T1 gate, T2 extended, T3 release

**Dependency:** MG-1007. **Spec slug:** mg-1014-test-tiers. **Scope:** tiers T0 fast, T1 gate, T2 extended, T3 release (paid is never a test); full gate and extended preset. Handle F27-D (F26); group G3 (Wave 1). Start: PRE. Files: tests/tiers.cmake (new), tests/CMakeLists.txt tier block, tests/cmake/MidiGenesisTestRunners.cmake. Shared files: S4, S7. Draft predecessors: MG-1007. **Acceptance:** R8F26-AC05, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

### Phase — Round 8 wave 1, G4 experiment catalog and offline sources (partly research-decided; small builds)

#### MG-1015 — F31-A 42-entry crosswalk

**Dependency:** none. **Spec slug:** mg-1015-42-entry-crosswalk. **Scope:** 42-entry crosswalk (defaults: kit-op 6, invariant-only 18, retire 15, research decides 3); call provenance; E41 split with F13. Handle F31-A; group G4 (Wave 1). Start: PRE (data only; no entry code changes). Files: entry catalog rows (data). Shared files: S8. Draft predecessors: chore; research disposition. **Acceptance:** R8F31-AC01, AC03 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1016 — F31-B Invariant-only tests for the 18 entries

**Dependency:** MG-1015. **Spec slug:** mg-1016-invariant-only-tests-18-entries. **Scope:** invariant-only tests for the 18 entries (step loops, pair fields, by construction) on dev/synthetic/planted inputs. Handle F31-B; group G4 (Wave 1). Start: PRE. Files: tests/evidence/entries/m* (new tests only). Shared files: S8. Draft predecessors: MG-1015. **Acceptance:** R8F31-AC02, AC04, AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1017 — F36 Native offline `mg_evidence sources check`

**Dependency:** MG-1013. **Spec slug:** mg-1017-native-offline-mg-evidence-sources. **Scope:** native offline `mg_evidence sources check` (citation, table, claim mapping, active use, privacy, stats); the research-owned retirement of the docs/lab tools is research work, not an MG id. Handle F36; group G4 (Wave 1). Start: PRE (additive; citations.py deleted only after proof, X06). Files: new native sources under tools/evidence (or the F09 path), planted-root tests. Shared files: S9. Draft predecessors: MG-1013 (research-tools build, soft). **Acceptance:** R8F36-AC01..AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

### Phase — Round 8 wave 1b, G5 canonical resources

#### MG-1018 — F07-1 (+F07-3) Canonical resources tree, manifest and CMake embed

**Dependency:** MG-1003, MG-1006. **Spec slug:** mg-1018-canonical-resources-tree. **Scope:** resources/ tree (tokens, icons, IA catalogue), manifest, CMake embed with digest/schema refusal, build_record input rule; prompt ids stay embedded with unknown-id refusal (F07-3 folded in, as the note allows). Handle F07-1 (+F07-3); group G5 (Wave 1b). Start: PRE. Files: resources/**, cmake embed function. Shared files: S5. Draft predecessors: MG-1006, MG-1003. **Acceptance:** R8F07-AC01, AC03, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1019 — F07-2 MGL diagnostics registry moved to resources/mgl

**Dependency:** MG-1018. **Spec slug:** mg-1019-mgl-diagnostics-registry-moved-resources. **Scope:** MGL diagnostics registry moved to resources/mgl; corpus taxonomy; fresh checks point at resources. Handle F07-2; group G5 (Wave 1b). Start: PRE. Files: resources/mgl, grammar outputs. Shared files: S9. Draft predecessors: MG-1018. **Acceptance:** R8F07-AC02 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1020 — F07-5 Move the Lua and Ableton host scripts to tools/daw

**Dependency:** MG-1018. **Spec slug:** mg-1020-move-lua-ableton-host-scripts. **Scope:** git mv the Lua and Ableton host scripts to tools/daw; owner cmake updates; install tree test outside the checkout; docs-absence trace with a planted negative. Handle F07-5; group G5 (Wave 1b). Start: PRE. Files: tools/daw/** (move), cmake/owner/*_import.cmake (paths). Shared files: S10. Draft predecessors: MG-1018. **Acceptance:** R8F07-AC04 (part), AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1021 — F03-b Doc-dependent critical checks move to typed data

**Dependency:** MG-1004, MG-1018. **Spec slug:** mg-1021-doc-dependent-critical-checks-move. **Scope:** doc-dependent critical checks move to typed data (a structured mutant fails with a field reason; an editorial rename passes). Handle F03-b; group G5 (Wave 1b). Start: PRE. Files: tests/governance/**, tools/repo_check/** (replaced checks). Shared files: S1, S11. Draft predecessors: MG-1004, MG-1018. **Acceptance:** R8F03-AC02 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1022 — F07-4 Explicit research inputs: remove implicit docs defaults

**Dependency:** MG-1018. **Spec slug:** mg-1022-explicit-research-inputs-remove-implicit. **Scope:** explicit research inputs: remove implicit docs defaults (corpus attributes/holdout, stats power, theory fixtures); historical mode handed to F46. Handle F07-4; group G5 (Wave 1b). Start: WIN (readers the RC1 runs use; tests synthetic only; never reads out/r6-holdout). Files: tools/evidence readers (defaults only), src/analysis/corpus_* defaults. Shared files: S9. Draft predecessors: MG-1018. **Acceptance:** R8F07-AC04 (part) (round8-master-plan.md section 6); the feature's spec names the tests for each.

### Phase — Round 8 wave 1b, G6 shared utilities

#### MG-1023 — F08-1 Explicit error convention, exit-code table, no-throw helpers

**Dependency:** MG-1006. **Spec slug:** mg-1023-explicit-error-convention-exit-code. **Scope:** explicit error convention, exit-code table, no-throw helpers; tools/evidence and repo_check boundary mapping; core/text.h string helpers. Handle F08-1; group G6 (Wave 1b). Start: PRE. Files: new core error/text headers. Shared files: S9. Draft predecessors: MG-1006. **Acceptance:** supports R8F08-AC01..AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1024 — F08-2 JSON precision, UTF-8 check and deterministic ordering

**Dependency:** MG-1023. **Spec slug:** mg-1024-json-precision-utf8. **Scope:** JSON precision (uint64/int range refusal, exact int access), raw UTF-8 check, isValidUtf8 into core, one float repr, deterministic ordering. Handle F08-2; group G6 (Wave 1b). Start: PRE. Files: core JSON helpers. Shared files: none. Draft predecessors: MG-1023. **Acceptance:** R8F08-AC01, AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1025 — F08-3 One durable atomic writer, read and path helpers

**Dependency:** MG-1018, MG-1023. **Spec slug:** mg-1025-one-durable-atomic-writer-read. **Scope:** one durable atomic writer with a fault hook, byte/text read, path helpers, one containment check, repo-root finder; callers moved. Handle F08-3; group G6 (Wave 1b). Start: PRE. Files: src/platform/** I/O, src/core/project.cpp write path, src/midi/smf.cpp I/O. Shared files: S12. Draft predecessors: MG-1023, MG-1018. **Acceptance:** R8F08-AC02 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1026 — F08-4 SHA-256, CRC-32 and FNV helpers in one place

**Dependency:** MG-1023. **Spec slug:** mg-1026-hash-helpers. **Scope:** SHA-256 vectors and streaming, sha256HexLf, repo_check copies removed, oracle source unlinked from repo_check, one CRC-32, FNV bases; planted-contamination fixture shared with F33. Handle F08-4; group G6 (Wave 1b). Start: PRE. Files: hash helpers, tools/repo_check hash copies. Shared files: S1, S11. Draft predecessors: MG-1023. **Acceptance:** R8F08-AC03, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1027 — F08-5 `runBounded` in mg_platform

**Dependency:** MG-1023. **Spec slug:** mg-1027-runbounded-mg-platform. **Scope:** `runBounded` in mg_platform; mg_evidence_poll and the product popen users moved to it. Handle F08-5; group G6 (Wave 1b). Start: WIN (mg_evidence_poll is an RC1 binary). Files: mg_platform process unit, tools/evidence/poll. Shared files: S9. Draft predecessors: MG-1023. **Acceptance:** R8F08-AC04 (round8-master-plan.md section 6); the feature's spec names the tests for each.

### Phase — Round 8 wave 2, G7 layout and bounded parsers

#### MG-1028 — F09-a Dead-code removal and round-name renames of repo_check checks

**Dependency:** MG-1006, MG-1023, MG-1024, MG-1025, MG-1026. **Spec slug:** mg-1028-dead-code-removal-round-name. **Scope:** dead-code proof and removal; round-name renames of repo_check checks (r6_*, round*). Handle F09-a; group G7 (Wave 2). Start: PRE. Files: tools/repo_check/checks/r6_*, round*. Shared files: S1. Draft predecessors: MG-1006, MG-1023..1026. **Acceptance:** R8F09-AC02, AC04 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1029 — F09-b Product target split and moves of analysis, midi, export, ai

**Dependency:** MG-1009, MG-1013, MG-1028. **Spec slug:** mg-1029-product-target-split-moves-analysis. **Scope:** product target split (mg_core link order and self-registering tables tested); mechanical moves of analysis, midi, export, ai; external compatibility. Handle F09-b; group G7 (Wave 2). Start: PRE. Files: src/CMakeLists.txt targets, src/{analysis,midi,export,ai}, include/midigenesis/. Shared files: S6. Draft predecessors: MG-1028, MG-1013, MG-1009. **Acceptance:** R8F09-AC01, AC03, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1030 — F09-c Moves of generators, orchestration, cli, mcp

**Dependency:** MG-1029. **Spec slug:** mg-1030-moves-generators-orchestration-cli-mcp. **Scope:** moves of generators, orchestration, cli, mcp (before F14/F15 edit edit.cpp); beginner walkthrough. Handle F09-c; group G7 (Wave 2). Start: PRE. Files: src/{generators,orchestration,cli,mcp} moves. Shared files: S6, S13, S14. Draft predecessors: MG-1029. **Acceptance:** R8F09-AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1031 — F10-a Boundary secret scanner replacing regex redaction

**Dependency:** MG-1006, MG-1024, MG-1029. **Spec slug:** mg-1031-boundary-secret-scanner-replacing-regex. **Scope:** boundary secret scanner replacing regex redaction (fixes the slow core.redaction_long_input), Unicode, long input. Handle F10-a; group G7 (Wave 2). Start: PRE (branch only; merge after X06). Files: src/ai/privacy.cpp, src/ai/secret_scan.* (new), redaction calls in claude_connect.cpp, audit.cpp, credentials.cpp. Shared files: S15. Draft predecessors: MG-1006 (regex census), MG-1024, MG-1029. **Acceptance:** R8F10-AC02, AC03, AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1032 — F10-b Simple-id checks without regex and retained-regex bounds

**Dependency:** MG-1031. **Spec slug:** mg-1032-simple-id-checks-without-regex. **Scope:** simple-id checks without regex, malformed registration, retained-regex list with bounds. Handle F10-b; group G7 (Wave 2). Start: PRE. Files: src/orchestration/role.cpp :306-316, src/mcp/resources.cpp id checks, src/analysis/corpus_holdout.cpp line parser, src/mgl/schema.cpp bounds. Shared files: none. Draft predecessors: MG-1031. **Acceptance:** R8F10-AC01, AC04, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

### Phase — Round 8 wave 2, G8 test layout and selection

#### MG-1033 — F24-b Capability layout moves of tests

**Dependency:** MG-1004, MG-1007, MG-1029. **Spec slug:** mg-1033-capability-layout-moves-tests. **Scope:** capability layout moves of tests (tests/r6, tests/r7 included; see Q1); CTest names unchanged during the moves; gated alone. Handle F24-b; group G8 (Wave 2). Start: PRE (merge isolated). Files: tests/** moves. Shared files: S7, S11. Draft predecessors: MG-1007, MG-1004, MG-1029. **Acceptance:** R8F24-AC04 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1034 — F24-c Test parameterization and per-test temp isolation

**Dependency:** MG-1033. **Spec slug:** mg-1034-test-parameterization-per-test-temp. **Scope:** parameterization; temp isolation (TEMP per test). Handle F24-c; group G8 (Wave 2). Start: PRE. Files: test bodies being parameterized. Shared files: S7. Draft predecessors: MG-1033. **Acceptance:** R8F24-AC02, AC03 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1035 — F25 Minimal C++ fixtures replacing the 23 recorded.tar.gz

**Dependency:** MG-1033. **Spec slug:** mg-1035-minimal-c-fixtures-replacing-23. **Scope:** minimal C++ fixtures replacing the 23 recorded.tar.gz (5.58 MB); historical source, failure, mutation, cost, prune. Handle F25; group G8 (Wave 2). Start: PRE (AC06 prune of run-of-record archives: X06). Files: new minimal fixtures; old archives kept in history only. Shared files: S7. Draft predecessors: MG-1033. **Acceptance:** R8F25-AC01..AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1036 — F27-E (F26) Dependency-aware test selection

**Dependency:** MG-1004, MG-1006, MG-1014. **Spec slug:** mg-1036-dependency-aware-test-selection. **Scope:** dependency-aware test selection: leaf change, unknown resource, rename/delete, batch; unknown or omitted dependency falls back to the full run, no cached selection. Handle F27-E (F26); group G8 (Wave 2). Start: PRE. Files: path-to-label map (new, cmake/), selection script. Shared files: S4. Draft predecessors: MG-1014, MG-1006, MG-1004. **Acceptance:** R8F26-AC01..AC04 + R8F03-AC03, AC04 (round8-master-plan.md section 6); the feature's spec names the tests for each.

### Phase — Round 8 wave 2, G9 SMF contract and export pack (F11 with F12)

#### MG-1037 — F11-1 SMF oracle contract byte fixtures and error offsets

**Dependency:** MG-1018, MG-1023. **Spec slug:** mg-1037-smf-oracle-contract-byte-fixtures. **Scope:** oracle contract byte fixtures, offsets in oracle errors, reporting pairing mode. Handle F11-1; group G9 (Wave 2). Start: PRE. Files: tests/oracles/fileformat/**. Shared files: none. Draft predecessors: MG-1018, MG-1023. **Acceptance:** R8F11-AC01, AC02, AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1038 — F11-2 SMF product/oracle overlap compare and program-change rule

**Dependency:** MG-1037. **Spec slug:** mg-1038-smf-product-oracle-overlap-compare. **Scope:** product/oracle overlap compare, vel 0, channel/program/CC/bend; program-change rule. Handle F11-2; group G9 (Wave 2). Start: PRE. Files: src/midi/smf.cpp, smf.h (error text, clip helpers), tests/export/smf_contract/. Shared files: S12. Draft predecessors: MG-1037. **Acceptance:** R8F11-AC03, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1039 — F11-3 Odd-meter tempo map, common origin, one conductor in the pack

**Dependency:** MG-1010, MG-1038. **Spec slug:** mg-1039-odd-meter-tempo-map-common. **Scope:** odd-meter tempo map, common origin, one conductor in the pack. Handle F11-3; group G9 (Wave 2). Start: PRE. Files: src/export/production_midi.cpp. Shared files: S16. Draft predecessors: MG-1038, MG-1010. **Acceptance:** R8F11-AC04, R8F12-AC01, AC03 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1040 — F11-4 Section clips in the export pack

**Dependency:** MG-1039. **Spec slug:** mg-1040-section-clips-export-pack. **Scope:** section clips (stems.json v3 `clips`), crossing-note policy, invalid range refusal. Handle F11-4; group G9 (Wave 2). Start: PRE. Files: production_midi.cpp/.h. Shared files: S16. Draft predecessors: MG-1039. **Acceptance:** R8F12-AC02 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1041 — F11-5 Bundle staging, replace consent and repeat-export byte identity

**Dependency:** MG-1025, MG-1040. **Spec slug:** mg-1041-bundle-staging-replace-consent-repeat. **Scope:** bundle staging/replace consent, reserved names, traversal, repeat-export byte identity. Handle F11-5; group G9 (Wave 2). Start: PRE. Files: src/export/package.cpp :690-823, package.h. Shared files: S17. Draft predecessors: MG-1040, MG-1025. **Acceptance:** R8F12-AC04, AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each.

### Phase — Round 8 wave 2, G10 native experiment kit (F46, absorbs F29, F30, F32, F37)

#### MG-1042 — F46 KIT-01 `mg.kit.definition/1` typed definitions outside docs

**Dependency:** MG-1018, MG-1022, MG-1023, MG-1024, MG-1032. **Spec slug:** mg-1042-kit-definitions. **Scope:** `mg.kit.definition/1` typed definitions outside docs; schema migration or refusal; redesign mapping. Handle F46 KIT-01; group G10 (Wave 2). Start: PRE. Files: tools/evidence/kit/ (new), definition schema under resources. Shared files: S9. Draft predecessors: MG-1018, MG-1022, MG-1023, MG-1024, MG-1032. **Acceptance:** R8F29-AC01, AC04, AC05, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1043 — F46 KIT-02 Versioned operation registry and modes

**Dependency:** MG-1042. **Spec slug:** mg-1043-kit-operation-registry. **Scope:** versioned operation registry; modes (zero transport or refusal under mock); environment mismatch before a call; CLI boundary, serialization parity, cancel, overhead. Handle F46 KIT-02; group G10 (Wave 2). Start: PRE (mock transport spy); X06 (live guard and any runner semantics change). Files: tools/evidence/kit/ops. Shared files: S9. Draft predecessors: MG-1042; MG-1078 (soft: live authorization record). Later-id ordering (kept out of the Dependency line): MG-1078. **Acceptance:** R8F29-AC02, AC03, R8F30-AC01..AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1044 — F46 KIT-03 Attempt lineage, artifact integrity and replay

**Dependency:** MG-1025, MG-1043. **Spec slug:** mg-1044-kit-attempt-lineage. **Scope:** attempt lineage, artifact integrity, sanitized view, atomicity, curated collection, replay with no model call; reuses manifest/journal/index.csv. Handle F46 KIT-03; group G10 (Wave 2). Start: PRE (additive; registered-run rules in runner_checks.cpp, freeze.cpp, build_record.cpp unchanged until X06). Files: tools/evidence/kit/records. Shared files: S9. Draft predecessors: MG-1043, MG-1025. **Acceptance:** R8F32-AC01..AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1045 — F46 KIT-04/05 Independent paired checks and blind listening packet

**Dependency:** MG-1037, MG-1044. **Spec slug:** mg-1045-kit-paired-checks-listening. **Scope:** independent paired checks (F11 reader, F13/F14 checks, F33 stats), blind listening packet (key outside the listener folder, ties/neither). Handle F46 KIT-04/05; group G10 (Wave 2). Start: PRE. Files: tools/evidence/kit/verify, packet. Shared files: S9. Draft predecessors: MG-1044, MG-1037, MG-1047. Later-id ordering (kept out of the Dependency line): MG-1047. **Acceptance:** R8F37-AC03 + verification (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1046 — F46 KIT-06 Versioned dev corpus and promotion record

**Dependency:** MG-1045. **Spec slug:** mg-1046-kit-dev-corpus-promotion. **Scope:** versioned dev corpus (synthetic public briefs), planted regression, promotion record `mg.kit.promotion/1`, corpus drift as a separate version; consumes F19 lifecycle. Handle F46 KIT-06; group G10 (Wave 2). Start: PRE. Files: tools/evidence/kit/promote, dev corpus under resources. Shared files: S9. Draft predecessors: MG-1045, MG-1069. Later-id ordering (kept out of the Dependency line): MG-1069. **Acceptance:** R8F37-AC01, AC02, AC04, AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each.

### Phase — Round 8 wave 2, G11 independent oracles

#### MG-1047 — F33-a Stats oracle independence, paired exact and proportions

**Dependency:** MG-1015, MG-1026. **Spec slug:** mg-1047-stats-oracle-independence-paired-exact. **Scope:** independence extensions (planted linking), paired exact, proportions. Handle F33-a; group G11 (Wave 2). Start: PRE. Files: tests/oracles/stats_methods/**, cmake/OracleIndependence.cmake. Shared files: S18. Draft predecessors: MG-1026, MG-1015; research oracle-independence criteria. **Acceptance:** R8F33-AC01, AC02, AC03 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1048 — F33-b Stats oracle adjustments, bootstrap and parity

**Dependency:** MG-1042, MG-1047. **Spec slug:** mg-1048-stats-oracle-adjustments-bootstrap-parity. **Scope:** adjustments, bootstrap (index export format from F46), parity; r6_stats_parity rebind. Handle F33-b; group G11 (Wave 2). Start: PRE. Files: stats oracle goldens, tests/governance/CMakeLists.txt (rebind). Shared files: S11, S18. Draft predecessors: MG-1047, MG-1042. **Acceptance:** R8F33-AC04, AC05, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1049 — F34-a Theory oracle: key finder, voice leading, spacing, cadence

**Dependency:** MG-1047. **Spec slug:** mg-1049-theory-oracle-key-finder-voice. **Scope:** key finder, voice leading, spacing, cadence (hand goldens, native protocol file). Handle F34-a; group G11 (Wave 2). Start: PRE. Files: tests/oracles/theory/**. Shared files: S18. Draft predecessors: MG-1047 (S18 order), MG-1054 (soft: finding vocabulary). Later-id ordering (kept out of the Dependency line): MG-1054. **Acceptance:** R8F34-AC01..AC04 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1050 — F34-b Theory oracle parity and consumers

**Dependency:** MG-1015, MG-1049. **Spec slug:** mg-1050-theory-oracle-parity-consumers. **Scope:** parity and consumers; E51/E52 native entry call sites. Handle F34-b; group G11 (Wave 2). Start: PRE (entry call sites: WIN). Files: tests/core/CMakeLists.txt theory block, tools/evidence/entries E51/E52 call sites. Shared files: S8, S11. Draft predecessors: MG-1049, MG-1015. **Acceptance:** R8F34-AC05, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

### Phase — Round 8 wave 2, G12 readiness tooling

#### MG-1051 — F41-A Typed release checklist and exact-candidate binding

**Dependency:** MG-1002, MG-1004. **Spec slug:** mg-1051-typed-release-checklist-exact-candidate. **Scope:** typed release checklist, release-readiness rewrite, exact-candidate binding, stale/rerun rules, RR4 authorization rule. Handle F41-A; group G12 (Wave 2). Start: PRE. Files: tools/repo_check/checks/release_readiness.cpp, checklist data, tests/governance/r8/release_*. Shared files: S1. Draft predecessors: MG-1004, MG-1002. **Acceptance:** R8F42-AC01, R8F45-AC03, AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1052 — F41-B Disposable candidate checks

**Dependency:** MG-1007, MG-1008, MG-1051. **Spec slug:** mg-1052-disposable-candidate-checks. **Scope:** disposable candidate checks: docs/Python-absent build with a planted read; mutation map and performance rows from F24/F27. Handle F41-B; group G12 (Wave 2). Start: PRE. Files: release checks (same files). Shared files: S1. Draft predecessors: MG-1051, MG-1007, MG-1008. **Acceptance:** R8F42-AC02, AC04, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1053 — F44 Documentation count and link checks

**Dependency:** MG-1006. **Spec slug:** mg-1053-documentation-count-link-checks. **Scope:** documentation count (39 passes, 40 fails, no docs-tree/root loophole), moved prose, config exception, links offline, spec absence, native independence. Handle F44; group G12 (Wave 2). Start: PRE (the real count applies after F43). Files: count/link checker (repo_check) on planted roots. Shared files: S1. Draft predecessors: MG-1006. **Acceptance:** R8F44-AC01..AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

### Phase — Round 8 wave 3, G13 actual-note intent and inspector (F13 with F21)

#### MG-1054 — F13-a Finding type, location format and actual-event checks

**Dependency:** MG-1010, MG-1018, MG-1023, MG-1032, MG-1037. **Spec slug:** mg-1054-finding-type-location-format-actual. **Scope:** Finding type and location format; actual-event checks (key metadata trap, tempo/meter trap, role/register, form, ambiguous request, intentional chromaticism). Handle F13-a; group G13 (Wave 3). Start: PRE. Files: include/midigenesis/analysis/findings.h, src/analysis/findings.cpp, brief_adherence.cpp, structure_adherence.cpp (F13 single writer), tests/core_standalone/findings_check.cpp. Shared files: none. Draft predecessors: MG-1010, MG-1018, MG-1023, MG-1032, MG-1037. **Acceptance:** R8F13-AC01..AC06, R8F21-AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1055 — F13-b Inspector findings and opt-in findings JSON

**Dependency:** MG-1038, MG-1054. **Spec slug:** mg-1055-inspector-findings. **Scope:** inspector: hanging note (hard), intentional silence, register clash (advisory); findings in the inspector; opt-in `--findings` JSON. Handle F13-b; group G13 (Wave 3). Start: PRE. Files: src/shell/inspector.cpp (data and findings), src/cli/adherence_cli.cpp, studio_adherence.cpp. Shared files: S19, S20. Draft predecessors: MG-1054, MG-1038. **Acceptance:** R8F21-AC01, AC02, AC03 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1056 — G3 hooks Hook checks on actual notes (POP-01)

**Dependency:** MG-1054. **Spec slug:** mg-1056-hook-checks-actual-notes. **Scope:** up to three 2-4 bar hooks checked for actual bounds, phrase/rhythm/contour/repetition, strong-beat chord tones; no singability claim. Handle G3 hooks; group G13 (Wave 3). Start: PRE. Files: include/midigenesis/analysis/hook_checks.h, src/analysis/hook_checks.cpp, tests/core_standalone/hook_checks_check.cpp. Shared files: none. Draft predecessors: MG-1054, MG-1068. Later-id ordering (kept out of the Dependency line): MG-1068. **Acceptance:** POP-01, R8F13-AC03 advisory (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1057 — F13-c Repair inside protected scope refused

**Dependency:** MG-1054. **Spec slug:** mg-1057-repair-inside-protected-scope-refused. **Scope:** repair inside protected scope refused, or a scope change asked; original kept. Handle F13-c; group G13 (Wave 3). Start: PRE. Files: findings repair path. Shared files: none. Draft predecessors: MG-1054, MG-1059. Later-id ordering (kept out of the Dependency line): MG-1059. **Acceptance:** R8F21-AC04 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1058 — F13-d Metric relations: accent_alignment fix and declaration check

**Dependency:** MG-1054. **Spec slug:** mg-1058-metric-relations-accent-alignment-fix. **Scope:** accent_alignment relation fix; card text; relation declaration check. Handle F13-d; group G13 (Wave 3). Start: WIN. Files: metric_relations_data.cpp, metric_registry.cpp, relation_declarations_check.cpp. Shared files: none. Draft predecessors: MG-1054; E41 run done and window closed. **Acceptance:** metric relations (§6 of the F13 note) (round8-master-plan.md section 6); the feature's spec names the tests for each.

### Phase — Round 8 wave 3, G14 scoped and contextual regeneration

#### MG-1059 — F14-a Scoped regeneration: locks, crossing notes, stale revision, determinism

**Dependency:** MG-1010, MG-1030, MG-1038, MG-1054. **Spec slug:** mg-1059-scoped-regeneration-locks-crossing-notes. **Scope:** lock outside scope, crossing note, stale revision refusal, determinism; fixes the edit.cpp:144 hidden replacement through `resolveStoredStrategy`. Handle F14-a; group G14 (Wave 3). Start: PRE. Files: src/generators/edit.cpp, edit.h, tests/core_standalone/regen_scope_check.cpp. Shared files: S13, S14, S19. Draft predecessors: MG-1010, MG-1030, MG-1038, MG-1054, MG-1068. Later-id ordering (kept out of the Dependency line): MG-1068. **Acceptance:** R8F14-AC01, AC02, AC03, AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1060 — F14-b Reject and undo restore the exact old revision

**Dependency:** MG-1059. **Spec slug:** mg-1060-reject-undo-restore-exact-old. **Scope:** reject and undo restores the exact old revision; imported owned hook locked while bass/drums are generated in scope. Handle F14-b; group G14 (Wave 3). Start: PRE. Files: edit.cpp (continuation). Shared files: S13. Draft predecessors: MG-1059. **Acceptance:** R8F14-AC04 (= R8F21-AC05), AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1061 — F15-a Read-only RegionContext with harmonic and rhythm joins

**Dependency:** MG-1060. **Spec slug:** mg-1061-read-only-regioncontext-harmonic-rhythm. **Scope:** read-only RegionContext; harmonic join, rhythm join, empty context. Handle F15-a; group G14 (Wave 3). Start: PRE. Files: include/.../region_context.h, src/generators/region_context.cpp, tests/core_standalone/region_context_check.cpp. Shared files: S13. Draft predecessors: MG-1060, MG-1063 (math.h). Later-id ordering (kept out of the Dependency line): MG-1063. **Acceptance:** R8F15-AC01, AC02, AC04 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1062 — F15-b Motif continuity, constraint conflict, fair two-arm comparison

**Dependency:** MG-1043, MG-1061. **Spec slug:** mg-1062-motif-continuity-constraint-conflict-fair. **Scope:** motif continuity, constraint conflict, fair two-arm comparison registered as kit operations. Handle F15-b; group G14 (Wave 3). Start: PRE. Files: variant_jobs.cpp context mode, F46 arm registration. Shared files: S14. Draft predecessors: MG-1061, MG-1072 (variant_jobs order), MG-1043. Later-id ordering (kept out of the Dependency line): MG-1072. **Acceptance:** R8F15-AC03, AC05, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

### Phase — Round 8 wave 3, G15 groove and loop-to-song

#### MG-1063 — F18-a (slice 1) Rhythm guide, swing and kick/bass accents

**Dependency:** MG-1010, MG-1037, MG-1044, MG-1054. **Spec slug:** mg-1063-rhythm-guide-swing-accents. **Scope:** rhythm guide type; swing; kick/bass accent relationship; energy/space; coordinated branch; guided bass as a new operation version. Handle F18-a (slice 1); group G15 (Wave 3). Start: PRE. Files: bass_interaction.*, rhythm_guide.* (new), tests/core_standalone/rhythm_guide_check.cpp. Shared files: S13b. Draft predecessors: MG-1010, MG-1054, MG-1068 (coordinated flag), MG-1037; MG-1044 (soft, paired DEV-X1 run). Later-id ordering (kept out of the Dependency line): MG-1068. **Acceptance:** R8F18-AC01, AC02, AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1064 — F18-b (slice 2) Dynamics curve and articulation

**Dependency:** MG-1063. **Spec slug:** mg-1064-dynamics-curve-articulation. **Scope:** dynamics curve (locked lead exact), articulation. Handle F18-b (slice 2); group G15 (Wave 3). Start: PRE (code); WIN (listening). Files: rhythm_guide.*, bass_interaction.*. Shared files: none. Draft predecessors: MG-1063; pop listening (owner session). **Acceptance:** R8F18-AC03, AC04 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1065 — F18-c (slice 3) 7/8 2+2+3 through additiveMeter

**Dependency:** MG-1064. **Spec slug:** mg-1065-seven-eight-additive-meter. **Scope:** 7/8 2+2+3 through additiveMeter and a non-4/4 drum pattern; no 4/4 fallback. Handle F18-c (slice 3, after POP-06); group G15 (Wave 3). Start: PRE. Files: drum pattern units. Shared files: S13b. Draft predecessors: MG-1064. **Acceptance:** R8F18-AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1066 — F17-a Eight-bar source to song

**Dependency:** MG-1044, MG-1054, MG-1063. **Spec slug:** mg-1066-eight-bar-source-song. **Scope:** 8-bar source to song (one composer: role runner + harmony step extracted from song.cpp keeping F18's branch), role dropout, transitions, baseline arm. Handle F17-a; group G15 (Wave 3). Start: PRE. Files: include/.../arrange/song_from_source.h, src/arrange/song_from_source.cpp, check test. Shared files: S13b. Draft predecessors: MG-1063, MG-1054, MG-1068, MG-1044. Later-id ordering (kept out of the Dependency line): MG-1068. **Acceptance:** R8F17-AC01, AC03, AC04, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1067 — F17-b Odd meter and long form in song from source

**Dependency:** MG-1065, MG-1066. **Spec slug:** mg-1067-odd-meter-long-form-song. **Scope:** odd meter (3/4, 7/8 to 4/4 form, pickup policy), long form. Handle F17-b; group G15 (Wave 3). Start: PRE. Files: song_from_source.*. Shared files: S13b. Draft predecessors: MG-1066, MG-1065. **Acceptance:** R8F17-AC02, AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each.

### Phase — Round 8 wave 3, G16 recipes, motif and audition core

#### MG-1068 — F19-a Recipes interface, validation, CLI and MCP tools

**Dependency:** MG-1010, MG-1018, MG-1023, MG-1030, MG-1032. **Spec slug:** mg-1068-recipes-interface-validation-cli-mcp. **Scope:** recipes.h interface (published as a contract first), stable ids, recipe validation (role/range/tempo, invalid pairing refused), `recipes validate` CLI, MCP recipe tools. Handle F19-a; group G16 (Wave 3). Start: PRE. Files: include/.../generators/recipes.h, src/generators/recipes.cpp, src/cli/recipes_cli.cpp, src/mcp/recipe_tools.cpp, tests. Shared files: S20, S17. Draft predecessors: MG-1010, MG-1018, MG-1023, MG-1030, MG-1032. **Acceptance:** R8F19-AC01, AC03 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1069 — F19-b Recipe lifecycle and promotion

**Dependency:** MG-1044, MG-1068. **Spec slug:** mg-1069-recipe-lifecycle-promotion. **Scope:** lifecycle: role-specific promotion, evidence grade, retirement with external callers, version change pairs; separate lifecycle table. Handle F19-b; group G16 (Wave 3). Start: PRE. Files: recipes.* lifecycle, promotion writes through the kit. Shared files: none. Draft predecessors: MG-1068, MG-1044. **Acceptance:** R8F19-AC02, AC04, AC05, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1070 — F16-a Motif identity: hook answer, rhythmic variation, phrase ending

**Dependency:** MG-1054, MG-1059. **Spec slug:** mg-1070-motif-identity-hook-answer-rhythmic. **Scope:** motif identity: literal hook answer, rhythmic variation, phrase ending; `figureFromNotes`. Handle F16-a; group G16 (Wave 3). Start: PRE. Files: motif_develop.* (new), motif_transforms.* (F16 single writer). Shared files: none. Draft predecessors: MG-1059 (API), MG-1054. **Acceptance:** R8F16-AC01, AC02, AC03 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1071 — F16-b Imported motif, audition and MGL fold diagnostic

**Dependency:** MG-1070. **Spec slug:** mg-1071-imported-motif-audition-mgl-fold. **Scope:** imported motif, constraint conflict, audition; opt-in MGL fold diagnostic; `relation` field on melody.vary. Handle F16-b; group G16 (Wave 3). Start: PRE. Files: src/mgl/directives.cpp, src/mcp/melody_tools.cpp. Shared files: S20b. Draft predecessors: MG-1070. **Acceptance:** R8F16-AC04, AC05, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1072 — F20-a Variant distinctness, reject-all and aligned switch plan

**Dependency:** MG-1010, MG-1059, MG-1068, MG-1071. **Spec slug:** mg-1072-variant-distinctness-reject-all-aligned. **Scope:** distinctness hash and duplicate marking, reject-all with no mutation, aligned switch plan. Handle F20-a; group G16 (Wave 3). Start: PRE. Files: variant_jobs.cpp (except nativeVariantGenerator), candidate_store.cpp, ab_audition.*, variant_distinct_check.cpp, audition_align_check.cpp. Shared files: S14, S20b. Draft predecessors: MG-1059, MG-1068, MG-1010, MG-1071. **Acceptance:** R8F20-AC02, AC04, AC03 (core) (round8-master-plan.md section 6); the feature's spec names the tests for each.

### Phase — Round 8 wave 3, G17 studio tasks

#### MG-1073 — F20-b Audition panels: duplicates, difference, stop and refusal journey

**Dependency:** MG-1072. **Spec slug:** mg-1073-audition-panels-duplicates-difference-stop. **Scope:** panels show duplicates and factual difference; stop/cancel all-notes-off; AI refusal journey. Handle F20-b; group G17 (Wave 3). Start: PRE (AC05 assertion: X06). Files: src/gui/{ab_audition_controller,ab_audition_panel,compare_dock,candidate_decisions_panel,variant_generation_panel}.*. Shared files: none. Draft predecessors: MG-1072; MG-1078 (AC05 no-send boundary). Later-id ordering (kept out of the Dependency line): MG-1078. **Acceptance:** R8F20-AC03 (UI), AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1074 — F23-1 First-song task path audit

**Dependency:** MG-1055, MG-1072. **Spec slug:** mg-1074-first-song-task-path-audit. **Scope:** task-path audit, redundant-step removal, first-song path with audition/export in Compose. Handle F23-1; group G17 (Wave 3). Start: PRE. Files: quick_start_wizard.cpp, level_presenter.cpp, studio_shell.cpp. Shared files: S19. Draft predecessors: MG-1072, MG-1055. **Acceptance:** R8F23-AC01 (automated) (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1075 — F23-2 Develop-idea task path

**Dependency:** MG-1060, MG-1074. **Spec slug:** mg-1075-develop-idea-task-path. **Scope:** develop-idea path: import, lock, accompany, accept/undo scope display, stale-revision message. Handle F23-2; group G17 (Wave 3). Start: PRE. Files: studio_shell.cpp, mainwindow.cpp (non-regen parts). Shared files: S19. Draft predecessors: MG-1074, MG-1060. **Acceptance:** R8F23-AC02 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1076 — F23-3 Keyboard journeys, focus, small window and large font

**Dependency:** MG-1075. **Spec slug:** mg-1076-keyboard-journeys-focus-small-window. **Scope:** keyboard journeys, focus loss, small window, large font. Handle F23-3; group G17 (Wave 3). Start: PRE. Files: src/shell/responsive.*, inspector.cpp UI parts, tests/gui/. Shared files: S19. Draft predecessors: MG-1075. **Acceptance:** R8F23-AC03, AC04 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1077 — F23-4 Recovery messages for invalid brief and export failure

**Dependency:** MG-1041, MG-1076. **Spec slug:** mg-1077-recovery-messages-invalid-brief-export. **Scope:** recovery messages for invalid brief and export failure (cause and action, project intact, no resend). Handle F23-4; group G17 (Wave 3). Start: PRE (after F11/F22 text). Files: export_assistant_dialog.cpp, mainwindow export actions. Shared files: S16, S17, S19. Draft predecessors: MG-1076, MG-1041, MG-1091. Later-id ordering (kept out of the Dependency line): MG-1091. **Acceptance:** R8F23-AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each.

### Phase — Round 8 wave 4, G18 paid safety (X06)

#### MG-1078 — F39-A Authorization record and real dry-run

**Dependency:** MG-1024, MG-1043. **Spec slug:** mg-1078-authorization-record-real-dry-run. **Scope:** `mg.auth/1` authorization record, real dry-run (fixes cmdFullSong ignoring dry-run, real_validation :1967), unknown keys refused, consent; transport spy. Handle F39-A; group G18 (Wave 4). Start: X06. Files: tests/tools/real_validation.*, src/ai/consent_policy.cpp, src/qt/consent.cpp, src/qt/transport_counters.cpp. Shared files: S15, S21 (MG-896). Draft predecessors: X06, MG-1024, MG-1043 (staged interface). **Acceptance:** R8F39-AC01, AC04 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1079 — F39-B Share cap, durable reserve, no resend, deadlines, truncation

**Dependency:** MG-1078. **Spec slug:** mg-1079-share-cap-durable-reserve. **Scope:** cumulative share cap vs per-attempt allowance, durable reserve, uncertain requests never resent, deadlines, truncation (album bible 4096 at :3304). Handle F39-B; group G18 (Wave 4). Start: X06. Files: src/ai/budget.cpp, key_ring.cpp, src/workspace/provider_budget.cpp, provider_pause.cpp, provider_audit.cpp. Shared files: none. Draft predecessors: MG-1078. **Acceptance:** R8F39-AC02, AC03, AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1080 — F39-C Payload minimisation and leak checks through the F10 scanner

**Dependency:** MG-1031, MG-1078. **Spec slug:** mg-1080-payload-minimisation-leak-checks-through. **Scope:** payload minimisation and leak checks through the F10 scanner. Handle F39-C; group G18 (Wave 4). Start: X06 (code may be drafted PRE on the branch). Files: redaction call sites on the provider path. Shared files: S15. Draft predecessors: MG-1031, MG-1078. **Acceptance:** R8F39-AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1081 — F39-D (with F27-C) Paid program split into mg_real_run

**Dependency:** MG-1013, MG-1078. **Spec slug:** mg-1081-paid-program-split. **Scope:** move real_validation out of mg_qt_tests into mg_real_run; the paid program is never a test. Handle F39-D (with F27-C); group G18 (Wave 4). Start: X06. Files: new mg_real_run target, tests/qt registration. Shared files: S5, S6. Draft predecessors: MG-1078, MG-1013. **Acceptance:** paid program split (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1082 — F35-A MG-965 reconciliation and thin wrapper replacement

**Dependency:** MG-1015, MG-1081. **Spec slug:** mg-1082-mg-965-reconciliation-thin-wrapper. **Scope:** MG-965 state reconciled (T007..T009 mismatches, PM decision), thin wrappers replaced, Paper v1 path. Handle F35-A; group G18 (Wave 4). Start: X06. Files: scripts/experiments/{run_experiment,studio,evidence,freeze,corpus,smf}.py, tests/governance/r7/thin_wrappers_*. Shared files: S8. Draft predecessors: X06, MG-1081, MG-1015. **Acceptance:** R8F35-AC01, AC03 (round8-master-plan.md section 6); the feature's spec names the tests for each.

### Phase — Round 8 wave 4, G19 Python closure and retirement (X06)

#### MG-1083 — F35-B Family D Python tests converted to C++ or CMake

**Dependency:** MG-1014, MG-1082. **Spec slug:** mg-1083-family-d-python-tests-converted. **Scope:** family D (138 files) converted: active checks to C++ tests or cmake -P with hand expected values; historical parity to the extended tier and retired with the old side; workspace oracles. Handle F35-B; group G19 (Wave 4). Start: X06. Files: tests/scripts/, tests/r6/{runner,r7,pipeline,process,release}, tests/evidence oracles. Shared files: S7, S11. Draft predecessors: MG-1082, MG-1014. **Acceptance:** R8F35-AC02 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1084 — F35-C No-Python policy test and Python retirement

**Dependency:** MG-1048, MG-1050, MG-1083. **Spec slug:** mg-1084-no-python-policy-test-python. **Scope:** no-Python policy test (only .specify/ and the Ableton path), exceptions, retirement of find_package(Python3) and PYTHONDONTWRITEBYTECODE. Handle F35-C; group G19 (Wave 4). Start: X06. Files: root CMakeLists.txt :104-106, Python-coupled lines in tests/*/CMakeLists.txt. Shared files: S5, S7. Draft predecessors: MG-1083, MG-1048, MG-1050, MG-1085. Later-id ordering (kept out of the Dependency line): MG-1085. **Acceptance:** R8F35-AC04, AC05, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1085 — F31-C Entry retirements and kit-op migration

**Dependency:** MG-1016, MG-1046, MG-1082. **Spec slug:** mg-1085-entry-retirements-kit-op-migration. **Scope:** entry retirements and kit-op migration of the 6 kit-op entries; recovery. Handle F31-C; group G19 (Wave 4). Start: X06. Files: scripts/experiments/eNN/, tools/evidence/entries/, tests/r6/eNN/, frozen.json and evidence_registry.json rows. Shared files: S8. Draft predecessors: MG-1016, MG-1046, MG-1082. **Acceptance:** R8F31-AC06 + the 15 retirements (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1086 — F02-b Feature lifecycle and specs/ folder deletion

**Dependency:** MG-1003. **Spec slug:** mg-1086-feature-lifecycle-specs-folder-deletion. **Scope:** feature lifecycle; physical deletion of specs/ folders after the reader map. Handle F02-b; group G19 (Wave 4). Start: X06 (disposable-repo tests PRE). Files: tools/ledger (lifecycle), deletions. Shared files: S2. Draft predecessors: MG-1003, owner amendment (no specs/ on main), Q-R8-1. **Acceptance:** R8F02-AC04, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1087 — F03-c Retire obsolete checks and relabel

**Dependency:** MG-1021, MG-1036, MG-1086. **Spec slug:** mg-1087-retire-obsolete-checks-relabel. **Scope:** retire obsolete checks and relabel (one change, gated alone: gate/preset regexes, acceptance strings, TL-009). Handle F03-c; group G19 (Wave 4). Start: X06. Files: tests/governance/**, tests/repo_check/**, CMakePresets.json filters, tests/ledger_cpp labels, tests/r6/experiments.cmake relabels. Shared files: S1, S4, S11. Draft predecessors: MG-1021, MG-1036, MG-1086. **Acceptance:** R8F03-AC01 (round8-master-plan.md section 6); the feature's spec names the tests for each.

### Phase — Round 8 wave 4, G20 DAW qualification (F22)

#### MG-1088 — F22-1 DAW report schema 2 and exact comparator

**Dependency:** MG-1020, MG-1040. **Spec slug:** mg-1088-daw-report-schema-2-exact. **Scope:** report schema 2 (per-note tuples, per-event controls); exact comparator with planted negatives. Handle F22-1; group G20 (Wave 4). Start: PRE. Files: tools/repo_check/checks/daw_reports.cpp, tests/daw/. Shared files: S1, S10. Draft predecessors: MG-1020, MG-1040. **Acceptance:** R8F22-AC01, AC03 (native) (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1089 — F22-2 Pack and clip placement check

**Dependency:** MG-1041, MG-1088. **Spec slug:** mg-1089-pack-clip-placement-check. **Scope:** pack and clip placement check: one origin, clip intervals, single conductor. Handle F22-2; group G20 (Wave 4). Start: PRE. Files: tests/daw/. Shared files: none. Draft predecessors: MG-1088, MG-1041. **Acceptance:** R8F22-AC02 (native) (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1090 — F22-3 Scripted DAW edit and reimport compare

**Dependency:** MG-1089. **Spec slug:** mg-1090-scripted-daw-edit-reimport-compare. **Scope:** scripted edit (MIDI_SetNote), host export or owner step, reimport and delta compare. Handle F22-3; group G20 (Wave 4). Start: WIN (DAW host). Files: tools/daw/reaper_import_check.lua, cmake/owner/*.cmake. Shared files: S10. Draft predecessors: MG-1089. **Acceptance:** R8F22-AC04 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1091 — F22-4 DAW qualification evidence and support claims

**Dependency:** MG-1072, MG-1090. **Spec slug:** mg-1091-daw-qualification-evidence-support-claims. **Scope:** qualification evidence and support claims; generated guide table; Ableton manual checklist; export version 3 gate; checklist text. Handle F22-4; group G20 (Wave 4). Start: WIN. Files: production_midi.cpp :475-518 (checklist text only), tools/daw/ableton/**. Shared files: S16, S10. Draft predecessors: MG-1090, MG-1072. **Acceptance:** R8F22-AC05, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

### Phase — Round 8 wave 4, G21 reliability (F40)

#### MG-1092 — F40-A Fault map and reliability tests

**Dependency:** MG-1025, MG-1034, MG-1059. **Spec slug:** mg-1092-fault-map-reliability-tests. **Scope:** fault map (F40-fault-map rows confirmed by a reviewer), crash save, concurrency, disk full, malformed SMF/MGL/JSON corpus, process cleanup. Handle F40-A; group G21 (Wave 4). Start: PRE (separate processes; F08 changes by request). Files: tests/reliability/ (new). Shared files: none. Draft predecessors: MG-1025, MG-1034, MG-1059. **Acceptance:** R8F40-AC01, AC02, AC03 + MAL, PROC (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1093 — F40-B Path, symlink, device-name and Unicode tests

**Dependency:** MG-1092. **Spec slug:** mg-1093-path-symlink-device-name-unicode. **Scope:** path, symlink, device names, Unicode cut; shared name rule requested from F08. Handle F40-B; group G21 (Wave 4). Start: PRE. Files: tests/reliability/paths. Shared files: S12. Draft predecessors: MG-1092. **Acceptance:** R8F40-AC04 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1094 — F40-C Sanitizers, platform matrix and license rerun

**Dependency:** MG-1011, MG-1078, MG-1084, MG-1091, MG-1093. **Spec slug:** mg-1094-sanitizers-platform-matrix-license-rerun. **Scope:** sanitizers (option and CI jobs by F27 request), platform matrix, dependency/license rerun, beginner walkthrough. Handle F40-C; group G21 (Wave 4). Start: X06. Files: sanitizer suppressions, F40 spec. Shared files: S3. Draft predecessors: MG-1093, MG-1011, MG-1084, MG-1078, MG-1091. **Acceptance:** R8F40-AC05, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

### Phase — Round 8 wave 5, G22 qualification and final documents

#### MG-1095 — F23-5 Owner-approved more-space control with note diff

**Dependency:** MG-1077. **Spec slug:** mg-1095-owner-approved-more-space-control. **Scope:** approved "more space" control with note diff (owner approval first), recorded owner task sessions. Handle F23-5; group G22 (Wave 5). Start: WIN. Files: studio_shell.cpp, tests/gui/. Shared files: S19. Draft predecessors: MG-1077; owner approval. **Acceptance:** R8F23-AC06, R8F23-AC01/AC02 human parts, R8F12-AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1096 — F20-c First offline song and latency on the pop slice

**Dependency:** MG-1056, MG-1066, MG-1073. **Spec slug:** mg-1096-first-offline-song-latency-pop. **Scope:** first offline song and latency on the pop slice; human task or "not evaluated"; runs with F41-C. Handle F20-c; group G22 (Wave 5). Start: WIN. Files: journey assertions. Shared files: none. Draft predecessors: MG-1073, MG-1066, MG-1056. **Acceptance:** R8F20-AC01, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1097 — F41-C Preliminary qualification

**Dependency:** MG-1051, MG-1091, MG-1096. **Spec slug:** mg-1097-preliminary-qualification. **Scope:** preliminary qualification (6A): pop tasks, REAPER v3/Ableton records, starter MIDI rights review. Handle F41-C; group G22 (Wave 5). Start: WIN. Files: checklist data, release records. Shared files: S1. Draft predecessors: MG-1051, MG-1091, MG-1096. **Acceptance:** R8F41-AC01..AC06, R8F42-AC05, R8F45-AC04 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1098 — F41-D Final readiness

**Dependency:** MG-1002, MG-1097. **Spec slug:** mg-1098-final-readiness. **Scope:** final readiness (7): drift/lineage reuse, signoffs, owner decision, research protocol handoff. Handle F41-D; group G22 (Wave 5). Start: X06. Files: release_readiness data. Shared files: S1. Draft predecessors: MG-1097, MG-1100, MG-1002. Later-id ordering (kept out of the Dependency line): MG-1100. **Acceptance:** R8F45-AC01, AC02, AC06, R8F42-AC03 (round8-master-plan.md section 6); the feature's spec names the tests for each.

#### MG-1099 — F43-a Documentation consolidation below 40 docs

**Dependency:** none. **Spec slug:** mg-1099-documentation-consolidation-below-40-docs. **Scope:** count and plan only, zero deletion: count record 1, the disposition lists, the owner answers, the projection, the protected steps, the amendment text and the split of the deletions into MG-1112..MG-1126 (the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e)); zero files changed outside its folder, so it can pass on a later gate. The deletions themselves are MG-1112..MG-1126. Handle F43-a; group G22 (Wave 5). Start: PRE (no deletion). Files: its spec folder only. Shared files: none. Draft predecessors: none (narrowed 2026-12-10; the deletions keep MG-1018, MG-1053, MG-1086, MG-1087 as predecessors). **Acceptance:** R8F43-AC06 (round8-master-plan.md section 6; the map is the evidence); SC-001..SC-007 of its spec; the branch diff outside the feature folder is empty; the feature's spec names the tests for each.

#### MG-1100 — F43-b The 14 final documents

**Dependency:** MG-1097, MG-1099. **Spec slug:** mg-1100-14-final-documents. **Scope:** the 14 final files (first song, composer, reference, engineering, research), written on the qualified candidate. Handle F43-b; group G22 (Wave 5). Start: X06. Files: the 14 final files, test READMEs. Shared files: none. Draft predecessors: MG-1099, MG-1097. **Acceptance:** R8F43-AC01..AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each.

### Phase — Round 8 wave 4, G18 paid safety (X06)

#### MG-1101 — F39-E Final turn without tools at the tool-loop limit

**Dependency:** MG-1078, MG-1079. **Spec slug:** mg-1101-final-turn-without-tools. **Scope:** final turn without tools at the tool-loop limit. Today `runToolLoop` (src/ai/toolloop.cpp:66 clamps maxIterations to 1..32; :190 returns `tool.loop_limit`) ends the cell with no final answer. New behaviour: when the limit is hit, send exactly one request with tools withheld. Its worst-case cost (max output tokens at the provider price) is reserved before the request. Its outcome is a valid answer or an invalid outcome with a reason, and it is journaled so a resume never sends it again (never a resend). Tests on a mock provider and transport spy: (1) the limit is hit; (2) exactly one tools-withheld request follows (the spy counts 1, the request has no tool list); (3a) a valid final answer is accepted; (3b) a tool call or malformed reply in the final turn gives an invalid outcome with no further request; (4) a reserve shortfall refuses the final turn before any send; (5) resume after a crash between the final send and its result records uncertain and does not resend. `studio_toolsafety_limits.cpp` scripts never_ends/repeat_call get the new expected sequence. Handle F39-E; group G18 (Wave 4). Start: X06; backlog only, never on the frozen build. Files: src/ai/toolloop.cpp, include/midigenesis/ai/toolloop.h (an option such as finalTurnWithoutTools, default on only for the post-X06 build), src/mcp/studio/studio_toolsafety_limits.cpp, src/cli/studio_toolsafety_inject.cpp (code mapping), toolloop journal hooks. Shared files: none (toolloop.cpp has no other Round 8 writer). Draft predecessors: MG-1079 (reserve), MG-1078 (transport spy). **Acceptance:** R8F39-AC02, AC03 (spec item from the RP-031 A+B research finding; appended id so no row is renumbered) (round8-master-plan.md section 6); the feature's spec names the tests for each.

### Phase — Round 8 wave 2, G11 independent oracles

#### MG-1102 — REV10 S-2/S-7 O2/O3 locked-material and edit-cost oracle with pinned fixtures G01-G21

**Dependency:** MG-1037. **Spec slug:** mg-1102-lock-edit-cost-oracle-fixtures. **Scope:** independent O2/O3 oracle for locked material and edit cost (research handoff S-2 + S-7, owner "Add MG-1102 and 1103 (Recommended)"). Own oracle target (for example `mg_oracle_lock`) registered with `mg_add_oracle_target`; it reads the base SMF, the output SMF and a lock/scope JSON (lock tracks, lock tick ranges, N_scope, scope-check verdicts) and reuses the MG-1037 note-tuple layer source, never product code. O2: lock set L and output O as multisets of note tuples, P as an exact numerator and denominator, D_lock as the two set differences counted by sorted merge; a locked track missing from the output counts all its notes as lost. O3: R_scope, E, E_max = N_base + N_scope and the acceptable flag. Goldens G01-G21 become small SMF fixtures plus one JSON expectations file pinned by sha256 (the manifest digest equals the research S-6 hand-off value); a ctest runs oracle and product on each case and a `--perturb` run per case fills the mutation log. The SMF-level cases G09, G10, G14 and G17 sit in MG-1037's byte fixtures (tests/oracles/fileformat/**) and are read from there. Consumer MG-1045 (KIT-04 independent file/lock/intent checks); it can also serve MG-1059's independent event diff (R8F14-AC01). Handle REV10 S-2/S-7; group G11 (Wave 2). Start: PRE. Files: tests/oracles/lock/** (new), tests/oracles/CMakeLists.txt (target registration and the planted-case count of governance.oracle_independence). Shared files: S18. Draft predecessors: MG-1037; research S-6 hand-computed goldens and the R7 review before implement. Effort about 6 h. **Acceptance:** the planted-case table and independence rules R1-R7 of `docs/lab/research-review-audit/rev10-round8-handoff.md` section 3, and section 8 (21 of 21 cases pass on both sides, 21 of 21 perturbed runs fail on both sides with the perturbed field named, fixture manifest sha256 equal to the S-6 value) (handoff on research/paper at 32c168faf); the feature's spec names the tests for each.

### Phase — Round 8 wave 2, G10 native experiment kit (F46, absorbs F29, F30, F32, F37)

#### MG-1103 — REV10 S-10 Negative and positive controls N1-N4 and P1-P3

**Dependency:** MG-1045, MG-1050, MG-1059, MG-1102. **Spec slug:** mg-1103-negative-positive-controls. **Scope:** a 0 USD control generator per dev brief (research handoff S-10, owner "Add MG-1102 and 1103 (Recommended)"): N1 the base song as output (R0); N2 each offline-arm output scored against a different brief's base and lock set (fixed derangement seed); N3 offline-arm outputs with k = 1, 2, 5 locked pitches changed by +1; N4 the scope checks run on the base song; P1 the engine's scope-only regeneration with locks; P2 a hand-made acceptable edit for 10 briefs (notes supplied by research); P3 as defined in rev10. N2 and N3 use offline outputs only. Expected values are written by research per brief before the generator runs, never taken from a first run; the generator links no oracle code and the oracle reads only its files. Staging: N1 and N3 first; P1 after MG-1059 (scoped regeneration with locks). MG-1102 is a predecessor because every control value must be reproduced by the O2/O3 oracle as well as the product; MG-1050 because N1 and N4 need the O5 range/density/program/bar-count scope checks (with the MG-1049 key check). Consumer MG-1045 (KIT-04 negative metadata/scope faults). Handle REV10 S-10; group G10 (Wave 2). Start: PRE. Files: tools/evidence/kit/controls (new), its tests and dev-brief expectation files. Shared files: S9. Draft predecessors: MG-1045, MG-1102, MG-1050, MG-1059 (P1 only); research expected values and P2 notes. Effort about 3 h engineering plus 2 h research. **Acceptance:** `docs/lab/research-review-audit/rev10-round8-handoff.md` section 11 (handoff on research/paper at 32c168faf): on a dev brief with n = 20 locked notes, N_scope = 12 and 3 scope checks, the N1, N2, N3, N4, P1 and P2 values given there, each reproduced by both product and oracle; the feature's spec names the tests for each.

### Phase — Round 8 wave 3, G13 actual-note intent and inspector (F13 with F21)

#### MG-1104 — REV12 C_F/C_W Distinct composite names and a planted gaming case

**Dependency:** MG-1058. **Spec slug:** mg-1104-distinct-composite-names-gaming-case. **Scope:** the two quantities called "composite" get distinct names (owner "Add all three (Recommended)", relayed by the PM). E09/E11's `lab rank --ranker composite` is the 4-metric fitness mean of leap_recovery, gap_fill, chord_tone_ratio and accent_alignment (src/cli/lab_commands.cpp:427-428, src/evolution/ranking.cpp:120-139); E10/E59's is the weight-profile composite (src/analysis/analysis.cpp:637-671). The old CLI name is refused with a pointer to the new names, never silently aliased. Planted gaming case: a repeated single note must not outscore a varied melody (today 0.8333 against 0.5625 on the rev12 fixtures F-rep and F-CT1). Lands only at X06; RC1 reports keep the old names as run. Handle REV12 3.3/5; group G13 (Wave 3). Start: X06. Files: src/evolution/ranking.cpp, src/cli/lab_commands.cpp, src/analysis/analysis.cpp (composite naming only), their tests. Shared files: none. Draft predecessors: MG-1058. Effort about 6 h. **Acceptance:** `docs/lab/research-review-audit/rev12-construct-checks.md` (research/paper at 51932a979) sections 3.3 and 5 (risk 1): distinct names in CLI output and reports, refusal of the old name with a pointer, and the F-rep/F-CT1 planted case; the feature's spec names the tests for each.

#### MG-1105 — REV12 C_W Weight-profile composite on SMF input without silent renormalisation

**Dependency:** MG-1104. **Spec slug:** mg-1105-weight-composite-smf-no-renormalisation. **Scope:** on SMF input the weight-profile composite reports its unknown weight units (8 of 18 on the rev12 fixtures) instead of renormalising silently; flat planned energy no longer yields energy_arc_fit 0.5 at weight 2, and a single-track song no longer yields role_separation 1.0: both are undefined with a reason. Planted cases W-chord, W-arp (section 3.4), RS-3 (3.11) and EA-2/EA-4 (3.12). Lands only at X06; RC1 reports keep the values as run. Handle REV12 3.4/3.11/3.12; group G13 (Wave 3). Start: X06. Files: src/analysis/analysis.cpp (weight loop, energy_arc_fit, role_separation), their tests. Shared files: none (after MG-1104 in the same file). Draft predecessors: MG-1104. Effort about 6-8 h. **Acceptance:** `docs/lab/research-review-audit/rev12-construct-checks.md` (research/paper at 51932a979) sections 3.4, 3.11, 3.12 and 5 (risk 3): unknown weight units reported, energy_arc_fit and role_separation undefined with a reason on those inputs; the feature's spec names the tests for each.

### Phase — Round 8 wave 2, G11 independent oracles

#### MG-1106 — REV12 Independent port of the baseline composite members

**Dependency:** MG-1105. **Spec slug:** mg-1106-independent-baseline-composite-port. **Scope:** an independent recomputation of the 11 weight-profile composite metrics and the 3 fitness-composite metrics that tests/oracles/metric_family lacks: separate author, standard C++ only, under oracle-independence rules R1-R7 (docs/lab/round8/oracle-independence.md). Research supplies the rules, fixtures and golden values (rev12 sections 3.3-3.13); agents copy them and never derive them from a product run. Handle REV12 4 item 4; group G11 (after MG-1105). Start: X06 (after MG-1105 fixes the members it pins). Files: tests/oracles/metric_family/** (new members), tests/oracles/CMakeLists.txt. Shared files: S18. Draft predecessors: MG-1105; research goldens and R7 review. Effort about 6-8 h. **Acceptance:** `docs/lab/research-review-audit/rev12-construct-checks.md` (research/paper at 51932a979) section 4 item 4 and the planted cases of sections 3.3-3.13 with research's values; governance.oracle_independence lists the port; the feature's spec names the tests for each.

### Phase — Round 8 wave 3, G13 actual-note intent and inspector (F13 with F21)

#### MG-1107 — FB-024 One melody-line rule across metric families

**Dependency:** MG-1058. **Spec slug:** mg-1107-one-melody-line-rule. **Scope:** today the baseline, interval and song metrics read the MG-617 line (analysis::melodyNotes), while form, development and expressive read "Lead track, else highest mean pitch" (owner "Add both (Recommended)", relayed by the PM). Fix: one melody-line function for all families, or a recorded rule per metric plus a divergence measure. Handle FB-024; group G13 (Wave 3). Start: X06 (metric values of registered entries change; RC1 reports keep the values as run). Files: src/analysis/analysis.cpp melody line, src/analysis/metric_form.cpp, metric_development.cpp, metric_expressive.cpp, metric_families.h, their tests. Shared files: none (metric_registry.cpp stays with MG-1058). Draft predecessors: MG-1058. Effort about 4 h. **Acceptance:** `docs/lab/paper/findings-backlog.md` (research/paper at c26ed7ecb) FB-024: on the dev set, report the share of songs where the lines differ and the metric deltas; after the change all families read the same line; the feature's spec names the tests for each.

### Phase — Round 8 wave 3, G16 recipes, motif and audition core

#### MG-1108 — FB-028 Plan-to-MGL realisation keeps the declared mode

**Dependency:** none. **Spec slug:** mg-1108-plan-to-mgl-keeps-declared-mode. **Scope:** the plan-to-MGL realisation (`viaMgl`, src/evolution/comparative_benchmark.cpp:108, through ai::planToJson, mgl::migrateJson and mgl::compile) keeps the declared mode; the raised degree appears only where the plan asks for it (E57, P001, seed 2026: arms A1 and A2 declare D minor but sound F# above F; traced by MG-889) (owner "Add both (Recommended)", relayed by the PM). No Round 8 row owns this code path (no entry names comparative_benchmark.cpp, the plan JSON or the MGL compile path), so the Dependency is none; if the fix lands in src/mgl/directives.cpp it follows MG-1071 there. Handle FB-028; group G16 (Wave 3). Start: X06 (after the paid window and X06). Files: the realisation path the spec locates (src/evolution/comparative_benchmark.cpp, the src/ai plan JSON, the src/mgl compile path), tests/cli (cli.r6_lab_arm_minor_mode). Shared files: none. Draft predecessors: none; MG-889 trace. Effort about 3 h. **Acceptance:** `docs/lab/paper/findings-backlog.md` (research/paper at c26ed7ecb) FB-028: `cli.r6_lab_arm_minor_mode`, arms A1 and A2 for P001 seed 2026 have F# below 1% of duration, and the stored and notes-only keys read D minor; the feature's spec names the tests for each.

### Phase — Round 8 wave 2, G10 native experiment kit (F46, absorbs F29, F30, F32, F37)

#### MG-1109 — Scoped paid request builder: S, W and S-nolock templates on a new paid route

**Dependency:** MG-1044. **Spec slug:** mg-1109-scoped-paid-request-builder. **Scope:** a scoped paid request builder (owner "i agree, as you recommneded", relayed by the PM): the S, W and S-nolock request templates on a new paid route. Today the only paid route is the whole-song bench (src/evolution/comparative_benchmark.cpp:425 `realArmSystemPrompt()`, :441 `realArmUserText()`), so arm S needs new route code too. One shared scoped request (system turn, user turn, at most one repair turn) with the bench route's model, effort and transport unchanged; the templates and route rules are taken from the cited research files, never copied into the plan. Paid calls are never tests: every test runs on a mock provider or zero transport (transport spy count 0). Held with no ids until the A5 pilot shows the need: the arm-D planner path and the independent continuity oracle. Handle 400 USD study staging; group G10 (with MG-1043/MG-1044). Start: X06. Files: a new scoped request route beside src/evolution/comparative_benchmark.cpp (the bench route stays byte-unchanged), its templates and mock-transport tests. Shared files: S9. Draft predecessors: MG-1044 (first-request hash and lineage fields), MG-1043 (eight-arm seeded order). Effort about 4-6 h. **Acceptance:** the scoped request shape, the S, W and S-nolock templates and their mock/zero-transport tests of `docs/lab/research-review-audit/design-gap-routes.md` sections 1, 2, 4 (route B, S-nolock) and 6 (route C, W whole-song) (research/paper at d00a009aa) and `docs/lab/research-review-audit/option3-400-proposal.md` (research/paper at f0037281d); no test makes a paid call; the feature's spec names the tests for each.

### Phase — Round 8 wave 2, G10 native experiment kit (F46, absorbs F29, F30, F32, F37)

#### MG-1110 — FB-076 Brief overlap-audit tool (`mg_evidence`, counts only)

**Dependency:** none. **Spec slug:** mg-1110-brief-overlap-audit-tool. **Scope:** the brief overlap-audit tool (owner "Add MG-1110 (Recommended)", relayed by the PM; research FB-076, R14 D9): a small Qt-free `mg_evidence` command, deterministic and offline, that reads an audit rules file by sha256 and reports counts only, never brief text, for the text measures A1 and A10 and the plan and motif measure A9 (r14-brief-authoring.md:355-360 section 3.6 and :468 D9; goldens OA-1..OA-7 in its section 3.2). Research supplies the rules file and the goldens; agents copy them and never derive them from a run. It blocks the 400 USD study: no brief is sealed without it. Placement G10 by subsystem: it is an `mg_evidence` command beside the kit tooling under tools/evidence (G11 holds the tests/oracles targets). No Round 8 row owns a brief audit, so the Dependency is none. Handle FB-076; group G10 (Wave 2). Start: PRE (offline tool, no RC1 entry reads it). Files: tools/evidence/ (new audit command and its registration), its tests and the research rules file and goldens as pinned fixtures. Shared files: S9. Draft predecessors: none; research rules file and goldens. Effort about 3-4 h. **Acceptance:** `docs/lab/paper/findings-backlog.md` FB-076 (research/paper at 88ef63c85, sha256 9ef4680528627cd850911ed38291fa065f3007374d5cf65d07b710ee0e3f57ed): OA-1..OA-7 give the written values; three planted motif pairs give the stated verdicts (a transposed copy is flagged, a one-note change in a 6-note theme is not, a scale run is exempt); the report names the rules-file sha256 and the tool version; the output holds no brief text; the feature's spec names the tests for each.

### Phase — Round 8 wave 3, G17 studio tasks

#### MG-1111 — E32 album route: auto album records an mg.album/1 revision

**Dependency:** MG-746. **Spec slug:** mg-1111-auto-album-records-album-revision. **Scope:** auto album stores an mg.album/1 album revision from its track branches, so `album duplicates` and the other album commands see the album it made (owner decision, lead session 2026-12-10, verbatim: "Auto album saves an album"). Today the auto album route (src/composer/autonomous_album.cpp, src/cli/studio_auto.cpp) leaves track branches but no album revision, so the E32 album route has no album for the MG-746 near-duplicate guard to read. The E32 step list (tools/evidence/entries/e32.cpp) gains the album step, and a test runs the real studio, not the simulated one. The MG-746 guard and its exemption are unchanged. Handle E32 album route; group G17 (Wave 3). Start: X06. Files: src/composer/autonomous_album.cpp, src/cli/studio_auto.cpp, src/workspace/album_store.cpp (album revision write only), tools/evidence/entries/e32.cpp, their tests. Shared files: none. Draft predecessors: MG-746. Effort about 4 h. **Acceptance:** after `studio auto album` on a development brief, the workspace holds an mg.album/1 revision naming every track branch the run made, and `album duplicates` and the other album commands read it; the E32 step list includes the album step; a test against the real studio binary (not the simulated studio) proves both; no provider call; the feature's spec names the tests for each.

### Phase — Round 8 wave 5, G22 qualification and final documents

#### MG-1112 — F43-A Generated outputs out of docs/

**Dependency:** MG-1099, MG-1018. **Spec slug:** mg-1112-generated-outputs-out-of-docs. **Scope:** 164 R15 files plus `feature-evidence.md`: every generator (`cmake/regen_generated.cmake`, `cmake/goldens_update.cmake`, `mg_ledger evidence`, `mg_ledger owner-review`) writes outside `docs/`; generated goldens become test resources; the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e), id A. Predecessor note: the 2 ledger views move only with CLAUDE.md amendment (b) of count-record.md section 11 in the owner's words. Group G22 (Wave 5). Start: after the experiments end. Files: the generators and their outputs. Shared files: none. **Acceptance:** recount: 0 generated-marker files under `docs/`; regeneration byte-identical at the new paths; `governance.owner_review` green; no generated prose re-tracked under a data folder without a machine reader (R8F44-AC02 negative); the feature's spec names the tests for each.

#### MG-1113 — F43-B Reader migration and resource moves

**Dependency:** MG-1099, MG-1018, MG-1053, MG-1086, MG-1087. **Spec slug:** mg-1113-reader-migration-resource-moves. **Scope:** 1,350 non-prose resources and the 170 code-read prose files: readers repointed, machine-read files moved to resource paths, human prose queued for the manual; likely split by area (public `docs/cli`, `docs/mgl`, `docs/mcp`; `docs/lab/reference` and catalogs; engineering register and rounds data) under cycle-time rule 7; the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e), id B. Group G22 (Wave 5). Start: after the experiments end. Files: the moved resources and their readers. Shared files: none. **Acceptance:** `git grep` finds no reader of any moved path; the recount shows the rows gone from `docs/`; targeted tests and the batch gate green; Windows outputs byte-identical; the feature's spec names the tests for each.

#### MG-1114 — F43-C Test and tool README fold

**Dependency:** MG-1099, MG-1100. **Spec slug:** mg-1114-test-tool-readme-fold. **Scope:** 45 test READMEs and 3 script/example READMEs folded into the manual testing volume (MG-1100, or the manual's Wave 0); files removed after X06; the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e), id C. Group G22 (Wave 5). Start: after the experiments end; removal after X06. Files: tests/**/README*, scripts/ and examples/ READMEs, the manual testing volume. Shared files: none. **Acceptance:** 0 `README*`/`SOURCE*`/`NOTES*` prose under `tests/`, `scripts/`, `examples/`; each folded section names its source path and commit; no test reads a README; the feature's spec names the tests for each.

#### MG-1115 — F43-D1 Reproduce rules source

**Dependency:** MG-1099, MG-1113. **Spec slug:** mg-1115-reproduce-rules-source. **Scope:** `mg_evidence reproduce` reads `v2/reproduction-rules.md` by a fixed path and records its sha256 (`tools/evidence/reproduce_track.h`, `reproduce_track.cpp`); give it a pinned commit-and-sha256 source, update `tests/r6/r7/reproduce_check.py` and the cite-only readers; the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e), id D1. Group G22 (Wave 5). Start: after the experiments end. Files: tools/evidence/reproduce_track.*, its tests. Shared files: none. **Acceptance:** reproduce reports a byte-identical rules sha256 before and after on dev fixtures; no reader opens the working-tree path; then the file may merge into topic 3; the feature's spec names the tests for each.

#### MG-1116 — F43-D2 Citations check sources

**Dependency:** MG-1099. **Spec slug:** mg-1116-citations-check-sources. **Scope:** the citations check (`scripts/experiments/citations.py`, `tests/r6/paper/citations/test_citations.py`, `governance.r6_citations_*`) reads `tools/integrate.py`'s counting rule, `SOURCES.md`, `sources.json`, `bibliography.bib`, `evidence-register.json` and the `C##`/`review-*.json` files; move the counting rule to its Round 8 C++ home (after the Round 8 C++ citations work) and repoint the check to the merged topic files (`sources.md`, `assertionoutline.md`) or pinned sources; `SOURCES.md` -> `sources.md` as a two-step `git mv` with its readers in the same change; the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e), id D2. Group G22 (Wave 5). Start: after the experiments end. Files: the citations check and its readers. Shared files: none. **Acceptance:** `governance.r6_citations_recount` gives the same counted links before and after; `integrate.py` writes nothing before its 8 outputs merge; no reader of a deleted path remains; the feature's spec names the tests for each.

#### MG-1117 — F43-D3 Style-band sources

**Dependency:** MG-1099, MG-1116. **Spec slug:** mg-1117-style-band-sources. **Scope:** `tools/repo_check/checks/style_band_sources.cpp` (`governance.r6_style_band_sources`) reads the `C13`, `C15`, `C16` JSON; repoint it to the merged evidence in `assertionoutline.md` or a pinned commit; the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e), id D3. Group G22 (Wave 5). Start: after the experiments end. Files: tools/repo_check/checks/style_band_sources.cpp, its test. Shared files: none. **Acceptance:** check result identical before and after; no read of `evidence/literature/C*.json`; the feature's spec names the tests for each.

#### MG-1118 — F43-D4 X1 census input

**Dependency:** MG-1099, MG-1113. **Spec slug:** mg-1118-x1-census-input. **Scope:** `tests/cmake/x1_census.cmake` (`regression.x1_census`) reads `exp/briefs.json` (sha256-pinned) and cites `exp/x12_run.py`; move the input to `tests/fixtures/` unchanged or read it by pinned commit; the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e), id D4. Group G22 (Wave 5). Start: after the experiments end. Files: tests/cmake/x1_census.cmake, the input. Shared files: none. **Acceptance:** census identical; `briefs.json` sha256 equals the `artifact-manifest.json` pin; the feature's spec names the tests for each.

#### MG-1119 — F43-D5 Corpus census input

**Dependency:** MG-1099, MG-1113. **Spec slug:** mg-1119-corpus-census-input. **Scope:** `tests/r6/corpus/corpus_census_check.cpp` reads `exp/x8-results.md` (`kX8`, CC-002 plan counts); repoint it to topic 5 or a pinned commit; the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e), id D5. Group G22 (Wave 5). Start: after the experiments end. Files: tests/r6/corpus/corpus_census_check.cpp. Shared files: none. **Acceptance:** CC-002 counts identical before and after; the feature's spec names the tests for each.

#### MG-1120 — F43-D6 Manuscript readers

**Dependency:** MG-1099. **Spec slug:** mg-1120-manuscript-readers. **Scope:** `tools/evidence/tables.h` (`kManuscriptFile`) and `tests/r6/paper/drift/drift.cpp` (`governance.r6_drift_*`) read `manuscript.md`; its path stays, but appendices A-J move to topic 3, so both readers are re-checked against the rewritten file; the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e), id D6. Group G22 (Wave 5). Start: after the experiments end. Files: tools/evidence/tables.h, tests/r6/paper/drift/drift.cpp. Shared files: none. **Acceptance:** `governance.r6_drift_*` and the tables output pass on the rewritten manuscript; no table source left in a moved appendix; the feature's spec names the tests for each.

#### MG-1121 — F43-D0 Paper merge by research's map

**Dependency:** MG-1099, MG-1115, MG-1116, MG-1117, MG-1118, MG-1119, MG-1120. **Spec slug:** mg-1121-paper-merge-research-map. **Scope:** research performs the merge of research-owned text by its map (research map e34ec8af3: 562 -> 19; 527 into topics, 7 records, 28 deleted); engineering only lands it through gates once D1-D6 (MG-1115..MG-1120) are done for the files they block; `v2/equivalence-checklist.md` content goes to engineering's testing volume (MG-1114), not topic 5. Also needs X06 and research's closing verdict (not ledger ids). Owner 2026-12-10 09:26 EST: "researches merge plan, but dont lose the assertion outline". the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e), id D0. Group G22 (Wave 5). Start: X06. Files: docs/lab/paper (research-owned). Shared files: none. **Acceptance:** research's final set present (19); `assertionoutline.md` kept whole (20 claims, 80 reasons, every E-line; census of claim ids, reason ids and evidence keys with locators identical before and after; any reshaping refused without a separate owner decision); the 8 records and `deviations.md` byte-unchanged (append-only rows excepted); hash-pinned working files deleted only after X06 plus amendment 11 a, each with a locator row whose `git show <commit>:<path> | sha256sum` matches the recorded pin; the feature's spec names the tests for each.

#### MG-1122 — F43-D7 Research files outside the paper

**Dependency:** MG-1099. **Spec slug:** mg-1122-research-files-outside-paper. **Scope:** placeholder for research's second map (rulings 26.6: the other `docs/lab` research folders); scope, readers and acceptance are taken from that map when it lands (a wording note then, no new id); the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e), id D7. Group G22 (Wave 5). Start: after research's second map. Files: from that map. Shared files: none. **Acceptance:** to be filled from research's second map; the feature's spec names the tests for each.

#### MG-1123 — F43-E Protected fold after X06 and the legal moves

**Dependency:** MG-1113, MG-1121, MG-1100. **Spec slug:** mg-1123-protected-fold-after-x06. **Scope:** 205 fold paths and the 3 legal moves, by the steps of count-record.md section 10, in signed waves; also needs the X06 closeout and amendment 11 a (not ledger ids). Legal moves, owner 2026-12-10 09:42 EST (PM session), verbatim: "Approve the moves (Recommended)": `dependencies.json` moves out of `docs/`, and the GFDL and LGPL texts fold complete into THIRD_PARTY_NOTICES; the MIT license is unchanged. The 5 engineering registration files are not folded here (MG-1124). the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e), id E. Group G22 (Wave 5). Start: X06. Files: the fold paths, THIRD_PARTY_NOTICES, dependencies.json. Shared files: none. **Acceptance:** locator check green for every folded path; owner approval per path recorded; archive tag only on its separate authorization; registration files byte-unchanged; the GFDL and LGPL texts complete in THIRD_PARTY_NOTICES and the MIT license byte-unchanged; no reader of the old `dependencies.json` path; the feature's spec names the tests for each.

#### MG-1124 — F43-E2 Registration file fold after closeout

**Dependency:** MG-1123. **Spec slug:** mg-1124-registration-file-fold. **Scope:** owner 2026-12-10 09:42 EST (PM session), verbatim: "Fold after closeout": the 5 engineering registration files fold after X06, with a `tools/ledger/repath.cpp` change and a locator table, in one signed wave. Separate from MG-1123 because MG-1123 keeps the registration files byte-unchanged. Also needs the X06 closeout (not a ledger id). the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e), id E (registration fold). Group G22 (Wave 5). Start: X06. Files: the 5 registration files, tools/ledger/repath.cpp, the locator table. Shared files: none. **Acceptance:** each of the 5 files resolves through the locator table from git objects (commit, path, sha256 equal to the recorded bytes); `mg_ledger registration-unchanged` and the repath tests pass with the new paths; one signed wave with the owner's approval recorded; the feature's spec names the tests for each.

#### MG-1125 — F43-F Retire and merge waves

**Dependency:** MG-1100, MG-1113. **Spec slug:** mg-1125-retire-merge-waves. **Scope:** 349 retire and 39 merge rows, `steer.md`, `inventory-review.md`, and rows for the 17 cited-untracked paths; also needs X06 (not a ledger id); the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e), id F. Group G22 (Wave 5). Start: X06. Files: the retire and merge rows. Shared files: none. **Acceptance:** owner approval per path; each wave a new count record; the feature's spec names the tests for each.

#### MG-1126 — F43-G Permanent count check and final recount

**Dependency:** MG-1100, MG-1112, MG-1113, MG-1114, MG-1121, MG-1122, MG-1123, MG-1124, MG-1125. **Spec slug:** mg-1126-permanent-count-check-final-recount. **Scope:** permanent C++ count check under `tools/repo_check` (a planted 40th file fails, an unknown class fails, moved or disguised prose is counted) and the final recount at or under 39; the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e), id G. Group G22 (Wave 5). Start: X06. Files: tools/repo_check (new check), its tests. Shared files: none. **Acceptance:** R8F44-AC01/AC02; final record total at or under 39; the feature's spec names the tests for each.

### Phase — Round 8 wave 4, G18 paid safety (X06)

#### MG-1127 — FS-A fullsong safe spend path (MG-375 variants on the key ring)

**Dependency:** MG-1101. **Spec slug:** mg-1127-fullsong-safe-spend-path. **Scope:** FS-A (research hand-off b9-fullsong-route-handoff.md on research/paper): a real mock adapter for `real_validation fullsong --mock` (today it builds the real Claude adapter and sends); a no-send dry run with W pricing; `--song-cap-usd`; the key ring, the shares, the cap reservation and the 800 credit gate; strict options (unknown or conflicting options refused); `--variant plan_only|tool_use` (MG-375) on the same path; checkpoint and no-resend semantics as in aisong; a defaults-identity proof; mock tests. No paid fullsong send happens before this passes. Source: steering 13.R2 G8; owner 2026-12-10 11:04 EST, verbatim: "Fold into O, ~$30-100 (Recommended)" (the USD 400 study hand-off); PM accepted the id 11:10 EST; widened to FS-A on the b9 hand-off. Size M. Group G18 (Wave 4). Start: after the experiments end; never on the frozen build. Files: src/cli/real_validation fullsong paths, the mock adapter, their tests. Shared files: none. **Acceptance:** with the mock adapter only (a transport spy counts 0 provider sends): `--mock` never builds the real adapter; the dry run sends nothing and prices with W; `--song-cap-usd`, the key ring, the shares, the cap reservation and the 800 credit gate refuse before any send when exceeded; strict options refuse unknown or conflicting options; both variants checkpoint and never resend an uncertain request; with defaults the requests and outputs are byte-identical to today (defaults-identity proof); the feature's spec names the tests for each.

#### MG-1128 — Plan stage output limit, bounded continuation and single stop code

**Dependency:** none. **Spec slug:** mg-1128-plan-output-limit-continuation. **Scope:** the aisong plan call gets its own output-token limit, separate from the role limits; one bounded continuation turn when the plan stops at the limit, with its worst-case cost reserved before the send and no resend of an uncertain request; one failure code per stop reason (today one max-token stop is logged as both provider.max_tokens and response.truncated); tests: mock A1-A4, live L1-L2 under a cap. Source: research b6 (research/paper 7c01540bd): 32 of 136 M-batch stops were single plan calls at exactly 8192 output tokens with no repair; steering 13.R2 G3. Observability (research request, rulings section 35, research/paper 336942f6a): from Round 8 aisong's result.json records the turns used and the outcome of every role loop (success included), the role on each `wire.results[]` send, a budget.tokens refusal counter, the granted max_tokens of every call, and `--plan-max-tokens`. Size M+; the observability part may be split into its own id at the specify step if the feature grows past about 3 h (cycle-time rule 7). Group G18 (Wave 4). Start: after the experiments end; never on the frozen build. Files: the aisong plan stage, its provider stop mapping and result writer, their tests. Shared files: none. **Acceptance:** mock A1-A4: the plan limit is applied apart from the role limits; a plan stopped at the limit gets exactly one continuation turn whose worst-case cost is reserved before the send, a reserve shortfall refuses it before any send, and an uncertain continuation is never resent; each stop reason gives exactly one failure code; result.json carries the per-role-loop turns and outcome, the role of each wire.results[] send, the budget.tokens refusal count, each call's granted max_tokens and --plan-max-tokens; live L1-L2 run only under an owner-approved cap; the feature's spec names the tests for each.

### Phase — Round 8 wave 4, G19 Python closure and retirement (X06)

#### MG-1129 — Newcombe paired interval: method-8 label and a true method-10 function

**Dependency:** none. **Spec slug:** mg-1129-newcombe-paired-method-10. **Scope:** (1) `paired_risk_difference` (scripts/experiments/stats.py:558-578) and its C++ port (src/analysis/experiment_stats_proportion.cpp:220-242) stay numerically unchanged and are relabelled method 8 (plain phi) in the docstring, the name or alias and the outputs that name the method; (2) a separate method 10 function in Python and C++ with the continuity-corrected phi numerator max(eh - fg - n/2, 0) when eh > fg (and the symmetric case); (3) golden tests in both languages: (20,12,2,16) at 95% gives 0.0562 to 0.3292, goldens for (35,14,0,1), (1,98,0,1) and (27,0,0,27), margin zero for (54,0,0,0) and (0,30,0,0), negative phi for (2,97,1,0); (4) tests/r6/stats/test_effects.py:122-133, which encodes the same plain formula, is fixed so it catches a method 8/10 mix-up; (5) Python/C++ parity of the new function in governance.r6_stats_parity. (6) the Round 8 stats oracle: tests/oracles/stats_methods/proportion.cpp:145-176 `newcombePairedScore` computes plain phi under the method-10 label and its goldens (contract/goldens/newcombe_paired_score.json) are plain-phi values; it computes the continuity-corrected phi for method 10 and its goldens are replaced by research's section 36 set, so the oracle is independent of the product formula; (7) callers that inherit the label, `tost_paired_proportions` (scripts/experiments/stats.py:784-790) and the paired form of `studio stats proportion` (studio_stats.cpp:344), are labelled method 8 or routed to the new method-10 function behind a defaults-identity proof; (8) scripts/experiments/README.md:153 wording fixed. Constraints: no frozen binary, registered script or RC1 result changes; a post-run sweep item. Research's USD 400 study oracle row is blocked until item 6 lands, so this id is in the first batch after research's T6 verdict. Source: research rulings section 36 (research/paper ae0957488 and its update), checked against Newcombe 1998 p. 2639 and Table III. Size M. Group G19 (Wave 4). Start: after the experiments end. Files: scripts/experiments/stats.py, src/analysis/experiment_stats_proportion.cpp and its header, tests/r6/stats/test_effects.py, tests/oracles/stats_methods/proportion.cpp and its goldens, studio_stats.cpp, scripts/experiments/README.md, the parity registration. Shared files: none. **Acceptance:** method 8 outputs are unchanged apart from the method label; method 10 matches the goldens above in Python and C++ (0.0562 to 0.3292 for (20,12,2,16) at 95%); the margin-zero and negative-phi cases pass; the fixed test_effects.py fails on a planted method 8/10 swap; the stats oracle's newcombePairedScore reproduces research's section 36 goldens with continuity-corrected phi; tost_paired_proportions and the paired studio stats proportion carry the right method label or route, with defaults identity; README.md:153 corrected; governance.r6_stats_parity covers the new function; no frozen binary, registered script or RC1 result changes; the feature's spec names the tests for each.

### Phase — Round 8 wave 2, G10 native experiment kit (F46, absorbs F29, F30, F32, F37)

#### MG-1130 — MG-1045 amendment: product-side scope checks (S11-8)

**Dependency:** MG-1045, MG-1049. **Spec slug:** mg-1130-product-side-scope-checks. **Scope:** the product computes `N_base`, `N_scope` and every scope-check verdict (the closed list after the owner's S-12 decision: GM program, key via the independent theory method of MG-1049, and the others of MG-1102 FR-008) on the output's scope-track tuples found by track name; `kit check` stops taking them as inputs (S11-8, left out of MG-1045 by its spec). It must land before any study claim rests on S11-8. research positions a6 (research/paper c2b002b01, rulings-2026-12-10.md section 23; round8/r8-positions-a6 e43339a32), allotted by the lead 2026-12-10 under cycle-time rule 8 (no reopen). Group G10 (Wave 2). Start: PRE. Files: tools/evidence/kit/verify/check.cpp, the kit check inputs, their tests. Shared files: none. **Acceptance:** the product-side `N_base`, `N_scope`, `E_max` and scope-check verdicts equal MG-1102's oracle on every product-leg case (0 divergences), with planted failing scope checks detected; MG-1102's "Not compared" list loses those fields; no study claim cites S11-8 before this passes; the feature's spec names the tests for each.

### Phase — Round 8 wave 4, G19 Python closure and retirement (X06)

#### MG-1131 — Native judge for the workspace fault oracle

**Dependency:** MG-1083. **Spec slug:** mg-1131-native-workspace-fault-judge. **Scope:** replace tests/scripts/test_workspace_fault_oracle.py with a native, product-free judge: faults are injected by the product's own test-only statement hook at each SQL statement of one commit (research's dated amendment of D2 condition c: allowed when the property is transactional atomicity), and the judge checks the workspace state after each fault with planted partial-state cases; then the Python file, its registration and its census and map rows (pending MG-1083, map MG-1083h) are removed. Not a permanent Python exception (CLAUDE.md names two). research positions a6 (research/paper c2b002b01, rulings-2026-12-10.md section 23; round8/r8-positions-a6 e43339a32), allotted by the lead 2026-12-10 under cycle-time rule 8 (no reopen). Group G19 (Wave 4). Start: PRE. Files: the new native judge, tests/scripts/test_workspace_fault_oracle.py (removed), the census and map rows. Shared files: none. **Acceptance:** the native judge gives the same verdict as the Python oracle on every statement fault of the reference commit before the Python is removed; planted partial-state cases are rejected; the judge links no product code; the census and map rows are gone; the feature's spec names the tests for each.

### Phase — Round 8 wave 2, G11 independent oracles

#### MG-1132 — MG-1102 follow-up: R14 section 2 alignment of the scope-check layer

**Dependency:** MG-1102. **Spec slug:** mg-1132-r14-scope-check-alignment. **Scope:** align MG-1102's O5 scope-check layer with R14 section 2 (the open item in MG-1102's PROTOCOL.md), with research's goldens committed first and verbatim before any oracle change; the layer is not used for the USD 400 study until this passes. research positions a6 (research/paper c2b002b01, rulings-2026-12-10.md section 23; round8/r8-positions-a6 e43339a32), allotted by the lead 2026-12-10 under cycle-time rule 8 (no reopen). Group G11 (Wave 2). Start: after research's R14 goldens. Files: tests/oracles/lock/ (scope-check layer, PROTOCOL.md), the goldens. Shared files: none. **Acceptance:** research's R14 goldens are committed before the change and the oracle reproduces them exactly; planted misalignments fail; PROTOCOL.md's R14 open item is closed; the feature's spec names the tests for each.

### Phase — Round 8 wave 4, G18 paid safety (X06)

#### MG-1133 — FS-B fullsong study inputs

**Dependency:** MG-1127, MG-1078, MG-1079. **Spec slug:** mg-1133-fullsong-study-inputs. **Scope:** FS-B (research hand-off b9-fullsong-route-handoff.md): fullsong takes a brief and seed input, a form, a tool-turn bound and matched prompts, so the study's fullsong arms are comparable with aisong. Size M-L (cycle-time rule 7 applies at specify). Group G18 (Wave 4). Start: after MG-1127 passes. Files: the fullsong input path, its tests. Shared files: none. **Acceptance:** on the mock adapter: brief, seed, form, tool-turn bound and prompt template are read from the inputs and recorded; the tool-turn bound stops the loop at the bound; matched prompts are byte-identical to the aisong arm's for the same brief; no provider call; the feature's spec names the tests for each.

#### MG-1134 — FS-C fullsong records and resume

**Dependency:** MG-1127. **Spec slug:** mg-1134-fullsong-records-resume. **Scope:** FS-C (research hand-off b9-fullsong-route-handoff.md): a checkpoint settings line, result.json aligned with aisong's fields, the kept .mid of every song, and qualification on the mock adapter and on local Qwen. Size M. Group G18 (Wave 4). Start: after MG-1127 passes. Files: the fullsong checkpoint and result writers, their tests. Shared files: none. **Acceptance:** the checkpoint holds the settings line, and a resume after a planted stop continues the same cell without resending an uncertain request; result.json carries the aisong fields; every song is kept as .mid with its sha256; qualification passes on the mock adapter and on local Qwen (loopback, no paid send); the feature's spec names the tests for each.

### Phase — Round 8 reserved ids

#### MG-1135 — Reserved: steer H2 in-app adapter vs stdio MCP parity (proposed, not allocated)

**Dependency:** none. **Spec slug:** mg-1135-reserved-steer-h2. **Scope:** reserved, not allocated: steer.md on round8/integ names MG-1135 as the proposed H2 (in-app adapter vs stdio MCP parity), which waits for owner or PM acceptance. No work, bind or spec folder under this id until then; on acceptance this entry gets its scope by a plan correction. (The long-path archive export first drafted here is MG-1139.) **Acceptance:** none until the owner or PM accepts H2.

### Phase — Round 8 wave 2, G10 native experiment kit (F46, absorbs F29, F30, F32, F37)

#### MG-1136 — E31 summary writes null for an empty arm

**Dependency:** none. **Spec slug:** mg-1136-e31-summary-null-empty-arm. **Scope:** tools/evidence/entries/e31.cpp writes 0 through `meanOr0` for an arm with no values (arm A's order percentile and relations_pass; 3190b5597 lines 326-329, 461, 488-490); it writes null ("no source") instead. Research rulings section 46. Group G10 (Wave 2). Start: after research's T6 verdict; no product change before then. Files: tools/evidence/entries/e31.cpp, its tests. Shared files: none. **Acceptance:** an empty arm's summary fields are null (no source), never 0, asserted by an empty-arm test; arms with values are byte-identical to today; frozen records untouched; the feature's spec names the tests for each.

### Phase — Round 8 wave 3, G17 studio tasks

#### MG-1137 — studio auto log addresses an album run

**Dependency:** none. **Spec slug:** mg-1137-auto-log-album-run. **Scope:** At 3190b5597 `studio auto log --run N` looks up only `auto/run-N` (src/cli/studio_auto.cpp:47, :122-131; schema :714/:717), while `auto album` creates `auto-album/run-N` (src/composer/autonomous_album.h:46, autonomous_album.cpp:300) and its `log_run` is a decision-log index (:332). Add an album selector (for example `--album-run N`) or have `auto album` return an id that `auto log` accepts. Research rulings section 49. Group G17 (Wave 3). Start: after research's T6 verdict; no product change before then. Files: src/cli/studio_auto.cpp, src/composer/autonomous_album.*, their tests. Shared files: none (MG-1111 also touches autonomous_album.cpp and studio_auto.cpp; schedule after or with it). **Acceptance:** a test runs `studio auto album` then `studio auto log` on its run and succeeds; `auto log --run N` on `auto/run-N` behaves exactly as today; the schema documents the selector; the feature's spec names the tests for each.

### Phase — Round 8 wave 2, G10 native experiment kit (F46, absorbs F29, F30, F32, F37)

#### MG-1138 — E31 new entry version using the album-aware log

**Dependency:** MG-1137. **Spec slug:** mg-1138-e31-album-aware-log-entry. **Scope:** scripts/experiments/e31/analysis.py:75 passes the album's `log_run` to `auto log --run`; a new E31 entry version calls the album-aware log of MG-1137. Frozen records and the registered E31 version are untouched. Research rulings section 49. Group G10 (Wave 2). Start: after research's T6 verdict; no product change before then. Files: the new E31 entry version (tools/evidence/entries, scripts/experiments/e31), its tests. Shared files: none. **Acceptance:** the new E31 version reads the album run's decision log through the album-aware selector on dev fixtures; the registered E31 version and its frozen records are byte-unchanged; the feature's spec names the tests for each.

### Phase — Round 8 wave 4, G21 reliability (F40)

#### MG-1139 — Long-path archive export

**Dependency:** none. **Spec slug:** mg-1139-long-path-archive-export. **Scope:** `studio export --format archive` fails its verify step (ws.archive.io, src/workspace/archive_container.cpp:291) when the working folder is longer than about 155 characters on Windows; the parity test e057 fails in long worktree paths for this reason (already on 8555d5e46; probe C:/GIT/MidiGenesis-out/reserve-build/v2-evidence/e057-pathlength/probe.txt). Fix the archive write and verify paths for long working folders. Lead allocation 2026-12-10 on the coordinator's brief; first drafted as MG-1135 and moved here because steer.md (round8/integ) reserves MG-1135 for the proposed H2 in-app adapter vs stdio MCP parity. Group G21 (Wave 4). Start: after research's T6 verdict; no product change before then. Files: src/workspace/archive_container.cpp, its tests. Shared files: none. **Acceptance:** `studio export --format archive` and its verify step succeed with a working folder of 200 or more characters on Windows, proven by a test that creates such a folder; e057 passes in a long worktree path; short-path archives are byte-identical to today; the feature's spec names the tests for each.

### Phase — Round 8 wave 2, G10 native experiment kit (F46, absorbs F29, F30, F32, F37)

#### MG-1140 — Listening packet per b5 Rev 3

**Dependency:** MG-1045, MG-294, MG-284. **Spec slug:** mg-1140-listening-packet-b5-rev3. **Scope:** `studio listen packet` and `studio listen unblind`; `mg_evidence listening-check`; ITU-R BS.1770-5 integrated loudness through libebur128 (MIT); the O8 details: 15 ms fade-in, LUFS per excerpt, the section at the 30% start, a time stamp per trial, a pause between A and B; the draw details: the partial Fisher-Yates variant, the list and call order, and a redraw on a code collision, with `mapping_sha256` printed; built on MG-1045's packet and the existing render path (MG-294 FluidSynth, MG-284 oscillator), with no second renderer; MG-1102 is the lock and edit-cost oracle, not the renderer (research ruling section 67 correction). Source: research rulings sections 66 and 67, agents-1210b/b64 runbook section 6, b5 Rev 3 (research/paper). Research accepts a hash-pinned round8 build labelled "exploratory listening; round8 build, not main". Group G10 (Wave 2). Start: after research's T6 verdict. Files: the studio listen commands, mg_evidence listening-check, the loudness wrapper, their tests. Shared files: none. **Acceptance:** draw_codes.py reproduces the key and `mapping_sha256` on planted pairs; BS.1770 integrated loudness is within 0.1 LU of the reference values; the packet uses the single render path (no second renderer); the O8 details are checked by `mg_evidence listening-check`; the feature's spec names the tests for each.

### Phase — Round 8 wave 4, G18 paid safety (X06)

#### MG-1141 — Truncated role answers: no silent offline fallback

**Dependency:** none. **Spec slug:** mg-1141-truncated-role-no-silent-fallback. **Scope:** today src/ai/role.cpp:422 refuses a max_tokens reply and specialist_util.cpp:161-163 falls back to offline silently, so the song still ends rc 0. Scope: a per-role truncated-fallback count and reason in result.json and in the song record; a song-level `all_roles_model_written` flag; the fallback is announced, never silent (CLAUDE.md offline rules); the USD 400 study's qualification refuses songs with a fallback part. Not MG-1128 (plan stage only). Placed before the fullsong study ids (MG-1133, MG-1134). Source: research rulings section 70, crosswalk T02; acceptance file docs/lab/research-review-audit/agents-1210b/b81-mg1141-1142-acceptance.md (research/paper). Group G18 (Wave 4). Start: after research's T6 verdict. Files: src/ai/role.cpp, the specialist fallback path, the result and song-record writers, their tests. Shared files: none. **Acceptance:** planted max_tokens role replies give the right per-role count, reason and `all_roles_model_written` = false, and the fallback is announced; the study qualification refuses a song with a fallback part; a clean run is byte-identical apart from the new fields; the feature's spec names the tests for each.

### Phase — Round 8 wave 4, G20 DAW qualification (F22)

#### MG-1142 — governance.daw_reaper_reports and daw_ableton_reports report not_run without evidence

**Dependency:** none. **Spec slug:** mg-1142-daw-reaper-reports-not-run. **Scope:** today tools/repo_check/checks/daw_reports.cpp:529-535 prints OK and returns 0 when the evidence folder is missing, and the registration (tests/repo_check/batches/r6-280.cmake:24-26) passes on that text. governance.daw_ableton_reports has the same defect (OK while every Live run is pending). Both print NOT RUN and exit 77; cmake/RepoCheckDriver.cmake passes 77 through (today RepoCheckDriver.cmake:32 turns any non-zero exit into FATAL_ERROR, so exit 77 cannot reach CTest until that line is changed); mg_add_repo_check registers SKIP_RETURN_CODE 77; planted tests. Source: crosswalk T24, agreed by research; acceptance file docs/lab/research-review-audit/agents-1210b/b81-mg1141-1142-acceptance.md (research/paper). Group G20 (Wave 4). Start: after research's T6 verdict. Files: tools/repo_check/checks/daw_reports.cpp, tests/repo_check/batches/r6-280.cmake, cmake/RepoCheckDriver.cmake, the mg_add_repo_check function, their tests. Shared files: none. **Acceptance:** for both tests, with the evidence absent (or every Live run pending) the check prints NOT RUN, exits 77 and CTest shows it skipped (never passed); with evidence present it passes or fails as today; planted cases for both; the feature's spec names the tests for each.
