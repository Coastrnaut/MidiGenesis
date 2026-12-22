# Research: MG-3842

## R1 Restore by reverting the revert
- Decision: `git revert --no-commit c28088b659`; keep both sides in tests/evidence/CMakeLists.txt; in run.cpp keep the
  current context lines (`cacheDir`, `studio`, `transport`) and add `ctx.prepared`.
- Rationale: the reverted code is the MG-1109 slices as written; the history shows where they came from.
- Alternatives: re-writing from the spec (slower, loses the reviewed text).

## R2 Simple operation ids
- Decision: `scoped_s`, `scoped_s_nolock`, `scoped_w`; fixtures and the driver use the same ids.
- Rationale: MG-1042 FR-003 allows only a-z, 0-9, `-`, `_`, `.`; capitals broke `kit plan` (c28088b659 message).

## R3 Pre-send check at dispatch
- Decision: apply.cpp reads the stored bytes, rebuilds the `ScopedRequest` view and calls `checkScopedBeforeSend` with
  the arm's pinned digest (pins members `t_s_sha256`, `t_w_sha256`) and the stored S; a refusal is the attempt's
  terminal line with the check's code, before `Transport::send`.
- Rationale: Clarification Q1/Q2; the check is pure and already tested (MG-1109 T025).

## R4 Planted out-of-scope operations
- Decision: the `refusal` and `safety` modes plant a changed byte, an instruction change, a wrong template pin and a
  lock-changing reply; each asserts the code and spy `sent` 0.
