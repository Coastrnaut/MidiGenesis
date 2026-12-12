# round8/integ-next: pre-integration merge report

This branch is cut from `origin/round8/integ` at 597bcf918. It puts every converged Round 8 group branch on one
branch, so the later merge of Round 8 into main is fast. Nothing was pushed to `round8/integ` or `main`. Main's ledger,
CLAUDE.md, registration and deviation files, frozen records and gated specs were not edited.

## Branches merged (in order)

| Branch (origin/round8/...) | Tip merged | Merge commit | Conflicts |
|---|---|---|---|
| mg-1000-1004-governance | 8661491eb | f502e724b | none |
| mg-1005-1010-census | 024d6c03f | 84d02ae6b | none |
| mg-1011-1014-buildci | 9ac2cf7d3 | d749db81f | none |
| mg-1015-1017-crosswalk | 074ab6e70 | 00a96868f | none |
| mg-1018-1022-resources | 50f6f2050 | d2ec18ea2 | none |
| mg-1023-1027-errors-helpers | 4a43f9d37 | 25b97ca9b | none |
| mg-1028-1030-split | 16ac4369e | ceebd1f61 | none |
| mg-1031-1032-scanner | 0a1588e3d | 905411508 | repo_check dep_graph/regex_census/test_census: sha256Hex include |
| mg-1033-1035-testlayout | cce3e9476 | 9656d49b1 | none |
| mg-1036-1052-select-release | 935efeaa9 | b8cc4b6e2 | none |
| mg-1037-1041-smf | dcccaded1 | 4e506e357 | repo_check include (same), resources/MANIFEST.json |
| mg-1086-1087-lifecycle | 696b4697b | a4465e755 | pins-manifest |
| mg-1088-1090-daw | 937eea273 | 92c5a0d8a | none |
| mg-1054-1058-findings | 6496c6ec3 | 87a94afe1 | src/analysis/brief_adherence.cpp (moved and split by MG-1029), spec_readers.json |
| mg-1063-1067-rhythm | 1c0102064 | 84b3ccecb | pins-manifest |
| mg-1042-1110-expkit | a37e54f48 | a92450332 | none |
| mg-1047-1050-oracles | e136414c8 | c15823f49 | evidence CMake and commands order, pins-manifest, repo_check include |
| mg-1059-1071-regen | 6cfaa3a67 | ac71a931c | tests/CMakeLists.txt, MANIFEST, adherence whitespace |
| mg-1068-1069-recipes | 6ad53b9ba | 724791c50 | generators/song.h and song.cpp, evidence CMake, kit commands, pins-manifest |
| mg-1062-1093-faults | 73f8685fe | 3b3b2ae87 | evidence CMake and commands, pins-manifest |
| mg-1078-1101-paidroute | f9d2b7633 | 9abd17afc | tests/evidence/CMakeLists.txt |
| mg-1081-1085-realrun | f905f94db | 8ca2bf5c8 | evidence CMake, pins-manifest, tests/repo_check/parity/r8-g19.json |
| mg-1083efh-famd | 70d3b87e2 | 5e508ed71 | none |
| mg-1079b-followups | 37f0f6748 | 7108f919b | tests/evidence/CMakeLists.txt |
| mg-1072-1103-variants | ac1d5e093 | 7b9802e16 | MANIFEST, evidence CMake, commands, kit commands, pins-manifest |
| r8-small-fixes (lead request) | 51eebe628 | d4634ea8e | .gitattributes (the branch's version kept) |

Branches still in progress were not merged: mg-1074-1077-taskpaths, mg-1083bcd-famd, mg-1083j-stats-parity.

## How the conflicts were resolved

- **repo_check sha256Hex**: `#include "midigenesis/core/hash.h"` with `mg::sha256Hex(std::string(...))` was kept,
  which is the resolution the later group branches already use (264ae3a52, c02e5ce60).
- **brief_adherence.cpp**: MG-1029 split this file into `src/analysis/adherence/{brief_parse,adherence_instrument,
  attribute_verdicts}.cpp`. MG-1054's changes were carried into brief_parse.cpp and adherence_instrument.cpp. These are
  the same bytes as the rhythm branch's resolution in c02e5ce60. The old path is deleted.
- **song.h / song.cpp**: ComposeRequest keeps both opt-ins, MG-1063 `coordinatedKickBass` and MG-1068 `roleSpecs`.
  In composeSong, the MG-1068 declared range (`rs.low/high >= 0`) is applied after the MG-1066 `roleLane(rs)` at the
  call site, so `roleLane` and `song_from_source` are unchanged.
- **Registrations** (tests/CMakeLists.txt, tests/evidence/CMakeLists.txt, tools/evidence/CMakeLists.txt,
  tools/evidence/commands.cpp, kit_commands.cpp, spec_readers.json): both sides were unioned. Every source, include and
  command appears exactly once: one MG-1017 `sources.cpp`, plus promote, recipes and controls. A duplicate
  `sources.cpp` listing that came from an earlier clean merge was dropped.
- **tests/repo_check/parity/r8-g19.json**: both groups used batch R8-G19. The record now lists both checks: the
  MG-1082/1083 python-census and the MG-1087 retirement.
- **tests/fixtures/pins-manifest.json**: both sides' rules and paths were unioned, and exact duplicate objects were
  dropped. `governance.r6_pin_manifest` passes.
- **resources/MANIFEST.json**: one row per resource. The `mgl.diagnostics` sha256 was recomputed over the merged file
  (LF bytes, the manifest's rule), giving f76ea206...

## Regenerated files

- `cmake/regen_generated.cmake` (BUILD=OFF, slot Release build) regenerated docs/lab/reference/cli/command-catalog.md,
  docs/lab/engineering/rounds/round6/evidence-release/cli.md and the scripts/experiments/studio.py client api block,
  for the MG-1054 `findings` answer field (401d63432). The other generated files came out unchanged.
- The MG-965 reconciliation record (tests/governance/r8/mg965_reconciliation.tsv) was updated to the values that
  `mg_repo_check python-census` recomputes from the tree: T007/T008 consumers after the MG-1033 test moves, T009 after
  the MG-1029 stats move, and T018 studio.py bytes and sha256 after the regeneration.

## Build

- First build: two link errors.
  - `kit/ops/regen_arms.cpp` (MG-1062) had been lost from mg_evidence_lib in the variants merge resolution. It is
    listed again.
  - MG-1052 `release_checklist.cpp` still called the oracle SHA-256 that MG-1026 removed from mg_repo_check. It now
    uses `mg::sha256Hex`.
- Fixed in 594ed1e39. The Release build (agent-ninja-release) then succeeded.

## Failures fixed (one scoped commit each)

| Test | Fix | Commit |
|---|---|---|
| .gitattributes stale golden path | tests/ai/audit/export.golden.jsonl (kept r8-small-fixes' 97f9fd85b) | b45dbd071, d4634ea8e |
| governance.r8_source_paths | OracleIndependence.cmake, the stats PROTOCOL.md "Not read" paths and the reconciliation row moved to src/analysis/stats; the redaction oracle citation was fixed by r8-small-fixes c19a22cf2 | 8891b280b |
| governance.r8_module_edges | analysis -> arrange (MG-1054, a new arrange<->analysis cycle), shell -> analysis and shell -> midi (MG-1055) recorded with reasons | ff6b7f27e |
| evidence.r8_sources_dispositions | caller rows now cite CLAUDE.md:332; CLAUDE.md itself unchanged | dfa2a1919 |
| governance.r6_studio_cli_reference (label) | generated-staleness label, added to the regen_generated list; generated_staleness_labels now expects 6 | 73d1d24ff |
| r6_studio_cli_reference, r6_cli_reference_complete, r6_studio_client_catalog, r6_studio_catalog_docs | regenerated (see above) | 401d63432 |
| governance.r8_repo_check_subcommands | recorded list gains candidate-checks, docs-count, python-census, release-checklist, retirement, stats-oracle-coverage and test-select | c2d0c78fc |
| governance.r8_test_paths, governance.r8_python_census | reconciliation rows recomputed | 2f498c717, 4fd2eb750 |
| governance.r8_spec_readers | python_census.cpp (MG-1082) and retirement.cpp (MG-1087) declared; both name specs/ only to skip it | 446f3b136 |
| governance.r8_loc_census | `resources/` row (config) for the MG-1018 tree | 077ffbbf9 |
| governance.r8_dispositions | 54 rows for the governance tests the merged groups register: keep by default, mutation group from the planted or self-test sibling, for the owning feature to review | 34085a108 |
| governance.quality_gate(_negative) | already fixed by da5adfc94 (expkit); verified passing | - |
| governance.r6_model_ref_single_source, governance.r6_pin_manifest (MG-1109) | pass after the merges; no change needed | - |

The full governance/docs chunk (442 tests) ran once. All 11 failures from that run were then rerun alone and pass,
except EBR-007 below. None of those failures was a 0xc0000142 start failure.

## Left open

- **governance.r6_evidence_build_record (EBR-007)**. The live check finds build inputs changed after the recorded
  evidence build record (outcome build_input_after_freeze). This is expected for Round 8 work on top of the frozen
  build. Fixing it needs a newer evidence build record after the Round 8 merge (EBR-004 shows that path passes), or a
  spec or owner decision on the live check outside the evidence window. Records are not edited here.
- **New arrange <-> analysis include cycle** (MG-1054 findings read arrange register windows). It is recorded in
  module-edges.tsv so the check passes. Whether to break it, for example by moving roleWindow/isPitchedTrack to a lower
  layer, is for MG-1054's owner to decide.
- **Dispositions rows added here** (34085a108) use the R8F03 default "keep". The owning features should review the
  invariant text and mutation groups.
- **Targeted chunks not run**: evidence, oracle, research, core, cli, mcp, studio and gui (offscreen). The
  evidence/oracle/research chunk was stopped part-way, with no results kept, when the lead paused all builds and tests
  because of 0xc0000142 popups. These chunks run once the lead sends "builds resume", at ctest `-j 4`.

## Since the first draft (2026-12-10)

Merges, each `--no-ff` and committed at once:

| Merged | Tip | Merge commit |
|---|---|---|
| mg-1099-docs-pilot (spec folder) | 54d52008e | 3c9d5de38 |
| six planning branches (plan-branch-audit, f07-f08, f27-f06, g1-census, g2-f02, g3-f19) | - | 31e443e2c .. 5d44e5c5d |
| r8-positions-a6 | e43339a32 | 5efdc057c |
| e32-nonfinite (final) | c268946b9 | b186183ef |
| living backlog file only, from chore/r8-living-backlog | 49a4e4fcc | 5e5324f3b |
| mg-1074-1077-taskpaths | 38c3e5d92 | 4ff4733ce |
| specs-wave5 (MG-1112..1126 spec folders) | d2457b68f | 5d96a8142 |
| origin/round8/integ (steer sections 13, 13.R4, 13.R5) | - | ad9d1fa47, df1b18654 and others |

Ledger allocations on the pending ledger: MG-1111, MG-1112..1126 (MG-1099 split), MG-1127..1134, MG-1135 (reserved for
steer H2, not allocated), MG-1136..1138 (E31, b63), MG-1139 (long-path archive export, moved from 1135, 40736c242),
MG-1140 (listening packet, 490ef6dc3; render path corrected to MG-294/MG-284, 9a00d3847), MG-1141 and MG-1142
(b2b34f8d9; MG-1142 scope names RepoCheckDriver.cmake:32, 9a00d3847). 143 Round 8 records; README 1136 records.
Amendments: 001-no-manual-daw.md (cdfd64b74) and 002-docs-tooling-reconciled.md (621a791f2, named in the MG-1099 and
MG-1100 notes, 1c5827a5c). Historical plan text is not edited.

Fixes after the full run on 5d44e5c5d (stopped at 2144/2309 on the coordinator's word; 165 unrun tests in
`.claude/worktrees/slot1-r8-unrun.txt`):

| Test | Fix |
|---|---|
| core.r6_theory_v2_checkers | f87fdf48f: deferred registration with the Python reference (MG-1050 WIP dropped the oracle args) |
| policy.repo_hygiene | 8d5f6a5c8: /home/ literals split in two core_standalone checks |
| mcp.stdio_legacy, mcp.stdio_modern | ba89437f2: interop tools.catalog.txt regenerated (melody.vary, MG-1071) |
| resources manifest, governance.r8_resources_digests | 426663012 and the pin commit before d28220e57: ia-catalogue 36b37f3f |
| docs.panel_reference, r6_studio_action_audit pair, governance.r6_cli_parity | 0ee91c357: File > Import MIDI mapped like Open, regenerated |

Governance/docs on 0ee91c357: 441/442, only EBR-007. That run shows the spec-folder checks accept the shared
1112..1116 prefixes. Not yet run: the targeted area chunks (ux/shell/qt, evidence/kit/oracle, midi/smf, e32, core
theory, redaction/secret_scan, mcp) and the 165-test serial tail. Both wait for the lead's GO after the E44 quiet
window. build.core_only goes to the gate (B6).
