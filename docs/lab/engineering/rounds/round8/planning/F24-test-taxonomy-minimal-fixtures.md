# R8F24 planning note: test taxonomy, consolidation and minimal fixtures

Status: static planning only (no MG ids yet, no builds, no test runs). Branch round8/plan-f27-f06, cut from
round8/integ e2e2415c6. Companion of the F27 note (F24 gives F27 the dispositions and safe replacements that let
tests move tiers; F27 owns labels, presets and the build graph).

## 1. Scope (from the plan handle)

R8F24 (phase 3; entry 05, 09, 11, 14, 02; owner/reviewer QA and independent research): move r6/r7 tests by
capability; map stable assertions, expected-value provenance, coverage and mutations; parameterize shared setup
with individual cases; retire obsolete RC1 suites under the hybrid rule; shrink retained packed fixtures to native
hand cases; verify named Git refs, manifests and mutation groups; keep real fault and process boundaries.
Exit: before/after critical assertion/mutation/coverage map, no count target, per-case failures, original refs
reachable, no stale consumer, research approves retirement, no green by removal.

Acceptance references (§6.2 "F24 acceptance references"):
- R8F24-AC01 taxonomy (every critical behavior has a successor; unmapped blocks removal), AC02 parameterization
  (exact per-case failures and counts; one planted case fails), AC03 isolation (crash/recovery stays a separate
  process; cleanup verified), AC04 move (consumers updated, mutant caught, stale resource fails), AC05 coverage
  (branch/mutation, denominator change disclosed), AC06 honesty (failure not silent green; retry is not a pass;
  shared execution with R8F03-AC06).
- R8F25-AC01..06 (folded into F24): historical source reachable by named commit and manifest hash; minimal hand
  case keeps the protected assertion and a planted mutant fails; controlled crash/timeout/not_estimable faults;
  every mutation group retained; cost of packed extraction vs native builder disclosed; prune only approved mapped
  duplicates with a planted stale path caught.

Plan §4.3 sets the order: the every-test audit (OD-R8-10/15) comes first; slowest proven historical-only tests
first; no deletion during relabel; physical retirement only later with provenance, consumer and independent proof.

## 2. Current facts

Layout
- tests/ top level mixes capability folders (core, cli, mcp, workspace, generators, playback, orchestration, qt,
  policy, catalog, mgl, oracles, evaluation) with round folders (r6 with 3,088 tracked non-recorded files, r7 with
  96 files) and process folders (governance, repo_check, ledger_cpp, harness, evidence).
- tests/r6/ holds entry folders e01..e65 next to capability-like folders (budget, critique, faults, faults-v2,
  holdout, holdout_sealed, locks_identity, metamorphic, mgl, mgl_parity, midi_fidelity, ...). tests/r7/ holds
  analysis_outputs, corpus, lab, linux_qt, plan, smf, theory_fixtures, validity_sets.
- tests/CMakeLists.txt:18-70 includes per-area lists in a fixed order; research entries arrive through
  tests/governance/CMakeLists.txt:221 (tests/r6/experiments.cmake, 1,607 lines) and tests/evidence/CMakeLists.txt:263
  (tests/evidence/entries/m3..m8). So the r6 research suite is registered from the governance area file.
- Programs are OBJECT libraries linked into three runners (tests/cmake/MidiGenesisTestRunners.cmake:1-37):
  static counts mg_core_tests 462, mg_qt_tests 34, mg_studio_tests 20.
- 138 Python files remain under tests/ (largest groups: tests/r6/r7 15, tests/r6/runner 12, tests/r6/stats 10,
  runner and orchestrator fixture analyses 8 each).

Names and labels
- Test names use area prefixes (core., cli., research., evidence., governance., docs.) plus round tags
  (r6_, r7_, r7_equiv_). 14 static `r7_equiv_` registrations (loops add more).
- Labels are sparse (static): governance 97, research 95, evidence 39, ledger_cpp 14, generated 5, real 3, docs 2.
  Most core/cli tests have no label.

Fixtures
- 23 packed archives tests/r6/eNN/recorded.tar.gz, 5,577,428 bytes total, made by cmake/pack_recorded.cmake:1-12
  (fixed mtime, sha256 checked against tests/r6/eNN/recorded/manifest.json); configure checks and extracts them
  through tests/r6/r7/recorded_archives.cmake:2-29 and tests/r6/recorded-archives.json. Repack 87f1272dae is done
  (76.4 -> 10.6 MB reported); do not redo it.
- tests/fixtures: 862 tracked files, about 14 MB on disk.
- Shared oracle setup fixture: evidence.r7_oracle_wave7 (tests/evidence/entries/m7/CMakeLists.txt:9-14,
  FIXTURES_SETUP r7_oracle_wave7) exports scripts/experiments from a Git revision; consumers listed in plan §4.3
  (r6_e60/e14/e13/e13_loader_parity/e15/e15_entry_1..4/e26). Removing one consumer does not remove the Git export
  while any retained test still requires it.

Isolation
- governance.temp_leak (tests/governance/temp_leak.cmake:1-25) reruns a representative set in a private TEMP and
  fails on leftovers (history: ~200,000 leftovers). It reruns tests, so it costs a second execution (~271 s reported).
- Journal kill points: four shards, shard 3 RUN_SERIAL (plan §4.3, tests/r6/experiments.cmake:311-341 at
  3190b5597).
- Static property counts across tests/: RUN_SERIAL 136, RESOURCE_LOCK 7, FIXTURES_SETUP 37.

## 3. Proposed design

3.1 Catalog first (AC01). One compact TSV per required preset/platform, keyed by CTest name, built from the F05
census (`ctest --show-only=json-v1`, slot-2) plus columns F24 fills by reading source: subject capability,
assertion ids, expected-value provenance (hand, published, recorded run, product-generated), fixture paths and
sizes, real boundary (process, kill, network guard, file system), mutation group, duplicate/historical reason,
proposed disposition (retain, replace, extended, retire), replacement test and negative proof, trigger, last proof
SHA, reviewer. Same file serves the OD-R8-10/15 audit; no new Markdown per test. Unknown or mixed rows block moves.

3.2 Capability layout (AC04). Target folders by what is tested, not by round: e.g. tests/midi, tests/theory,
tests/generation, tests/workspace, tests/cli, tests/mcp, tests/privacy_nosend, tests/journal_recovery,
tests/oracles, tests/experiment_kit (current entry tests that survive), tests/historical (extended-tier parity
until retirement). Each move is mechanical (git mv + registration path), updates every consumer (CMake, scripts,
manifests, governance path checks), and is proven by a planted stale path that must fail. CTest names stay stable
during moves; a rename is a separate, mapped step so history and CostData stay comparable.

3.3 Parameterization (AC02). Where several registrations run the same program with the same setup and different
inputs, keep one setup and a case table, but keep one CTest registration (or one reported case id) per case so a
single planted failing case shows by name and counts stay exact. Candidates come only from the catalog (e.g. CLI
per-command checks); E15 entry 1..4 stay separate until the catalog proves equal per-command coverage.

3.4 Minimal fixtures (R8F25-AC01..06). For each retained packed entry: list the behaviors its assertions protect;
build a small native hand case per behavior with a hand-derived expected value; plant a mutant that the hand case
catches; keep the archive in Git history (named commit + manifest sha256 recorded in the catalog) and delete the
active copy only after research approves the row and a planted stale path is caught. Report extraction time and
disk before/after from the same preset.

3.5 Isolation (AC03). Replace the temp_leak rerun with first-run isolation: a per-test temp root set by a CTest
fixture or launcher, enumeration before/after, leaks reported even when the test fails, child-process leak check.
Keep real kill/restart and crash tests as separate processes. Plant a leaking test and a leaked child and prove
both fail before retiring the rerun driver.

3.6 Honesty (AC06). No test may pass on retry alone; known-flaky stays a report. A removed registration without a
catalog row fails the membership check (owned by F27).

## 4. File ownership

F24 will touch: test sources, per-area tests/<area>/CMakeLists.txt and *.cmake registration files when moving or
parameterizing, tests/r6/** and tests/r7/** fixtures and manifests, tests/governance/temp_leak.cmake and its
registration, cmake/pack_recorded.cmake, tests/r6/r7/recorded_archives.cmake, the catalog TSV (location agreed with
F05, default under docs/lab/engineering/rounds/round8/ until F43 decides).
F24 will not touch: tests/CMakeLists.txt include order and the tier label block, tests/cmake/MidiGenesisTestRunners
.cmake, presets, workflows, gate.cmake (F27); census scripts and raw census outputs (F05); src/ (other features).
Conflict rule: if a move needs a runner or include-order change, F24 asks F27 in the same batch.

## 5. Predecessors

F05 census (per-registration inventory), F09 capability layout names, F11 SMF contract (MIDI fixtures), F14 safety
(edit/lock tests), F02 reader/provenance (named refs before deletion), X06 for live retirement. F03 governance
classification for governance.* rows; F31 for entry dispositions.

## 6. Independent oracle and test plan

- Every retained or replaced row has a planted mutant from its mutation group that fails the new test (AC01, AC05).
- Per-case planted failure in each parameterized table (AC02).
- Planted leak/crash for isolation (AC03).
- Planted stale path after each move (AC04).
- Coverage: branch coverage on mapped critical code before/after on the same preset (MSVC /fsanitize-coverage or
  Linux gcov/llvm-cov where available; denominator changes disclosed; unavailable tool => recorded "not run").
- Research reviews retirement rows; expected values never come from the product under test.

## 7. Risks

- Moving files breaks hidden consumers (governance path checks, repath registration list, manifests). Mitigation:
  catalog consumer column + planted stale path; never touch tools/ledger/repath.cpp registration paths.
- Parameterization hides cases. Mitigation: per-case ids and counts.
- Fixture shrink loses a behavior. Mitigation: mutation-group check before prune.
- Work overlaps F27 audit. Mitigation: one shared catalog TSV, F24 fills behavior columns, F27 fills tier and
  timing columns.

## 8. Open questions (with recommended default)

1. Catalog location and format: default one TSV per preset/platform beside the census output on the census branch
   path agreed with slot-2.
2. Should CTest names change when files move by capability? Default no during moves; renames as a later mapped step.
3. Coverage tool on Windows: default Linux gcov/llvm-cov for branch coverage of the Qt-free core, Windows only for
   Windows-only code; disclosed as such.
4. Packed archives after shrink: default keep in history only (named commit + sha256), no archive folder, per the
   no-archives owner rule.
