# Converge (first look, the builder's own): MG-4574

Date 2026-12-24. Commit: feat/t1-parts-b 755f93ebdc (built and run in slot-4; the fake Claude Code program only). Outcome: every FR and SC has
code and a passing test; planted faults C:/GIT/MidiGenesis-tmp/spec-handover/planted-4574-*.patch turn their test red
(spec-handover/4574-plants-run-2026-12-24/).

| Item | Entry point | Test (exact ctest name) | State |
|---|---|---|---|
| FR-001 | src/ai/factory/factory_run.cpp:380 (`plannedCliArgs`, the same `buildCliArgs` as the send), :416 | `cli.factory_plan_argv` | passes; red with planted-4574-not-pinned |
| FR-002 | factory_run.cpp:416-425 (row `argv_sha256`, cell 1 `argv`), src/cli/factory_batch_cli.cpp (plan output) | `cli.factory_plan_argv` (2 of 2 cells, cell 1's line between the rules; effort medium gives another plan hash) | passes; red with not-pinned |
| FR-003 | src/qt/factory_cli_route.cpp:53-60 (`beforeStart` compares), factory_run.cpp:1284-1286 (pin per cell), :302 and :1680 (pause) | `cli.factory_argv_mismatch` (exit 4, both hashes, no stream.jsonl), `core.factory_run` | passes; red with planted-4574-no-send-check |
| FR-004 | factory_run.cpp:459, :888 (`factory.plan_without_argv`, exit 4) | `cli.factory_argv_mismatch` (old-plan case) | passes |
| FR-005 | factory_run.cpp:1943 (label `flags`) | `cli.factory_argv_mismatch` (unchanged run: record hash = planned hash = flags) | passes |
| FR-006 | the prompt text is untouched; mock rows pin no command line (the plan prints `argv_sha256 -`) | `core.factory_run` (a mock row has no argv_sha256), `cli.factory_cli_route`, `cli.factory_ask`, `cli.factory_compound_tempo` (mock plan hashes of before) | passes; see the note |
| FR-007 | docs/cli/README.md, "Song factory (MG-3656)" | `docs.factory_plan_argv_text` | passes |
| SC-001 / SC-002 / SC-003 | as FR-002 / FR-003 / FR-005 | `cli.factory_plan_argv` / `cli.factory_argv_mismatch` / `cli.factory_argv_mismatch` | pass |

User path (B13.6), as built:
```
PATH      midigenesis_ws factory plan, factory consent, factory run --auto-usage --jobs 1 --fake-claude --fake-extra-arg X
INPUT     3 cells; after consent one extra argument (test-only, fake program only)
SEES      exit 4; "cell 1: the command line differs from the approved plan (planned A, now B); read the plan and approve it again with `factory consent --run DIR --plan-sha256 SHA`; nothing was sent"
STORED    no stream.jsonl for cell 1 (the program never started); budget not spent
KILL      run again with the same change: cell 2 is refused the same way; the refused cell waits for a rerun
NOT       without the extra argument: cell 3 sent once; record argv_sha256 = planned
TEST      cli.factory_plan_argv, cli.factory_argv_mismatch
```
Note: the first build pinned `argv_sha256: "-"` in mock rows, which changed every mock plan hash and broke the frozen mock hashes of
`cli.factory_ask` and `cli.factory_compound_tempo` (approvals of before would no longer count). Fixed in 99d2b4d34a: a mock row pins
nothing, so mock plans and their hashes are as before (FR-006); the plan output still prints `argv_sha256 -`. A cli arm whose command
line cannot be made (an unknown model) is planned with `argv_sha256 ""` and `argv_error`, and the route refuses its send as before
(7ebb54254c). The test seam is the fake program's `--fake-extra-arg`, refused for real runs.

Amendment-style note (lead decision under decision 449, after the product run; the spec folder is not gated, FR text unchanged):
the plan hash is versioned so pools recorded before keep their plan hash and their approval (decision 201; MG-4204 AC-4,
`cli.factory_compound_tempo`, recorded hashes unchanged). A pool naming `plan_version` 2 (`factory import` writes it, cell lists may
name it) gives a plan with `plan_version` 2, whose hash covers every row's argv_sha256 (FR-002 "the plan hash MUST cover it" holds for
these plans). A pool without a version gives a plan that still pins argv_sha256 per cell but hashes as before MG-4574; its command
line is checked at each send (FR-004, `factory.argv_mismatch`). A planned folder keeps its version. Not versioned yet: `factory
interleave`, the Run page and the Ask view plan new folders at version 1 (pinned and checked at the send, not hashed). Code:
factory_run.cpp planSha256 and planRun, factory_cells.cpp poolPlanVersion, factory_spec.cpp parsePool, factory_brief.cpp poolToJson,
factory_batch_cli.cpp. Test: `core.factory_run` (old hash exactly as before, version-2 hash covers argv, a folder keeps its version,
another version refused). Plant: planted-4574-version-dropped.patch (every plan hashes its command lines).

Every path (lead, decision 449, second note): `factory interleave` (factory_interleave.cpp, the loader in factory_batch_cli.cpp),
the Run page (factory_run_page.cpp) and the batch CLI plan a new folder with the pool's plan_version; the Ask view plans its own new
pool as version 2 (factory_ask_plan.cpp, factory_ask_view.cpp). A pool file without plan_version (a pool from before) still plans
as version 1 on every path, because MG-4204 AC-4 and its recorded hashes (`cli.factory_compound_tempo`, fresh folders over an old
pool) must hold; `factory import` writes plan_version 2 into every new pool. Tests: `cli.factory_plan_versions` (factory plan and
factory interleave), `test_factory_panel` runPagePlanVersions, `test_factory_ask` planPilotRelease. The version-dropped plant turns
plan_versions, compound_tempo, test_factory_panel and core.factory_run red; test_factory_ask stays green (an Ask plan is version 2
either way): 4574-plants-run-2026-12-24/planted-4574-version-dropped-paths.log.
