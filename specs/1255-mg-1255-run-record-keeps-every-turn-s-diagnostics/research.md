# Research (MG-1255)

## Decision 1: one turn per checked plan answer

- Decision: a turn is one plan answer checked by the strict local check (first, then each repair). Tool-loop calls
  inside one answer (e.g. the model's own `mgl_check` tool) are not turns.
- Rationale: X8's question is "what did the plan the model submitted fail on"; tool calls are already counted in
  `requests`.

## Decision 2: errors only, bounded

- Decision: up to 100 errors per turn (the MGL diagnostic bound) and `diagnostic_count` with the full number; repair
  message still lists 20.
- Alternatives: unbounded (rejected: record size), warnings too (rejected: not what failed).

## Decision 3: format

- Decision: formatted error lines ("line:col: code: message"), the same form as the existing `error` field and the
  repair message, as FR-001 and the Assumptions state.
- Rationale: one representation across the cell record; the code is the first token after the location, so analysis
  can still group by code.
- Alternatives: structured objects (rejected for now: a second representation beside `error`; reversible later).

## Decision 4: compatibility

- Decision: key `turns` written only when non-empty (model-arm cells); reader treats absent as empty.
- Rationale: offline report and golden hashes stay byte-identical; old reports load.
