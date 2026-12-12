# Round 8 MG-id allocation draft (proposal, static)

Status: proposal only. No id is bound, no ledger is edited and no Spec Kit has run. Ids become real only when the
lead allocates them on `round8/integ` (the branch-local pending ledger) after the four-digit id chore is verified.
Numbering starts at MG-1000. MG-994..999 are never used. R8F38 (optional research network utility) is excluded.

Inputs (all read through `git show <branch>:<path>`):

| Branch | Head | Notes used |
|---|---|---|
| round8/plan-g1-census | cbb542e72 | F01, F05, F06, F20, F40, F40-fault-map, F41 (aliases F42, F45), census CSVs |
| round8/plan-g2-f02 | 08c36dd47 | F02, F09, F10, unique-branches-review |
| round8/plan-g3-f19 | 2892e71fb | F13 (with F21), F14, F15, F16, F17, F18, F19, G3 hooks (POP-01), F33, F34 |
| round8/plan-f07-f08 | 3b3e65b04 | F07, F08, F11 (with F12), F22, F23 |
| round8/plan-branch-audit | 40356951a | F03, F43 (with the F44 checks), kept-branches-audit |
| round8/plan-f27-f06 (this branch) | see commit | F27 (with F26, F28), F24 (with F25), F46 (absorbs F29, F30, F32, F37), F39, F31, F35, F36 |
| round8/refactor | c1c39ea25 | master plan §6 AC titles |
| round8/chore-mg-four-digit | 42cde71a6 | the id chore (owns R8F01-AC02) |

Handle coverage: every master plan handle F01..F46 except F38 has a note or is absorbed by one (F12 in F11, F21 in
F13, F25 in F24, F26/F28 in F27, F29/F30/F32/F37 in F46, F42/F45 in F41, F44 in F43). One gap remains: the
F40-fault-map is temporary planning data that folds into the F40 spec; MG-1092 stands on it as drafted and its rows
still need reviewer confirmation.

## 1. Conventions

- **Start** says when the feature may begin:
  - **PRE**: may start before Sat Dec 12 23:59 EST on round8/* branches. It needs no paid path, measurement host, quiet
    window or RC1 output. Per CLAUDE.md nothing merges into main and no full gate runs before then.
  - **WIN**: starts after Dec 12 23:59 EST. It needs the measurement host, a quiet window or DAW hosts, or it touches
    code the RC1 runs use (mg_evidence defaults, mg_evidence_poll, holdout readers).
  - **X06**: waits for the X06 closeout. This covers the paid path, live runner semantics, retirement of
    freeze/holdout/paper checks, real deletion of specs/, and Python removal.
  - A split value applies per AC.
- **Predecessors** use proposed ids. "chore" means the four-digit id chore verified and merged into round8/integ.
  "(soft)" means implement may start, but the predecessor is needed before pass.
- Cross-slot predecessors use schedule rule 2 (pipelined Spec Kit): specify..tasks may run at once, and implement
  waits until the predecessor reports done.
- **Files** lists what the feature owns. Shared files and their write order are listed in §3 and referenced by key
  (S1..S20).

## 2. Rows (102 proposed ids, MG-1000..MG-1101)

### Wave 1: start right after the chore is verified

Group G1, governance tools (tools/ledger, new repo_check checks):

| Id | Handle, AC | Scope | Predecessors | Files | Shared | Start |
|---|---|---|---|---|---|---|
| MG-1000 | F01-a: R8F01-AC03, AC04 | MG-769 pass record check (original T015-T023 + freeze-env); owner authority matrix before/after X06 | chore | tools/repo_check/checks/freeze_pass.cpp (new), tests/governance/r8/ (creates the folder) | S1 | PRE |
| MG-1001 | F01-b: R8F01-AC01, AC05, AC06 | old ledger roundtrip, concurrent allocation with stale ledger refused, status accounting (original pass, successor, retired). AC02 already belongs to the chore | chore | mg_ledger tests on fixtures (main ledger untouched) | S2 | PRE |
| MG-1002 | F04: R8F04-AC01, AC03, AC05 (AC02, AC04, AC06 runbook text drafted for the lead) | integration review: ref drift, authorized macOS cherry-picks only, unexpected file outside allowed paths; reuses the kept-branches audit | chore | cmake/integration_review.cmake (new), tests/governance/r8/integration_* | S1 | PRE |
| MG-1003 | F02-a: R8F02-AC01, AC02, AC03, AC05 | reachable spec history read API (`spec_record`), citation mapping, squash negative control, shallow clone, missing metadata; spec reader census check | chore, MG-1001; MG-1006 (soft: dynamic read trace before the reader list is declared complete) | tools/ledger/spec_history.* (new), tools/repo_check/checks/spec_readers.cpp (new), tests/ledger_cpp/spec_history/* | S2 | PRE |
| MG-1004 | F03-a: R8F03-AC05, AC06 | disposition table for every governance check (invariant, consumers, mutation group); oracle isolation negative configure; test honesty planted runners | MG-1005 (census baseline), MG-1000 | tests/governance/dispositions.json (new), tools/repo_check dispositions command | S1, S11 | PRE |

Group G2, census and baseline:

| Id | Handle, AC | Scope | Predecessors | Files | Shared | Start |
|---|---|---|---|---|---|---|
| MG-1005 | F05-a: R8F05-AC02, AC05 | `mg_repo_check test-census` from the ctest json-v1 reader (the 2,007-test denominator), restricted paths | chore | tools/repo_check/checks/test_census.cpp, helpers/ctest_json.cpp (new); windows_only_labels.cpp, test_honesty.cpp (reader swap only) | S1 | PRE (core/Linux/macOS lists from CI artifacts or with the lead's configure-only permission) |
| MG-1006 | F05-b: R8F05-AC01, AC03, AC04, AC06 | LOC classification, dynamic docs-read trace, regex census, include/link dependency graph | MG-1005 | loc/regex census checks, census data folder | S1 | PRE (trace on a dev build through the token) |
| MG-1007 | F24-a: R8F24-AC01, AC05, AC06 | capability catalog TSV per preset/platform; coverage denominator; honesty checks | MG-1005 | catalog TSV beside the census output, tests/governance/r8/catalog_* | S1 | PRE |
| MG-1008 | F27-F (F28): R8F28-AC01..AC03 tooling, AC04..AC06 samples | clean/warm, edit-loop, full-gate, sketch, variant/export timing tooling; samples in a quiet window | MG-1005 | cmake/build_timing.cmake, cmake/perf_runner_common.cmake, timing presets (P9) | S4 | PRE (tooling); WIN (samples) |
| MG-1009 | F06-a: R8F06-AC01, AC02, AC03 | repeatable baseline, timing hygiene, coverage denominator; timing summary | MG-1005, MG-1008 | tools/repo_check/checks/timing_summary.cpp (new), tests/governance/r8/baseline_* | S1 | PRE (tooling); WIN (samples) |
| MG-1010 | F06-b: R8F06-AC04, AC05, AC06 | musical baseline (current outputs on dev fixtures, the parity arm for F13..F20), DAW baseline, cost baseline | MG-1009 | baseline data (location per F06 Q1) | none | PRE (AC04 on dev fixtures); WIN (AC05 DAW host and owner session); X06 (AC06) |

Group G3, build and CI:

| Id | Handle, AC | Scope | Predecessors | Files | Shared | Start |
|---|---|---|---|---|---|---|
| MG-1011 | F27-A: R8F27-AC04, AC05 | CI signal: concurrency and cancel policy (81 of the last 100 runs were cancelled), shard queueing, a cancelled compile shard must not turn a run red, macOS runtime, Linux job | chore | .github/workflows/*.yml | S3 | PRE (on the branch; push cadence is the owner's decision) |
| MG-1012 | F27-B: R8F27 repro item (F27 note §5; master plan AC to be added in the amendment window) | byte-equal release-folder manifest ("sha256 size path") from two build folders, checked in CI. /Brepro is already on; the work adds path embedding (/d1trimfile, /PDBALTPATH, -ffile-prefix-map) and timestamps | MG-1011 | cmake/MidiGenesisCompilerFlags.cmake (repro block), cmake/repro_manifest.cmake (new), CI job | S3, S5 | PRE (implementation); WIN (localisation on new dev rebuilds, never out/r6-evidence); X06 (fixed build root, post-X06 study build only) |
| MG-1013 | F27-C: R8F27-AC01, AC02, AC03, AC06 | tools/tests/research-tools option split (MIDIGENESIS_BUILD_RESEARCH_TOOLS), core-only build, oracle warning level, incremental rebuild, FP flags. The paid program split is MG-1081 | MG-1006 (link graph) | root CMakeLists.txt options, tools/CMakeLists.txt, cmake/MidiGenesisCompilerCache.cmake | S5, S6 | PRE |
| MG-1014 | F27-D (F26): R8F26-AC05, AC06 | tiers T0 fast, T1 gate, T2 extended, T3 release (paid is never a test); full gate and extended preset | MG-1007 | tests/tiers.cmake (new), tests/CMakeLists.txt tier block, tests/cmake/MidiGenesisTestRunners.cmake | S4, S7 | PRE |

Group G4, experiment catalog and offline sources (partly research-decided; small builds):

| Id | Handle, AC | Scope | Predecessors | Files | Shared | Start |
|---|---|---|---|---|---|---|
| MG-1015 | F31-A: R8F31-AC01, AC03 | 42-entry crosswalk (defaults: kit-op 6, invariant-only 18, retire 15, research decides 3); call provenance; E41 split with F13 | chore; research disposition | entry catalog rows (data) | S8 | PRE (data only; no entry code changes) |
| MG-1016 | F31-B: R8F31-AC02, AC04, AC05 | invariant-only tests for the 18 entries (step loops, pair fields, by construction) on dev/synthetic/planted inputs | MG-1015 | tests/evidence/entries/m* (new tests only) | S8 | PRE |
| MG-1017 | F36: R8F36-AC01..AC06 | native offline `mg_evidence sources check` (citation, table, claim mapping, active use, privacy, stats); the research-owned retirement of the docs/lab tools is research work, not an MG id | MG-1013 (research-tools build, soft) | new native sources under tools/evidence (or the F09 path), planted-root tests | S9 | PRE (additive; citations.py deleted only after proof, X06) |

### Wave 1b: Spec Kit now, implement after MG-1006 reports done

Group G5, canonical resources:

| Id | Handle, AC | Scope | Predecessors | Files | Shared | Start |
|---|---|---|---|---|---|---|
| MG-1018 | F07-1 (+F07-3): R8F07-AC01, AC03, AC06 | resources/ tree (tokens, icons, IA catalogue), manifest, CMake embed with digest/schema refusal, build_record input rule; prompt ids stay embedded with unknown-id refusal (F07-3 folded in, as the note allows) | MG-1006, MG-1003 | resources/**, cmake embed function | S5 | PRE |
| MG-1019 | F07-2: R8F07-AC02 | MGL diagnostics registry moved to resources/mgl; corpus taxonomy; fresh checks point at resources | MG-1018 | resources/mgl, grammar outputs | S9 | PRE |
| MG-1020 | F07-5: R8F07-AC04 (part), AC05 | git mv the Lua and Ableton host scripts to tools/daw; owner cmake updates; install tree test outside the checkout; docs-absence trace with a planted negative | MG-1018 | tools/daw/** (move), cmake/owner/*_import.cmake (paths) | S10 | PRE |
| MG-1021 | F03-b: R8F03-AC02 | doc-dependent critical checks move to typed data (a structured mutant fails with a field reason; an editorial rename passes) | MG-1004, MG-1018 | tests/governance/**, tools/repo_check/** (replaced checks) | S1, S11 | PRE |
| MG-1022 | F07-4: R8F07-AC04 (part) | explicit research inputs: remove implicit docs defaults (corpus attributes/holdout, stats power, theory fixtures); historical mode handed to F46 | MG-1018 | tools/evidence readers (defaults only), src/analysis/corpus_* defaults | S9 | WIN (readers the RC1 runs use; tests synthetic only; never reads out/r6-holdout) |

Group G6, shared utilities:

| Id | Handle, AC | Scope | Predecessors | Files | Shared | Start |
|---|---|---|---|---|---|---|
| MG-1023 | F08-1: supports R8F08-AC01..AC06 | explicit error convention, exit-code table, no-throw helpers; tools/evidence and repo_check boundary mapping; core/text.h string helpers | MG-1006 | new core error/text headers | S9 | PRE |
| MG-1024 | F08-2: R8F08-AC01, AC05 | JSON precision (uint64/int range refusal, exact int access), raw UTF-8 check, isValidUtf8 into core, one float repr, deterministic ordering | MG-1023 | core JSON helpers | none | PRE |
| MG-1025 | F08-3: R8F08-AC02 | one durable atomic writer with a fault hook, byte/text read, path helpers, one containment check, repo-root finder; callers moved | MG-1023, MG-1018 | src/platform/** I/O, src/core/project.cpp write path, src/midi/smf.cpp I/O | S12 | PRE |
| MG-1026 | F08-4: R8F08-AC03, AC06 | SHA-256 vectors and streaming, sha256HexLf, repo_check copies removed, oracle source unlinked from repo_check, one CRC-32, FNV bases; planted-contamination fixture shared with F33 | MG-1023 | hash helpers, tools/repo_check hash copies | S1, S11 | PRE |
| MG-1027 | F08-5: R8F08-AC04 | `runBounded` in mg_platform; mg_evidence_poll and the product popen users moved to it | MG-1023 | mg_platform process unit, tools/evidence/poll | S9 | WIN (mg_evidence_poll is an RC1 binary) |

### Wave 2: foundation after waves 1/1b

Group G7, layout and bounded parsers:

| Id | Handle, AC | Scope | Predecessors | Files | Shared | Start |
|---|---|---|---|---|---|---|
| MG-1028 | F09-a: R8F09-AC02, AC04 | dead-code proof and removal; round-name renames of repo_check checks (r6_*, round*) | MG-1006, MG-1023..1026 | tools/repo_check/checks/r6_*, round* | S1 | PRE |
| MG-1029 | F09-b: R8F09-AC01, AC03, AC06 | product target split (mg_core link order and self-registering tables tested); mechanical moves of analysis, midi, export, ai; external compatibility | MG-1028, MG-1013, MG-1009 | src/CMakeLists.txt targets, src/{analysis,midi,export,ai}, include/midigenesis/... | S6 | PRE |
| MG-1030 | F09-c: R8F09-AC05 | moves of generators, orchestration, cli, mcp (before F14/F15 edit edit.cpp); beginner walkthrough | MG-1029 | src/{generators,orchestration,cli,mcp} moves | S6, S13, S14 | PRE |
| MG-1031 | F10-a: R8F10-AC02, AC03, AC05 | boundary secret scanner replacing regex redaction (fixes the slow core.redaction_long_input), Unicode, long input | MG-1006 (regex census), MG-1024, MG-1029 | src/ai/privacy.cpp, src/ai/secret_scan.* (new), redaction calls in claude_connect.cpp, audit.cpp, credentials.cpp | S15 | PRE (branch only; merge after X06) |
| MG-1032 | F10-b: R8F10-AC01, AC04, AC06 | simple-id checks without regex, malformed registration, retained-regex list with bounds | MG-1031 | src/orchestration/role.cpp :306-316, src/mcp/resources.cpp id checks, src/analysis/corpus_holdout.cpp line parser, src/mgl/schema.cpp bounds | none | PRE |

Group G8, test layout and selection:

| Id | Handle, AC | Scope | Predecessors | Files | Shared | Start |
|---|---|---|---|---|---|---|
| MG-1033 | F24-b: R8F24-AC04 | capability layout moves of tests (tests/r6, tests/r7 included; see Q1); CTest names unchanged during the moves; gated alone | MG-1007, MG-1004, MG-1029 | tests/** moves | S7, S11 | PRE (merge isolated) |
| MG-1034 | F24-c: R8F24-AC02, AC03 | parameterization; temp isolation (TEMP per test) | MG-1033 | test bodies being parameterized | S7 | PRE |
| MG-1035 | F25: R8F25-AC01..AC06 | minimal C++ fixtures replacing the 23 recorded.tar.gz (5.58 MB); historical source, failure, mutation, cost, prune | MG-1033 | new minimal fixtures; old archives kept in history only | S7 | PRE (AC06 prune of run-of-record archives: X06) |
| MG-1036 | F27-E (F26): R8F26-AC01..AC04 + R8F03-AC03, AC04 | dependency-aware test selection: leaf change, unknown resource, rename/delete, batch; unknown or omitted dependency falls back to the full run, no cached selection | MG-1014, MG-1006, MG-1004 | path-to-label map (new, cmake/), selection script | S4 | PRE |

Group G9, SMF contract and export pack (F11 with F12):

| Id | Handle, AC | Scope | Predecessors | Files | Shared | Start |
|---|---|---|---|---|---|---|
| MG-1037 | F11-1: R8F11-AC01, AC02, AC05 | oracle contract byte fixtures, offsets in oracle errors, reporting pairing mode | MG-1018, MG-1023 | tests/oracles/fileformat/** | none | PRE |
| MG-1038 | F11-2: R8F11-AC03, AC06 | product/oracle overlap compare, vel 0, channel/program/CC/bend; program-change rule | MG-1037 | src/midi/smf.cpp, smf.h (error text, clip helpers), tests/export/smf_contract/ | S12 | PRE |
| MG-1039 | F11-3: R8F11-AC04, R8F12-AC01, AC03 | odd-meter tempo map, common origin, one conductor in the pack | MG-1038, MG-1010 | src/export/production_midi.cpp | S16 | PRE |
| MG-1040 | F11-4: R8F12-AC02 | section clips (stems.json v3 `clips`), crossing-note policy, invalid range refusal | MG-1039 | production_midi.cpp/.h | S16 | PRE |
| MG-1041 | F11-5: R8F12-AC04, AC05 | bundle staging/replace consent, reserved names, traversal, repeat-export byte identity | MG-1040, MG-1025 | src/export/package.cpp :690-823, package.h | S17 | PRE |

Group G10, native experiment kit (F46, absorbs F29, F30, F32, F37):

| Id | Handle, AC | Scope | Predecessors | Files | Shared | Start |
|---|---|---|---|---|---|---|
| MG-1042 | F46 KIT-01: R8F29-AC01, AC04, AC05, AC06 | `mg.kit.definition/1` typed definitions outside docs; schema migration or refusal; redesign mapping | MG-1018, MG-1022, MG-1023, MG-1024, MG-1032 | tools/evidence/kit/ (new), definition schema under resources | S9 | PRE |
| MG-1043 | F46 KIT-02: R8F29-AC02, AC03, R8F30-AC01..AC06 | versioned operation registry; modes (zero transport or refusal under mock); environment mismatch before a call; CLI boundary, serialization parity, cancel, overhead | MG-1042; MG-1078 (soft: live authorization record) | tools/evidence/kit/ops | S9 | PRE (mock transport spy); X06 (live guard and any runner semantics change) |
| MG-1044 | F46 KIT-03: R8F32-AC01..AC06 | attempt lineage, artifact integrity, sanitized view, atomicity, curated collection, replay with no model call; reuses manifest/journal/index.csv | MG-1043, MG-1025 | tools/evidence/kit/records | S9 | PRE (additive; registered-run rules in runner_checks.cpp, freeze.cpp, build_record.cpp unchanged until X06) |
| MG-1045 | F46 KIT-04/05: R8F37-AC03 + verification | independent paired checks (F11 reader, F13/F14 checks, F33 stats), blind listening packet (key outside the listener folder, ties/neither) | MG-1044, MG-1037, MG-1047 | tools/evidence/kit/verify, packet | S9 | PRE |
| MG-1046 | F46 KIT-06: R8F37-AC01, AC02, AC04, AC05 | versioned dev corpus (synthetic public briefs), planted regression, promotion record `mg.kit.promotion/1`, corpus drift as a separate version; consumes F19 lifecycle | MG-1045, MG-1069 | tools/evidence/kit/promote, dev corpus under resources | S9 | PRE |

Group G11, independent oracles:

| Id | Handle, AC | Scope | Predecessors | Files | Shared | Start |
|---|---|---|---|---|---|---|
| MG-1047 | F33-a: R8F33-AC01, AC02, AC03 | independence extensions (planted linking), paired exact, proportions | MG-1026, MG-1015; research oracle-independence criteria | tests/oracles/stats_methods/**, cmake/OracleIndependence.cmake | S18 | PRE |
| MG-1048 | F33-b: R8F33-AC04, AC05, AC06 | adjustments, bootstrap (index export format from F46), parity; r6_stats_parity rebind | MG-1047, MG-1042 | stats oracle goldens, tests/governance/CMakeLists.txt (rebind) | S11, S18 | PRE |
| MG-1049 | F34-a: R8F34-AC01..AC04 | key finder, voice leading, spacing, cadence (hand goldens, native protocol file) | MG-1047 (S18 order), MG-1054 (soft: finding vocabulary) | tests/oracles/theory/** | S18 | PRE |
| MG-1050 | F34-b: R8F34-AC05, AC06 | parity and consumers; E51/E52 native entry call sites | MG-1049, MG-1015 | tests/core/CMakeLists.txt theory block, tools/evidence/entries E51/E52 call sites | S8, S11 | PRE (entry call sites: WIN) |

Group G12, readiness tooling:

| Id | Handle, AC | Scope | Predecessors | Files | Shared | Start |
|---|---|---|---|---|---|---|
| MG-1051 | F41-A: R8F42-AC01, R8F45-AC03, AC05 | typed release checklist, release-readiness rewrite, exact-candidate binding, stale/rerun rules, RR4 authorization rule | MG-1004, MG-1002 | tools/repo_check/checks/release_readiness.cpp, checklist data, tests/governance/r8/release_* | S1 | PRE |
| MG-1052 | F41-B: R8F42-AC02, AC04, AC06 | disposable candidate checks: docs/Python-absent build with a planted read; mutation map and performance rows from F24/F27 | MG-1051, MG-1007, MG-1008 | release checks (same files) | S1 | PRE |
| MG-1053 | F44: R8F44-AC01..AC06 | documentation count (39 passes, 40 fails, no docs-tree/root loophole), moved prose, config exception, links offline, spec absence, native independence | MG-1006 | count/link checker (repo_check) on planted roots | S1 | PRE (the real count applies after F43) |

### Wave 3: product slices (pop first); seam pieces first

MG-1054 (F13-a) and MG-1068 (F19-a) are the wave-3 seams. The other product groups run specify..tasks until those two
report done.

Group G13, actual-note intent and inspector (F13 with F21):

| Id | Handle, AC | Scope | Predecessors | Files | Shared | Start |
|---|---|---|---|---|---|---|
| MG-1054 | F13-a: R8F13-AC01..AC06, R8F21-AC06 | Finding type and location format; actual-event checks (key metadata trap, tempo/meter trap, role/register, form, ambiguous request, intentional chromaticism) | MG-1010, MG-1018, MG-1023, MG-1032, MG-1037 | include/midigenesis/analysis/findings.h, src/analysis/findings.cpp, brief_adherence.cpp, structure_adherence.cpp (F13 single writer), tests/core_standalone/findings_check.cpp | none | PRE |
| MG-1055 | F13-b: R8F21-AC01, AC02, AC03 | inspector: hanging note (hard), intentional silence, register clash (advisory); findings in the inspector; opt-in `--findings` JSON | MG-1054, MG-1038 | src/shell/inspector.cpp (data and findings), src/cli/adherence_cli.cpp, studio_adherence.cpp | S19, S20 | PRE |
| MG-1056 | G3 hooks (POP-01, R8F13-AC03 advisory) | up to three 2-4 bar hooks checked for actual bounds, phrase/rhythm/contour/repetition, strong-beat chord tones; no singability claim | MG-1054, MG-1068 | include/midigenesis/analysis/hook_checks.h, src/analysis/hook_checks.cpp, tests/core_standalone/hook_checks_check.cpp | none | PRE |
| MG-1057 | F13-c: R8F21-AC04 | repair inside protected scope refused, or a scope change asked; original kept | MG-1054, MG-1059 | findings repair path | none | PRE |
| MG-1058 | F13-d: metric relations (§6 of the F13 note) | accent_alignment relation fix; card text; relation declaration check | MG-1054; E41 run done and window closed | metric_relations_data.cpp, metric_registry.cpp, relation_declarations_check.cpp | none | WIN |

Group G14, scoped and contextual regeneration:

| Id | Handle, AC | Scope | Predecessors | Files | Shared | Start |
|---|---|---|---|---|---|---|
| MG-1059 | F14-a: R8F14-AC01, AC02, AC03, AC05 | lock outside scope, crossing note, stale revision refusal, determinism; fixes the edit.cpp:144 hidden replacement through `resolveStoredStrategy` | MG-1010, MG-1030, MG-1038, MG-1054, MG-1068 | src/generators/edit.cpp, edit.h, tests/core_standalone/regen_scope_check.cpp | S13, S14, S19 | PRE |
| MG-1060 | F14-b: R8F14-AC04 (= R8F21-AC05), AC06 | reject and undo restores the exact old revision; imported owned hook locked while bass/drums are generated in scope | MG-1059 | edit.cpp (continuation) | S13 | PRE |
| MG-1061 | F15-a: R8F15-AC01, AC02, AC04 | read-only RegionContext; harmonic join, rhythm join, empty context | MG-1060, MG-1063 (math.h) | include/.../region_context.h, src/generators/region_context.cpp, tests/core_standalone/region_context_check.cpp | S13 | PRE |
| MG-1062 | F15-b: R8F15-AC03, AC05, AC06 | motif continuity, constraint conflict, fair two-arm comparison registered as kit operations | MG-1061, MG-1072 (variant_jobs order), MG-1043 | variant_jobs.cpp context mode, F46 arm registration | S14 | PRE |

Group G15, groove and loop-to-song:

| Id | Handle, AC | Scope | Predecessors | Files | Shared | Start |
|---|---|---|---|---|---|---|
| MG-1063 | F18-a (slice 1): R8F18-AC01, AC02, AC05 | rhythm guide type; swing; kick/bass accent relationship; energy/space; coordinated branch; guided bass as a new operation version | MG-1010, MG-1054, MG-1068 (coordinated flag), MG-1037; MG-1044 (soft, paired DEV-X1 run) | bass_interaction.*, rhythm_guide.* (new), tests/core_standalone/rhythm_guide_check.cpp | S13b | PRE |
| MG-1064 | F18-b (slice 2): R8F18-AC03, AC04 | dynamics curve (locked lead exact), articulation | MG-1063; pop listening (owner session) | rhythm_guide.*, bass_interaction.* | none | PRE (code); WIN (listening) |
| MG-1065 | F18-c (slice 3, after POP-06): R8F18-AC06 | 7/8 2+2+3 through additiveMeter and a non-4/4 drum pattern; no 4/4 fallback | MG-1064 | drum pattern units | S13b | PRE |
| MG-1066 | F17-a: R8F17-AC01, AC03, AC04, AC06 | 8-bar source to song (one composer: role runner + harmony step extracted from song.cpp keeping F18's branch), role dropout, transitions, baseline arm | MG-1063, MG-1054, MG-1068, MG-1044 | include/.../arrange/song_from_source.h, src/arrange/song_from_source.cpp, check test | S13b | PRE |
| MG-1067 | F17-b: R8F17-AC02, AC05 | odd meter (3/4, 7/8 to 4/4 form, pickup policy), long form | MG-1066, MG-1065 | song_from_source.* | S13b | PRE |

Group G16, recipes, motif and audition core:

| Id | Handle, AC | Scope | Predecessors | Files | Shared | Start |
|---|---|---|---|---|---|---|
| MG-1068 | F19-a: R8F19-AC01, AC03 | recipes.h interface (published as a contract first), stable ids, recipe validation (role/range/tempo, invalid pairing refused), `recipes validate` CLI, MCP recipe tools | MG-1010, MG-1018, MG-1023, MG-1030, MG-1032 | include/.../generators/recipes.h, src/generators/recipes.cpp, src/cli/recipes_cli.cpp, src/mcp/recipe_tools.cpp, tests | S20, S17 | PRE |
| MG-1069 | F19-b: R8F19-AC02, AC04, AC05, AC06 | lifecycle: role-specific promotion, evidence grade, retirement with external callers, version change pairs; separate lifecycle table | MG-1068, MG-1044 | recipes.* lifecycle, promotion writes through the kit | none | PRE |
| MG-1070 | F16-a: R8F16-AC01, AC02, AC03 | motif identity: literal hook answer, rhythmic variation, phrase ending; `figureFromNotes` | MG-1059 (API), MG-1054 | motif_develop.* (new), motif_transforms.* (F16 single writer) | none | PRE |
| MG-1071 | F16-b: R8F16-AC04, AC05, AC06 | imported motif, constraint conflict, audition; opt-in MGL fold diagnostic; `relation` field on melody.vary | MG-1070 | src/mgl/directives.cpp, src/mcp/melody_tools.cpp | S20b | PRE |
| MG-1072 | F20-a: R8F20-AC02, AC04, AC03 (core) | distinctness hash and duplicate marking, reject-all with no mutation, aligned switch plan | MG-1059, MG-1068, MG-1010, MG-1071 | variant_jobs.cpp (except nativeVariantGenerator), candidate_store.cpp, ab_audition.*, variant_distinct_check.cpp, audition_align_check.cpp | S14, S20b | PRE |

Group G17, studio tasks:

| Id | Handle, AC | Scope | Predecessors | Files | Shared | Start |
|---|---|---|---|---|---|---|
| MG-1073 | F20-b: R8F20-AC03 (UI), AC05 | panels show duplicates and factual difference; stop/cancel all-notes-off; AI refusal journey | MG-1072; MG-1078 (AC05 no-send boundary) | src/gui/{ab_audition_controller,ab_audition_panel,compare_dock,candidate_decisions_panel,variant_generation_panel}.* | none | PRE (AC05 assertion: X06) |
| MG-1074 | F23-1: R8F23-AC01 (automated) | task-path audit, redundant-step removal, first-song path with audition/export in Compose | MG-1072, MG-1055 | quick_start_wizard.cpp, level_presenter.cpp, studio_shell.cpp | S19 | PRE |
| MG-1075 | F23-2: R8F23-AC02 | develop-idea path: import, lock, accompany, accept/undo scope display, stale-revision message | MG-1074, MG-1060 | studio_shell.cpp, mainwindow.cpp (non-regen parts) | S19 | PRE |
| MG-1076 | F23-3: R8F23-AC03, AC04 | keyboard journeys, focus loss, small window, large font | MG-1075 | src/shell/responsive.*, inspector.cpp UI parts, tests/gui/ | S19 | PRE |
| MG-1077 | F23-4: R8F23-AC05 | recovery messages for invalid brief and export failure (cause and action, project intact, no resend) | MG-1076, MG-1041, MG-1091 | export_assistant_dialog.cpp, mainwindow export actions | S16, S17, S19 | PRE (after F11/F22 text) |

### Wave 4: after the window or X06

Group G18, paid safety (X06):

| Id | Handle, AC | Scope | Predecessors | Files | Shared | Start |
|---|---|---|---|---|---|---|
| MG-1078 | F39-A: R8F39-AC01, AC04 | `mg.auth/1` authorization record, real dry-run (fixes cmdFullSong ignoring dry-run, real_validation :1967), unknown keys refused, consent; transport spy | X06, MG-1024, MG-1043 (staged interface) | tests/tools/real_validation.*, src/ai/consent_policy.cpp, src/qt/consent.cpp, src/qt/transport_counters.cpp | S15, S21 (MG-896) | X06 |
| MG-1079 | F39-B: R8F39-AC02, AC03, AC05 | cumulative share cap vs per-attempt allowance, durable reserve, uncertain requests never resent, deadlines, truncation (album bible 4096 at :3304) | MG-1078 | src/ai/budget.cpp, key_ring.cpp, src/workspace/provider_budget.cpp, provider_pause.cpp, provider_audit.cpp | none | X06 |
| MG-1080 | F39-C: R8F39-AC06 | payload minimisation and leak checks through the F10 scanner | MG-1031, MG-1078 | redaction call sites on the provider path | S15 | X06 (code may be drafted PRE on the branch) |
| MG-1081 | F39-D (with F27-C): paid program split | move real_validation out of mg_qt_tests into mg_real_run; the paid program is never a test | MG-1078, MG-1013 | new mg_real_run target, tests/qt registration | S5, S6 | X06 |
| MG-1101 | F39-E: R8F39-AC02, AC03 (spec item from the RP-031 A+B research finding; appended id so no row is renumbered) | final turn without tools at the tool-loop limit. Today `runToolLoop` (src/ai/toolloop.cpp:66 clamps maxIterations to 1..32; :190 returns `tool.loop_limit`) ends the cell with no final answer. New behaviour: when the limit is hit, send exactly one request with tools withheld. Its worst-case cost (max output tokens at the provider price) is reserved before the request. Its outcome is a valid answer or an invalid outcome with a reason, and it is journaled so a resume never sends it again (never a resend). Tests on a mock provider and transport spy: (1) the limit is hit; (2) exactly one tools-withheld request follows (the spy counts 1, the request has no tool list); (3a) a valid final answer is accepted; (3b) a tool call or malformed reply in the final turn gives an invalid outcome with no further request; (4) a reserve shortfall refuses the final turn before any send; (5) resume after a crash between the final send and its result records uncertain and does not resend. `studio_toolsafety_limits.cpp` scripts never_ends/repeat_call get the new expected sequence | MG-1079 (reserve), MG-1078 (transport spy) | src/ai/toolloop.cpp, include/midigenesis/ai/toolloop.h (an option such as finalTurnWithoutTools, default on only for the post-X06 build), src/mcp/studio/studio_toolsafety_limits.cpp, src/cli/studio_toolsafety_inject.cpp (code mapping), toolloop journal hooks | none (toolloop.cpp has no other Round 8 writer) | X06; backlog only, never on the frozen build |
| MG-1127 | FS-A (13.R2 G8, b9 hand-off): MG-375 fullsong variants | fullsong safe spend path: real mock adapter, no-send dry-run W, --song-cap-usd, key ring, shares, credit gate, strict options, defaults identity (appended id; owner 11:04 EST "Fold into O, ~$30-100 (Recommended)") | MG-1101 | src/cli real_validation fullsong, mock adapter | none | after experiments |
| MG-1128 | 13.R2 G3 (research b6, rulings 35) | plan-stage output limit, one bounded continuation, single stop code, aisong result.json observability (appended id; size M+) | none | aisong plan stage, stop mapping, result writer | none | after experiments |
| MG-1129 | rulings 36 (Newcombe 1998) | method-8 label on paired_risk_difference, new method-10 function in Python and C++, goldens, parity, stats oracle newcombePairedScore and goldens, inheriting callers, README wording (appended id; M; first post-T6 batch) | none | stats.py, experiment_stats_proportion.cpp, test_effects.py, tests/oracles/stats_methods, studio_stats.cpp | none | after experiments |
| MG-1130 | a6 S11-8 (MG-1045 amendment) | product-side scope checks: N_base, N_scope, scope verdicts in the product (appended id) | MG-1045, MG-1049 | tools/evidence/kit/verify | none | PRE |
| MG-1131 | a6 D2 (MG-1083h) | native judge for the workspace fault oracle replacing test_workspace_fault_oracle.py (appended id) | MG-1083 | native judge, census/map rows | none | PRE |
| MG-1132 | a6 R14 (MG-1102 follow-up) | R14 section 2 alignment of the scope-check layer, research goldens first (appended id) | MG-1102 | tests/oracles/lock | none | after R14 goldens |
| MG-1133 | FS-B (b9 hand-off) | fullsong study inputs: brief and seed, form, tool-turn bound, matched prompts (appended id; M-L) | MG-1127, MG-1078, MG-1079 | fullsong input path | none | after MG-1127 |
| MG-1134 | FS-C (b9 hand-off) | fullsong records and resume: checkpoint settings line, result.json aligned with aisong, kept .mid, mock and Qwen qualification (appended id) | MG-1127 | fullsong checkpoint/result writers | none | after MG-1127 |
| MG-1136 | rulings 46 | E31 summary null for an empty arm instead of 0 (appended id; after T6) | none | tools/evidence/entries/e31.cpp | none | after T6 |
| MG-1137 | rulings 49 | studio auto log addresses an album run (appended id; after T6) | none | src/cli/studio_auto.cpp, src/composer/autonomous_album.* | none | after T6 |
| MG-1138 | rulings 49 | new E31 entry version using the album-aware log (appended id; after T6) | MG-1137 | E31 entry version | none | after T6 |
| MG-1135 | steer H2 (proposed) | reserved: in-app adapter vs stdio MCP parity; not allocated until the owner or PM accepts it | - | - | - | - |
| MG-1139 | e057 path length (lead brief) | long-path archive export: verify at cwd 200+ chars on Windows (appended id; first drafted as MG-1135, moved: MG-1135 reserved for steer H2; after T6) | none | src/workspace/archive_container.cpp | none | after T6 |
| MG-1140 | rulings 66/67, b64 runbook 6, b5 Rev 3 | listening packet: studio listen packet/unblind, mg_evidence listening-check, BS.1770-5 via libebur128, O8 details, draw with mapping_sha256 (appended id; after T6) | MG-1045, MG-294, MG-284 | studio listen, mg_evidence, loudness wrapper | none | after T6 |
| MG-1141 | rulings 70, crosswalk T02 | truncated role answers: counted, announced, all_roles_model_written flag, study refuses fallback songs (appended id; after T6) | none | src/ai/role.cpp, specialist fallback, result writers | none | after T6 |
| MG-1142 | crosswalk T24 | governance.daw_reaper_reports and daw_ableton_reports NOT RUN, exit 77, SKIP_RETURN_CODE, RepoCheckDriver passes 77 (appended id; after T6) | none | daw_reports.cpp, r6-280.cmake, RepoCheckDriver.cmake, mg_add_repo_check | none | after T6 |
| MG-1082 | F35-A: R8F35-AC01, AC03 | MG-965 state reconciled (T007..T009 mismatches, PM decision), thin wrappers replaced, Paper v1 path | X06, MG-1081, MG-1015 | scripts/experiments/{run_experiment,studio,evidence,freeze,corpus,smf}.py, tests/governance/r7/thin_wrappers_* | S8 | X06 |

Group G19, Python closure and retirement (X06):

| Id | Handle, AC | Scope | Predecessors | Files | Shared | Start |
|---|---|---|---|---|---|---|
| MG-1083 | F35-B: R8F35-AC02 | family D (138 files) converted: active checks to C++ tests or cmake -P with hand expected values; historical parity to the extended tier and retired with the old side; workspace oracles | MG-1082, MG-1014 | tests/scripts/, tests/r6/{runner,r7,pipeline,process,release}, tests/evidence oracles | S7, S11 | X06 |
| MG-1084 | F35-C: R8F35-AC04, AC05, AC06 | no-Python policy test (only .specify/ and the Ableton path), exceptions, retirement of find_package(Python3) and PYTHONDONTWRITEBYTECODE | MG-1083, MG-1048, MG-1050, MG-1085 | root CMakeLists.txt :104-106, Python-coupled lines in tests/*/CMakeLists.txt | S5, S7 | X06 |
| MG-1085 | F31-C: R8F31-AC06 + the 15 retirements | entry retirements and kit-op migration of the 6 kit-op entries; recovery | MG-1016, MG-1046, MG-1082 | scripts/experiments/eNN/, tools/evidence/entries/, tests/r6/eNN/, frozen.json and evidence_registry.json rows | S8 | X06 |
| MG-1086 | F02-b: R8F02-AC04, AC06 | feature lifecycle; physical deletion of specs/ folders after the reader map | MG-1003, owner amendment (no specs/ on main), Q-R8-1 | tools/ledger (lifecycle), deletions | S2 | X06 (disposable-repo tests PRE) |
| MG-1087 | F03-c: R8F03-AC01 | retire obsolete checks and relabel (one change, gated alone: gate/preset regexes, acceptance strings, TL-009) | MG-1021, MG-1036, MG-1086 | tests/governance/**, tests/repo_check/**, CMakePresets.json filters, tests/ledger_cpp labels, tests/r6/experiments.cmake relabels | S1, S4, S11 | X06 |

Group G20, DAW qualification (F22):

| Id | Handle, AC | Scope | Predecessors | Files | Shared | Start |
|---|---|---|---|---|---|---|
| MG-1088 | F22-1: R8F22-AC01, AC03 (native) | report schema 2 (per-note tuples, per-event controls); exact comparator with planted negatives | MG-1020, MG-1040 | tools/repo_check/checks/daw_reports.cpp, tests/daw/ | S1, S10 | PRE |
| MG-1089 | F22-2: R8F22-AC02 (native) | pack and clip placement check: one origin, clip intervals, single conductor | MG-1088, MG-1041 | tests/daw/ | none | PRE |
| MG-1090 | F22-3: R8F22-AC04 | scripted edit (MIDI_SetNote), host export or owner step, reimport and delta compare | MG-1089 | tools/daw/reaper_import_check.lua, cmake/owner/*.cmake | S10 | WIN (DAW host) |
| MG-1091 | F22-4: R8F22-AC05, AC06 | qualification evidence and support claims; generated guide table; Ableton manual checklist; export version 3 gate; checklist text | MG-1090, MG-1072 | production_midi.cpp :475-518 (checklist text only), tools/daw/ableton/** | S16, S10 | WIN |

Group G21, reliability (F40):

| Id | Handle, AC | Scope | Predecessors | Files | Shared | Start |
|---|---|---|---|---|---|---|
| MG-1092 | F40-A: R8F40-AC01, AC02, AC03 + MAL, PROC | fault map (F40-fault-map rows confirmed by a reviewer), crash save, concurrency, disk full, malformed SMF/MGL/JSON corpus, process cleanup | MG-1025, MG-1034, MG-1059 | tests/reliability/ (new) | none | PRE (separate processes; F08 changes by request) |
| MG-1093 | F40-B: R8F40-AC04 | path, symlink, device names, Unicode cut; shared name rule requested from F08 | MG-1092 | tests/reliability/paths | S12 | PRE |
| MG-1094 | F40-C: R8F40-AC05, AC06 | sanitizers (option and CI jobs by F27 request), platform matrix, dependency/license rerun, beginner walkthrough | MG-1093, MG-1011, MG-1084, MG-1078, MG-1091 | sanitizer suppressions, F40 spec | S3 | X06 |

### Wave 5: qualification and documents

Group G22, qualification and final documents:

| Id | Handle, AC | Scope | Predecessors | Files | Shared | Start |
|---|---|---|---|---|---|---|
| MG-1095 | F23-5: R8F23-AC06, R8F23-AC01/AC02 human parts, R8F12-AC06 | approved "more space" control with note diff (owner approval first), recorded owner task sessions | MG-1077; owner approval | studio_shell.cpp, tests/gui/ | S19 | WIN |
| MG-1096 | F20-c: R8F20-AC01, AC06 | first offline song and latency on the pop slice; human task or "not evaluated"; runs with F41-C | MG-1073, MG-1066, MG-1056 | journey assertions | none | WIN |
| MG-1097 | F41-C: R8F41-AC01..AC06, R8F42-AC05, R8F45-AC04 | preliminary qualification (6A): pop tasks, REAPER v3/Ableton records, starter MIDI rights review | MG-1051, MG-1091, MG-1096 | checklist data, release records | S1 | WIN |
| MG-1098 | F41-D: R8F45-AC01, AC02, AC06, R8F42-AC03 | final readiness (7): drift/lineage reuse, signoffs, owner decision, research protocol handoff | MG-1097, MG-1100, MG-1002 | release_readiness data | S1 | X06 |
| MG-1099 | F43-a: R8F43-AC06 | consolidation: deletions under docs/ and docs/lab/ to fewer than 40 docs (deleted, not archived; registration files only on the owner's go) | MG-1053, MG-1087, MG-1018, MG-1086 | docs deletions | none | X06 |
| MG-1100 | F43-b: R8F43-AC01..AC05 | the 14 final files (first song, composer, reference, engineering, research), written on the qualified candidate | MG-1099, MG-1097 | the 14 final files, test READMEs | none | X06 |

## 3. Shared files: one writer at a time, in this order

| Key | File(s) | Order |
|---|---|---|
| S1 | tools/repo_check/CMakeLists.txt and check registration list; tests/governance/r8/ | MG-1000 creates the folder; later rows append in merge order. Each row owns its own check .cpp |
| S2 | tools/ledger/{validate,commands,premerge,reports,main}.cpp | chore -> MG-1001 -> MG-1003 -> MG-1086 |
| S3 | .github/workflows/*.yml | MG-1011 -> MG-1012 -> MG-1014 (tier jobs) -> MG-1094 (sanitizer jobs, written by F27 on request) |
| S4 | CMakePresets.json (filters, tiers, timing presets) | MG-1008 (timing) -> MG-1014 -> MG-1036 -> MG-1087 |
| S5 | root CMakeLists.txt, cmake/MidiGenesisCompilerFlags.cmake | MG-1012 (repro flags) -> MG-1013 (options) -> MG-1018 (embed function) -> MG-1081 -> MG-1084 |
| S6 | src/CMakeLists.txt targets | MG-1013 (tools/tests options) -> MG-1029/1030 (product split) -> MG-1081 |
| S7 | tests/CMakeLists.txt, tests/cmake/MidiGenesisTestRunners.cmake, tests/** layout | MG-1014 -> MG-1033 -> MG-1034 -> MG-1035 -> MG-1083 -> MG-1084 |
| S8 | entry catalog, tools/evidence/entries, scripts/experiments/eNN, frozen.json/evidence_registry.json rows | MG-1015 -> MG-1016 -> MG-1050 (E51/E52 call sites) -> MG-1082 -> MG-1085 |
| S9 | tools/evidence/** (non-entry) | MG-1023 -> MG-1027 (poll) -> MG-1022 (defaults) -> MG-1019 -> MG-1017 -> MG-1042..1046 (kit, in order) |
| S10 | tools/daw/**, cmake/owner/*_import.cmake | MG-1020 (move) -> MG-1088 -> MG-1090 -> MG-1091 |
| S11 | tests/governance/CMakeLists.txt | MG-1004 -> MG-1021 -> MG-1026 -> MG-1048 -> MG-1050 -> MG-1033 -> MG-1083 -> MG-1087 |
| S12 | src/midi/smf.cpp, src/platform/** I/O, src/core/project.cpp | MG-1025 (I/O) -> MG-1038 (error text, clip helpers) -> MG-1093 (name rule by request) |
| S13 | src/generators/edit.cpp, edit.h | MG-1030 (move) -> MG-1059 -> MG-1060 -> MG-1061. F16 does not edit it |
| S13b | src/generators/song.cpp, song.h, rhythm_arrangement.cpp, include/.../generators/math.h | MG-1063 -> MG-1065 -> MG-1066 -> MG-1067; math.h: MG-1063 -> MG-1061 |
| S14 | src/orchestration/variant_jobs.cpp | MG-1030 (move) -> MG-1059 (nativeVariantGenerator) -> MG-1072 -> MG-1062 |
| S15 | src/ai/privacy.cpp and redaction call sites | MG-1031 -> MG-1080 |
| S16 | src/export/production_midi.cpp | MG-1039 -> MG-1040 -> MG-1091 (:475-518 text) -> MG-1077 (dialog only, no edit here) |
| S17 | src/export/package.cpp | MG-1041 -> MG-1068 (recipe field in the manifest) -> MG-1077 consumes |
| S18 | cmake/OracleIndependence.cmake, tests/oracles/OracleIndependenceTest.cmake | MG-1047 -> MG-1048 -> MG-1049 |
| S19 | src/gui/mainwindow.cpp, src/shell/inspector.cpp/.h | MG-1059 (regenerateSelection only) -> MG-1055 (findings data) -> MG-1074 -> MG-1075 -> MG-1076 -> MG-1077 -> MG-1095 |
| S20 | src/cli/main.cpp option table and dispatch | MG-1030 (move) -> MG-1055 (--findings) -> MG-1068 (recipes) |
| S20b | src/mcp/melody_tools.cpp | MG-1071 -> MG-1072 |
| S21 | src/qt/consent.cpp, src/cli/studio_provider.cpp | MG-896 (if finished as MG-896 after X06, Q3) -> MG-1078 |

## 4. Build-slot groups and waves

Each group is one branch (`feat/mg-AAAA-BBBB-<area>`) with files disjoint from the other groups in the same wave.

| Wave | Group | Ids | Count | Start condition |
|---|---|---|---|---|
| 1 | G1 governance tools | MG-1000..1004 | 5 | chore verified on round8/integ |
| 1 | G2 census and baseline | MG-1005..1010 | 6 | chore verified (samples WIN) |
| 1 | G3 build and CI | MG-1011..1014 | 4 | chore verified |
| 1 | G4 experiment catalog and offline sources | MG-1015..1017 | 3 | chore verified; research dispositions for MG-1015 |
| 1b | G5 canonical resources | MG-1018..1022 | 5 | Spec Kit now; implement after MG-1006 |
| 1b | G6 shared utilities | MG-1023..1027 | 5 | Spec Kit now; implement after MG-1006 (MG-1025 after MG-1018) |
| 2 | G7 layout and parsers | MG-1028..1032 | 5 | after G6; MG-1029 after MG-1013 |
| 2 | G8 test layout and selection | MG-1033..1036 | 4 | after MG-1007, MG-1014, MG-1029 |
| 2 | G9 SMF contract and export pack | MG-1037..1041 | 5 | after MG-1018, MG-1023 |
| 2 | G10 native kit | MG-1042..1046 | 5 | after G5, G6, MG-1032 |
| 2 | G11 independent oracles | MG-1047..1050 | 4 | after MG-1026; research oracle-independence criteria |
| 2 | G12 readiness tooling | MG-1051..1053 | 3 | after MG-1004 |
| 3 | G13 intent and inspector | MG-1054..1058 | 5 | after G7, MG-1037, MG-1010 |
| 3 | G14 regeneration | MG-1059..1062 | 4 | after MG-1054, MG-1068 |
| 3 | G15 groove and song | MG-1063..1067 | 5 | after MG-1054, MG-1068 |
| 3 | G16 recipes, motif, audition core | MG-1068..1072 | 5 | after G7 |
| 3 | G17 studio tasks | MG-1073..1077 | 5 | after MG-1072, MG-1055 |
| 4 | G18 paid safety | MG-1078..1082, MG-1101 | 6 | X06 |
| 4 | G19 Python closure and retirement | MG-1083..1087 | 5 | X06 |
| 4 | G20 DAW qualification | MG-1088..1091 | 4 | MG-1088/1089 PRE after G9; MG-1090/1091 WIN |
| 4 | G21 reliability | MG-1092..1094 | 3 | after MG-1025, MG-1034, MG-1059; MG-1094 X06 |
| 5 | G22 qualification and documents | MG-1095..1100 | 6 | WIN/X06, after the product slices |

**First wave right after the chore is verified:** G1, G2, G3 and G4 start implementing. G5 and G6 start Spec Kit
(specify..tasks) in the same hour and implement once MG-1006 reports done. That is six slots: four build-heavy
plus two whose first hours are Spec Kit only, inside the 6-8 agent direction. Stagger starts by 20-30 min (slot rule
B). The token pools and gate.lock still cap concurrent builds.

Group sizes: G2 has 6 rows. Split it so MG-1010 joins G1, or accept 6, since MG-1010's AC05/AC06 parts wait anyway.
G3 (4), G4 (3), G12 (3) and G21 (3) are small on purpose; each is a disjoint subsystem with a short build.

Paid window: no group merges into main before Dec 12 23:59 EST and none runs a full gate (CLAUDE.md freeze
transition). Wave-1 work lands on round8/* branches and is gated in the first batch gate after the window.

## 5. Not allocated here

- R8F01-AC02 (id boundary): done by the chore (governance.r8_mgid_unit, governance.r8_ledger_four_digit).
- R8F38: excluded by the brief.
- F22 group 5 "Safe Open in REAPER": deferred until the owner approves; no id.
- F36 research-owned retirement of the docs/lab tools: research commits, not an MG id.
- MG-896 consent store (unique-branches-review §1): the default is to finish it as MG-896 after X06 with the review
  fixes, before MG-1078 (S21). Re-scoping it into F39 is the owner's choice (Q3).
- F40-fault-map: planning data that folds into the MG-1092 spec. Not a separate id.

## 6. Open questions (recommended default)

1. **tests/r6 and tests/r7 renames**: the F09 note claims them, and so does F24 layout. Default: F24 (MG-1033) owns
   every tests/ move and F09 owns src/ and include/ only, so tests have one writer.
2. **F07-3 prompts** is folded into MG-1018, as the F07 note allows. Default: keep it folded (one id fewer).
3. **MG-896**: finish as MG-896 after X06 (default), or re-scope into F39 (owner).
4. **Row count**: 102 ids, about 2.7 ACs each, in 22 groups. If the PM wants about 50-55 ids, merge the pairs inside
   each group that share files: F01-a/b, F05-a/b, F07-1/2, F08-2/4, F10-a/b, F11-1/2, F11-4/5, F13-c/d, F14-a/b,
   F15-a/b, F16-a/b, F18-b/c, F17-a/b, F19-a/b, F23-3/4, F33-a/b, F34-a/b, F39-B/C, F41-A/B, F43-a/b. Default: keep
   102; smaller ids gate and record more cleanly.
5. **F27-B repro AC**: the master plan has no AC id for the byte-equal release-folder manifest. Default: add it as a
   new R8F27 AC in the next amendment window and name the feature by that AC id. Do not use a pre-assigned MG number.
6. **MG-1010 split start**: AC04 now on dev fixtures, AC05 after the window, AC06 after X06. Default: one id with a
   staged spec, recorded pass only when all three are met. The alternative is three ids.
7. **Wave-3 seams**: MG-1068 (F19-a) has hard predecessors in G7 (CLI layout, bounded JSON). Default: publish
   `recipes.h` as a frozen contract in MG-1068's plan step so G14/G15 can pipeline specify..tasks against it.
8. **Tool-loop final turn (MG-1101)**: the tool loop lives in src/ai/toolloop.cpp, which no other note claims. F39 is
   the nearest owner (paid-call safety: reserve first, never a resend). G18 becomes 6 rows. If the PM wants it with
   G18 at 5, merge MG-1101 into MG-1079 (same reserve code). Default: keep it as its own id.
