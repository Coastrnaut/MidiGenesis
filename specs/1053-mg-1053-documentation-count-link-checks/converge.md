# Outside converge: MG-1053

- date 2026-12-24
- commit fc642405e1
- batch batch-00
- outcome gaps (16)

Entry point: the repository tool CLI `mg_repo_check docs-count` (subcommand registered by MG_REPO_CHECK at
tools/repo_check/checks/docs_count.cpp:773, listed in tests/governance/repo_structure/repo_check_subcommands.txt:50).
It is repository tooling, not studio/CLI/MCP product, so the tool CLI is taken as its entry point. Tests: the
self-test cases (docs_count.cpp:539-770) run only inside the three repo_check helper shards
(tests/repo_check/CMakeLists.txt:10-15), which are labelled `full` and excluded from the gate's product suite
(tests/gate_scope.cmake:66,70-71). The tests the plan and tasks name, `governance.r8_docs_count_selftest` and
`governance.r8_docs_spec_absence_fixture` (T002, T015; also tests/governance/dispositions.json:3709,3720 and
tests/repo_check/parity/r8-g12.json), are not registered at fc642405e1: tests/repo_check/batches/r8-g12.cmake now only
builds an argument list (mg_docs_count_defs, lines 6-13) and registers nothing, and
tests/governance/repo_structure/docs_spec_absence.cmake has no add_test. Amendment 001 moves AC05 (US5, SC-004) under MG-1099.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 list + classify | `mg_repo_check docs-count` -> MG_REPO_CHECK tools/repo_check/checks/docs_count.cpp:773 -> run() :287: listFiles/walk :345, walk :199, skippedDir :192, excludedPath :217, classify loop :365-381 | docs-count self-test cases only in governance.r6_repo_check_helpers / repo_check_helpers_shard2 / _shard3; full,tier_fast,tier_gate; not in gate (MG_GATE_FULL_GOVERNANCE tests/gate_scope.cmake:66,70-71) (cases skips-holdout-build-out, worktrees-never-read) | COUNTED/EXEMPT/UNKNOWN lines :383-386; checked by cases | yes: not in gate |
| FR-002 document class | `mg_repo_check docs-count` -> MG_REPO_CHECK tools/repo_check/checks/docs_count.cpp:773 -> run() :287: isDocument :158 from :376 | docs-count self-test cases only in governance.r6_repo_check_helpers / repo_check_helpers_shard2 / _shard3; full,tier_fast,tier_gate; not in gate (MG_GATE_FULL_GOVERNANCE tests/gate_scope.cmake:66,70-71) (moved-guide-counted, moved-generated-page-counted) | COUNTED lines; checked | yes: not in gate |
| FR-003 unknown | `mg_repo_check docs-count` -> MG_REPO_CHECK tools/repo_check/checks/docs_count.cpp:773 -> run() :287: looksLikeProse :181 from :378, defect :387 | docs-count self-test cases only in governance.r6_repo_check_helpers / repo_check_helpers_shard2 / _shard3; full,tier_fast,tier_gate; not in gate (MG_GATE_FULL_GOVERNANCE tests/gate_scope.cmake:66,70-71) (disguised-prose-unknown) | "unknown prose file: give it a document extension or a data rule"; checked | yes: not in gate |
| FR-004 rules TSV | `mg_repo_check docs-count` -> MG_REPO_CHECK tools/repo_check/checks/docs_count.cpp:773 -> run() :287: readRules :116, tooBroad :91, ruleMatches :86, call :320 | docs-count self-test cases only in governance.r6_repo_check_helpers / repo_check_helpers_shard2 / _shard3; full,tier_fast,tier_gate; not in gate (MG_GATE_FULL_GOVERNANCE tests/gate_scope.cmake:66,70-71) (data-rule-exempts-exact-path, no-folder-exemption, tool-config-exempt) | "EXEMPT <path> (<kind>: <reason>; rule <pattern>)"; checked | yes: not in gate |
| FR-005 count/limit/list | `mg_repo_check docs-count` -> MG_REPO_CHECK tools/repo_check/checks/docs_count.cpp:773 -> run() :287: maxDocs=39 :288, --max :289, defect :389-391 | docs-count self-test cases only in governance.r6_repo_check_helpers / repo_check_helpers_shard2 / _shard3; full,tier_fast,tier_gate; not in gate (MG_GATE_FULL_GOVERNANCE tests/gate_scope.cmake:66,70-71) (count-39-passes, count-40-fails, no-loophole-*, empty-tree-and-max) | "docs-count: N documents exceed max M"; checked | yes: not in gate |
| FR-006 links offline | `mg_repo_check docs-count` -> MG_REPO_CHECK tools/repo_check/checks/docs_count.cpp:773 -> run() :287: brokenLinks :406, sourceCommit :231, isHex40 :149, EXTERNAL :420 | docs-count self-test cases only in governance.r6_repo_check_helpers / repo_check_helpers_shard2 / _shard3; full,tier_fast,tier_gate; not in gate (MG_GATE_FULL_GOVERNANCE tests/gate_scope.cmake:66,70-71) (missing-anchor, missing-file, bad-commit, unknown-commit, external-not-checked) | "bad commit id", "unknown commit", "EXTERNAL ... (not checked)"; checked | yes: not in gate |
| FR-007 spec absence + citations | `mg_repo_check docs-count` -> MG_REPO_CHECK tools/repo_check/checks/docs_count.cpp:773 -> run() :287: --require-no-specs :424, --citations :426-445 | docs-count self-test cases only in governance.r6_repo_check_helpers / repo_check_helpers_shard2 / _shard3; full,tier_fast,tier_gate; not in gate (MG_GATE_FULL_GOVERNANCE tests/gate_scope.cmake:66,70-71) (active-spec-fails, cited-path-present-fails, malformed-citation-fails); governance.r8_docs_spec_absence_fixture not registered | "active spec present (spec absence required)"; checked | yes: not in gate; AC05 moved to MG-1099 by amendment 001 |
| FR-008 product reads | `mg_repo_check docs-count` -> MG_REPO_CHECK tools/repo_check/checks/docs_count.cpp:773 -> run() :287: --reads/--product-reader :338-343, :448-470 | docs-count self-test cases only in governance.r6_repo_check_helpers / repo_check_helpers_shard2 / _shard3; full,tier_fast,tier_gate; not in gate (MG_GATE_FULL_GOVERNANCE tests/gate_scope.cmake:66,70-71) (product-read-fails, not-traced-fails, reads-without-reader) | "product reader X not traced (no evidence is not \"no reads\")", "... read the document ..."; checked | yes: not in gate |
| FR-009 subcommand, output, exit codes | `mg_repo_check docs-count` -> MG_REPO_CHECK tools/repo_check/checks/docs_count.cpp:773 -> run() :287: summary line :488, --out counted.txt :473-481, exit codes kExit* | docs-count self-test cases only in governance.r6_repo_check_helpers / repo_check_helpers_shard2 / _shard3; full,tier_fast,tier_gate; not in gate (MG_GATE_FULL_GOVERNANCE tests/gate_scope.cmake:66,70-71) (writes-only-output, deterministic); subcommand list governance.r8_repo_check_subcommands Passed | "docs-count: <n> of max <m>"; checked | yes: behaviour cases not in gate |
| FR-010 planted + disposable repo | n/a (test process): self-test :539; docs_spec_absence.cmake exists but unregistered | docs-count self-test cases only in governance.r6_repo_check_helpers / repo_check_helpers_shard2 / _shard3; full,tier_fast,tier_gate; not in gate (MG_GATE_FULL_GOVERNANCE tests/gate_scope.cmake:66,70-71); disposable-repo test not registered | - | yes |
| SC-001 39/40 placements | as FR-005 | docs-count self-test cases only in governance.r6_repo_check_helpers / repo_check_helpers_shard2 / _shard3; full,tier_fast,tier_gate; not in gate (MG_GATE_FULL_GOVERNANCE tests/gate_scope.cmake:66,70-71) | as FR-005 | yes: not in gate |
| SC-002 moved/disguised prose | as FR-002/003/004 | docs-count self-test cases only in governance.r6_repo_check_helpers / repo_check_helpers_shard2 / _shard3; full,tier_fast,tier_gate; not in gate (MG_GATE_FULL_GOVERNANCE tests/gate_scope.cmake:66,70-71) | as FR-003 | yes: not in gate |
| SC-003 broken links, no network | as FR-006 | docs-count self-test cases only in governance.r6_repo_check_helpers / repo_check_helpers_shard2 / _shard3; full,tier_fast,tier_gate; not in gate (MG_GATE_FULL_GOVERNANCE tests/gate_scope.cmake:66,70-71) | as FR-006 | yes: not in gate |
| SC-004 spec absence 5 of 5 | as FR-007 | docs-count self-test cases only in governance.r6_repo_check_helpers / repo_check_helpers_shard2 / _shard3; full,tier_fast,tier_gate; not in gate (MG_GATE_FULL_GOVERNANCE tests/gate_scope.cmake:66,70-71); unreachable-commit case runs nowhere (spec SC-006 says so) | as FR-007 | yes (moved to MG-1099 by amendment 001) |
| SC-005 product read, writes only --out | as FR-008/FR-009 | docs-count self-test cases only in governance.r6_repo_check_helpers / repo_check_helpers_shard2 / _shard3; full,tier_fast,tier_gate; not in gate (MG_GATE_FULL_GOVERNANCE tests/gate_scope.cmake:66,70-71) | as FR-008 | yes: not in gate |
| SC-006 evidence | n/a (doc/process): names the three helper shards | the three shards; full; not in gate | - | yes: named evidence is outside the gate |

## Gaps

1. All docs-count behaviour (FR-001..FR-009, SC-001..SC-005) is proven only by the repo_check helper shards, which are
   labelled `full` and not in the gate's product suite.
2. `governance.r8_docs_count_selftest` and `governance.r8_docs_spec_absence_fixture` (plan, T002, T015,
   dispositions.json, parity r8-g12.json) are not registered at fc642405e1; r8-g12.cmake registers nothing.
3. SC-004 / AC05 is moved to MG-1099 by amendment 001 (not part of this pass); its disposable-repo test runs nowhere.

## Group 9 build, 2026-12-24 (first look by the building agent, branch feat/group-9-build-tests-docs)

Gaps 1 and 2 above: closed in the code. `governance.r8_docs_count_selftest` (`mg_repo_check docs-count --self-test`, 62
planted cases) and `governance.r8_docs_spec_absence_fixture` (tests/governance/repo_structure/docs_spec_absence.cmake)
are registered again in tests/repo_check/batches/r8-g12.cmake and listed in tests/gate_scope.cmake (labels
`tier_fast,tier_gate`). Both passed on 2026-12-24 (1642e1bceb, run with the group's tip). They read only planted roots and
a disposable repository. The live count `governance.r8_docs_count_live` (MG-1126) stays retired since cf1b87619f. Its
table row and the parity record say so (T021).
Gap 3 (SC-004, AC05) stays moved to MG-1099 by amendment 001. The spec-absence fixture runs again, but it is not counted
for this pass.

```
PATH      command: mg_repo_check docs-count --self-test   (and docs-count --require-no-specs --citations FILE in a disposable repository)
INPUT     planted roots: 39 and 40 documents, moved and disguised prose, config files, broken links, product reads
SEES      exit 0 and "docs-count self-test: OK (62 cases)"; the fixture prints "r8_docs_spec_absence: OK commit=<id>"
STORED    nothing outside the build folder
KILL      n/a (nothing paid or stored)
NOT       the 40th document (count-40-fails) and a present spec (exit 1, "active spec present")
TEST      governance.r8_docs_count_selftest, governance.r8_docs_spec_absence_fixture (gate tier), both run the binary
```

Plants: spec-handover/planted-MG-1053-count-off-by-one.patch (the 40th document passes) and
planted-MG-1053-spec-absence-ignored.patch (--require-no-specs does nothing; this one also turns the self-test red); red
logs in spec-handover/MG-1053-plants-run-2026-12-24/.
