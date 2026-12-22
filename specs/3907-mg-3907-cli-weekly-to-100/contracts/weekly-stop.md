# Contract: the CLI weekly stop (MG-3907)

Replaces the 79% row of the MG-3588 guard contract and the MG-3656 factory guard; every other row is unchanged.

| Reading (weekly, fresh) | Studio send guard | Factory run |
|---|---|---|
| 0 .. < 100 | passes this rule (other rules decide) | next cell may be sent |
| 100 | refuse `cli.usage.weekly_stop`, session stopped | `stopped`, `cli.usage.weekly_stop`, exit 5 |
| outside 0..100 | `cli.usage.invalid` (unchanged) | reading invalid (unchanged) |

Order of the guard table unchanged: consent.required, cli.api_key_source, cli.flag_forbidden, cli.request_too_large,
cli.proof.budget_unknown, cli.proof.budget_spent, cli.calls.cap, cli.usage.unknown, cli.usage.weekly_stop,
cli.usage.five_hour_pause, allow.

Wording (product-facing):

- Session stop: "Claude Code sends are stopped for this session by the 100% weekly limit (the account has nothing
  left); enter a new reading below 100% to continue".
- Stop: "weekly usage is P (source), at or above the 100% stop; Claude Code sends stop for this session".
- Factory: "weekly usage is at or above the 100% stop; the run stops".
- Settings panel row "Stop at weekly usage:" shows "100% (fixed)"; the send preview says "stop at 100% weekly"; the
  route consent says "stops at 100% of the week"; factory help says "the 100% weekly stop".

Test contract `factory.parallel_processes`: passes on "factory_parallel_processes: OK"; N = 5 runs (and N = 20 when
cheap) of two cells each, all complete, no cross-run output, no network.
