# Quickstart: validating MG-1146

Prerequisites: an agent slot with the Release Ninja build (`agent-ninja-release`), MG-1145's GEN adapter merged in the
group branch. Never run during a quiet window; never point any option at the frozen bin-root.

## Run the feature tests (through the build/test tokens, see CLAUDE.md slot rules)

```text
ctest --preset agent-ninja-release -R "^gen\.(readonly_context|no_hidden_constraint)$" --timeout 900
```

Expected: both pass; the test log shows the transport spy at 0 sends.

## What the tests prove (planted inputs under tests/qt/fixtures/gen1146/)

| Case | Expected | SC |
|---|---|---|
| stale snapshot, other-cell snapshot, hidden-field snapshot | `gen.context_stale`, `gen.context_other_cell`, `gen.context_hidden_state`; 0 sends | SC-001 |
| read-only tool whose handler calls a write handler | `gen.not_read_only` naming both handlers; revision hash equal before and after | SC-002 |
| read tool calling a guard-family metric via a helper, one per listed family | `gen.metric_leak` naming the family; result contains no metric value | SC-003 |
| tool with a constraint absent from planted shared facts; real tool set | first fails `gen.hidden_constraint`; second passes | SC-004 |
| guard list missing / wrong sha256 / unknown family | exit 7 `gen.guard_list_invalid`, no provider built | FR-005 |

## Regression (SC-005)

```text
ctest --preset agent-ninja-release -R "^(governance|docs)\." -j 8
ctest --preset agent-ninja-release -R "toolloop|role_tools|real_validation|fullsong" -j 8 --timeout 900
```

All pass unchanged. Contracts: [contracts/gen-readonly-context.md](contracts/gen-readonly-context.md); entities:
[data-model.md](data-model.md).

## Results (slot-3, feat/g-unblock-1 at main 452e22879c, 2026-12-20)

- T026: configure of `windows-msvc-ninja` printed "Qt-free guard: mg_core link closure (1 items) reaches no Qt and no
  network library"; `governance.qt_free_core` passed (test token, `-j 8`, normal priority).
- Feature tests: `gen.readonly_context` and `gen.no_hidden_constraint` passed, with every other `^gen\.` test
  (census_digests, mock_f16_complete, replay_no_cache, serialized_caps).
- Regression: the `fullsong.` tests, `test_real_validation_*`, `core.role_tools`, `test_mcp_role_tools` and
  `test_composer_role_tools` passed; `fullsong.fsc_qualify_local` reported skipped (local Qwen step, not run by agents).
