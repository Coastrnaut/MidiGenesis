# Small cost-effective experiments: slate v1 (for the PM to put to the owner)

Status: proposal, 2026-12-11. Owner (relayed verbatim by the PM, ~17:10 EST): "have engineering add this to the ledger, and have research priotoritze executing small cost exefftive experiments with the claude code cli also with the claude api. the claude api funding resets on jan 1". Nothing in this slate sends to the API until the owner confirms a cap. CLI items run under cli-backend-amendment-v2.md and the PM's GO.

## Remaining API cap (sources in the lead's s163 per-key table and DEV:316-333)

- **Usable now: about $0.**
  - Keys 1-3 were refused by the provider (no balance).
  - Key 4 has 1.31 of P1 room and key 5 has 0.12 of ring room, both under the $2 send floor.
- The share figures that look unspent (research 131.67, the optimised lanes 171.37, the reserve 76.47, engineering 179.86 against 400) are booking limits, not money. The keys behind them are empty.
- The keys expire at the provider on 2026-12-13. So the API items below need the Jan 1 funding and new keys. No Jan 1 reset is recorded in any repository source yet. It is the owner's statement of today.

**Per-cell cost basis, billed means from the closeouts:**
- Single-turn plan cells: 0.07-0.10 (RR-2 0.092, RR-4 0.069, RR-6B 0.096).
- Tool-loop cells: 0.23-0.57 (RR-1 0.227, T1b 0.38-0.41, RR-3 0.569).
- Worst cases: about 0.75 per cell.

## Ranked by value per cost

| Rank | Id | Backend | Question | Cells | Expected cost | Cap asked |
|---|---|---|---|---|---|---|
| 1 | C1 | CLI | Parity check: the same 6 cells on both backends (3 dev fixtures, 3 already-recorded API cells rerun on the CLI only) | 6 | weekly usage only | +5 pts / 85% stop |
| 2 | C2 | CLI | Run-to-run spread with no seed control: 3 briefs x 3 repeats (decides whether CLI cells can ever be pooled) | 9 | weekly usage only | same |
| 3 | A3 | API | Budget in the prompt, which settles owner decision 1 of the inventory (R-IDEA-41655 vs 42711): 24 frozen briefs x 2 arms (told / not told), single-turn plan | 48 | ~4.80 | 8 |
| 4 | C3 | CLI | The same budget question on the CLI, 12 briefs x 2 arms (cross-check of A3 at no API cost) | 24 | weekly usage only | same |
| 5 | A1 | API | Plan repair: one repair turn vs a validator tool loop (R-IDEA-44257), 24 briefs x 2 arms | 48 | ~13 (0.10 + 0.40 per pair) | 25 |
| 6 | C4 | CLI | Finished-song rate and turns on all 24 frozen briefs via MCP (the CLI baseline beside the API lines) | 24 | weekly usage only | same |
| 7 | A5 | API | Finish RR-6B (18 of 60 cells left when the key-5 cap stopped it) | 18 | ~1.75 | 3 |
| 8 | A2 | API | Tools-withheld final turn at the loop limit on the bench tools arm (b:MG-1101; needs that wiring first) | 30 | ~12 | 20 |

**Totals:**
- API: about 31.5 expected, 56 asked as the cap (worst case at 0.75 per tool cell stays under it).
- CLI: 63 cells, weekly plan usage only; it stops at +5 points or 85% and no key budget is used.

**Zero-cost offline items, run by research without asking** (offline binaries, no provider):
- O1: seed-insensitive engines. The same request with different seeds gives the same notes (R-IDEA-44213).
- O2: lab cycles scoring identical candidates repeatedly (R-IDEA-43600-series).
- O3: single-role tracks judged against whole-arrangement bands (dd-s36/s38/s43).
- O4: plan-limit failures clustered by brief style, a re-analysis of existing logs (R-IDEA-44256).

## Rules carried from earlier rulings

- Each API item is exploratory and follows the per-lane key rule.
  - Stop at the first spend refusal. The refused cell reruns only as the same cell.
  - A 429 never switches keys.
- No item touches H1 (which waits), frozen entries or the holdout.
- CLI items:
  - The cost figure is an estimate, never booked.
  - Each cell carries the void rule from amendment v2.
  - C1 comes before every other CLI item.
- Before C1, the lead names a copied binary folder. Until engineering's backend lands, a thin measuring script under docs/lab drives `claude -p` against the existing MCP server (no product change).

## Owner decision (relayed verbatim by the PM, ~17:25 EST 2026-12-11): "approved as recommended"

1. **Claude Code CLI:** headless Claude Code on the subscription is approved for experiments. The CLAUDE.md amendment is by the lead. C1 is released when the lead posts the amendment sha. Conditions: amendment v2 isolation, no API key in the environment, the init void rule, and the weekly stop at +5 points or 85%. C2 and later follow C1's report.
2. **API cap:** 56 USD from the Jan 1 funding, for A3, A1, A5 and A2 only. No sends before the new keys exist after Jan 1. Each item keeps its own cap (A3 8, A1 25, A5 3, A2 20) inside the 56.
