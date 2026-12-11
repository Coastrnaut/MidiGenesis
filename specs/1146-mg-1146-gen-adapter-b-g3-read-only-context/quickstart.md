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
| guard list missing / wrong sha256 / unknown family | exit 2 `gen.guard_list_invalid`, no provider built | FR-005 |

## Regression (SC-005)

```text
ctest --preset agent-ninja-release -R "^(governance|docs)\." -j 8
ctest --preset agent-ninja-release -R "toolloop|role_tools|real_validation|fullsong" -j 8 --timeout 900
```

All pass unchanged. Contracts: [contracts/gen-readonly-context.md](contracts/gen-readonly-context.md); entities:
[data-model.md](data-model.md).
