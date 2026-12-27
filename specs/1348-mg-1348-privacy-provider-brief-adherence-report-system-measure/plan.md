# Implementation Plan: MG-1348 Role-limit worst case and the upper-bound line

**Branch**: `feat/spec-ahead-3` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

On top of MG-1319's dry-run `price` block in `cmdRoleRun` (src/mcp/studio/studio_roles.cpp:214), add `price.worst_case`
from the run's own limits: `maxTurns` (lines 175-180, 2..8) and `req.maxTokens` (line 229; default `kDefaultMaxTokens` = 256,
src/cli/studio/studio_provider.h:27, the 256 of spec User Story 1), with calls = maxTurns + 1
because `opts.finalTurnWithoutTools` is set (line 233; include/midigenesis/ai/toolloop.h:72-76). The cost comes from the
same prices through `ai::estimateCost` on the summed tokens. The fixed `upper_bound` sentence is a named constant. The
text output needs no own renderer: without `--json` the studio prints the result JSON after the "ok" line
(src/cli/studio/studio_core.cpp:587-590), so the line appears there too.

## Technical Context

**Language/Version**: C++20 (mg_studio_cli). **Dependencies**: MG-1319 (price block, prices, admissionFor), ai budget
(`estimateCost`, include/midigenesis/ai/budget.h:51). **Testing**: case `worst_case` in tests/cli/studio/roles/
roles_check.cpp, registered as `backlog.cap_0062.ac01_price_role_call_real_limit_dry_run`; `governance.interface_index`
for the added output properties. **Constraints**: offline, mock only, 0 dispatch. **Scale**: one block.

## Constitution Check

Offline, mock-only, no consent change, no registry rows, Qt-free core untouched: PASS. Post-design: PASS.

## Design

- `kRoleRunUpperBound` constant (studio_roles.cpp) holding the exact sentence of the spec's Clarifications.
- `worst_case = {calls, input_tokens = calls x price.input_tokens, output_tokens = calls x req.maxTokens,
  cost_usd = estimateCost({input, output}, prices, model), upper_bound, covered, dimension}`.
- `covered`: with a session, compare each limited dimension (its `limits` entry set and above 0) by its remaining amount (limits - used, from MG-1319's block)
  with the worst case (requests: calls); false names the first uncovered dimension in the order requests, input,
  output, cost, using the same names as MG-1319's `price.dimension`; `null` without a session. Never changes `price.admission`.
- Row (line 379): add `worst_case` to the `price` output schema; regenerate
  tests/resources/generated/reference/interfaces/interface-index.json.

## Project Structure

```text
src/mcp/studio/studio_roles.cpp
tests/cli/studio/roles/roles_check.cpp, roles.cmake
tests/resources/generated/reference/interfaces/interface-index.json (regenerated)
```

## Complexity Tracking

None.
