# Protocol: independent study qualification Q11 `mg_oracle_q11` (MG-1141)

Author: slot-6 agent session (MG-1128/MG-1141 group); wrote the product's role outcome fields in the same
branch, so the oracle is kept independent by construction rather than by authorship (disclosed here).
Date: 2026-12-12
Sources read: `specs/1141-mg-1141-truncated-role-no-silent-fallback/spec.md` FR-008 and its contract
`contracts/aisong-role-outcomes.md` (field names only); research acceptance b81 section 2 (Q11 "All parts
model-written") as quoted in the spec; `tests/oracles/metric_family/json.h` (the oracle family's JSON reader).
Not read for expected values: the product's run-record writer and role code; no product output set an expectation.

## Independence statement

`mg_oracle_q11` is built from `main.cpp` here and `tests/oracles/metric_family/json.cpp` only. It links no product
library, has no product include directory and includes no product header; `governance.oracle_independence` checks the
target in the real oracle list.

## Rule

Pass only when the run record has `generation.all_roles_model_written` true, `generation.roles_fallback` 0 and every
`generation.role_outcomes[]` entry with `fallback` false and `source` `model`; and the wire log agrees: every `result`
line names a `role`, each role's last result is `ok` with a `stop_reason` outside {`max_tokens`, `length`,
`model_context_window_exceeded`, `refusal`}, and every role with `calls` above 0 has a wire result. A truncated answer
followed by an accepted answer of the same role passes (process field, not a qualification failure). Anything
missing, of the wrong type or unreadable fails (fail closed). Exit 0 pass, 1 fail, 2 usage.

MG-3475 (rule 2): a record with `generation.model_written_rule` 2 also carries `generation.roles_offline_by_design`, a
list of role names; an outcome of a listed role with `source` `offline`, `calls` 0 and `fallback` false is left out of
"every outcome from a model". The list is read from the record, never from product code. A record without the field
keeps the rule above; any other value fails.

## Planted cells

`cases/<name>/result.json` and `wire.jsonl`, hand-specified expectations in `cases/expected.txt`: one clean pass, one
recovered truncation pass, and failures for a truncated role, a budget skip, a flag/wire disagreement, a result line
without a role, a missing flag, an unreadable wire log, a consulted role without a wire result, a mock outcome, a
non-zero fallback count and a failed last result. MG-3475 adds a rule-2 pass with an offline revision specialist,
rule-2 failures for an unlisted offline role, a listed role with calls, a missing list and an unknown rule, and a
rule-1 record with an offline revision specialist (still a failure).
