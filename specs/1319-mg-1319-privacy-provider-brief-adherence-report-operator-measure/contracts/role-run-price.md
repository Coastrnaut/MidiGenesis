# Contract: studio role run price (adds to specs/688-mg-688-role-task-and-proposal-commands/contracts/studio-roles.md)
`studio role run ROLE --task T --provider mock:S [--session S] [--prices JSON] --dry-run --json` -> outcome `would_run`,
provider_calls 0, plus `price` (data-model.md). Without --dry-run, a charged run adds `first_reservation`.
Equality rule: price.{input_tokens, output_tokens, cost_usd} == first_reservation.{...} for the same role, task,
provider, session and prices. Exit codes unchanged (0, 7, 9, 10); 2 for
`--prices` that are malformed or name no complete price for the requested model (`studio.usage.prices`).
