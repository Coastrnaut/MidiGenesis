# Contract: usage limits and other endings of a Claude Code reply (MG-4047)

It replaces, for the Claude Code route, the rows `spend` and `rate_limit` of `specs/3668-mg-3668-factory-concurrency/contracts/classes.md` and
adds run codes to `specs/3656-mg-3656-factory-batch/contracts/factory.md`. Those files are not edited.

## Codes

| Ending | Attempt code | Class | Cell | Run | Exit | Run code | Before |
|---|---|---|---|---|---|---|---|
| session limit | `cli.session_limit` | rate_limit | refused | paused | 4 | `factory.session_limit` | cell failed, next cell started |
| weekly limit | `cli.weekly_limit` | spend | refused | stopped | 5 | `factory.weekly_limit` | cell failed, next cell started |
| spend limit, budget, usage credits | `cli.credit_limit` | spend | refused | stopped | 5 | `factory.credit_limit` | failed; `factory.spend_refusal` for "spend limit reached" and "usage limit" forms |
| one model family | `cli.model_limit` | spend | refused | stopped; an interleave goes on with other models | 5 | `factory.model_limit` | failed; `factory.spend_refusal` for "Fable limit reached" |
| limit of unknown kind | `cli.usage_limit` | spend | refused | stopped | 5 | `factory.spend_refusal` | the same |
| throttle, rejected request (429) | `cli.rate_limited` | rate_limit | refused | paused | 4 | `factory.rate_limited` | throttle: `factory.spend_refusal`; 429: failed |
| login ended or refused | `cli.login` | spend | refused | stopped | 5 | `factory.login` | cell failed, next cell started |
| servers without room | `cli.overload` | rate_limit | refused | paused | 4 | `factory.overload` | cell failed, next cell started |
| unknown error, once | `cli.error_result` | other | failed | goes on | - | - | the same |
| same unknown error in the next cell | `cli.error_result` | other | failed | stopped | 5 | `factory.repeated_error` | cell failed, next cell started |

`factory.session_limit` is also the code of a start or a rerun before the known reset time; then nothing is sent.
A run or an interleave that has a refused cell and no other cell to send ends as `incomplete`, exit 3 (before: `done`, exit 0).

## Kind from a rejected rate-limit event

The event counts only in a reply that ended with Claude Code's own error result.

| `rateLimitType` | Kind |
|---|---|
| `five_hour` | session |
| `seven_day` | weekly |
| `seven_day_opus`, `seven_day_sonnet` | model (`opus`, `sonnet`) |
| `overage` | credit |
| any other, or none | the kind of the words, else unknown |

## Readers of `factory.spend_refusal`

Searched on 2026-12-22 in src, include, tools, scripts and tests of the repository:

- written in `src/ai/factory/factory_run.cpp` only; named in a comment of `include/midigenesis/ai/factory.h`
- read by tests: `tests/core_standalone/factory_run_check.cpp`, `factory_drills_check.cpp`, `arm_envelope_check.cpp`, `tests/cli/factory/test_factory_cli_route.cpp`; all use the old wording or a made-up record and stay right
- `tools/evidence/attempt_ledger.*` and `lane_switch.cpp` use the word `spend_refusal` as a status of the evidence ledger; it is another list and does not change
- no script in the repository reads it. Scripts outside the repository were not searched.

## Interleave

- A model limit of family F skips every open position whose arm's model name contains F.
- The hold until a session reset is taken from all runs of the plan when the interleave starts.
- The last unknown error is passed from one position to the next.
