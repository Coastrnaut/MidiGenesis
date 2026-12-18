# Contract: ask for N songs (MG-3665)

| Sentence | Result |
|---|---|
| "make 12 funk songs" | batch: 12, funk, note "" |
| "twelve industrial songs with a long intro" | batch: 12, industrial, note "with a long intro" |
| "make 3 funk songs" | batch: 3, pilot 3 (no release step) |
| "a funk song at 104 BPM" | not a batch (single Create, MG-3660) |
| "make 2000 funk songs" | refused `factory.ask.count` |

| View action | Sends |
|---|---|
| plan shown | 0 |
| Approve | pilot = min(4, N) |
| (nothing) | 0 more |
| Release | N - pilot |

Object names: `factoryAskView`, `factoryAskApprove`, `factoryAskRelease`, `factoryAskStatus`.
Also `factoryAskPause`, `factoryAskStop`, `factoryAskOpen`, `factoryAskClose`, `factoryAskSongs`, `factoryAskPlan`.

One planning path: `mg::ai::planAsk` (Qt-free) serves the view and the command line:
`midigenesis factory ask --arm ARM.json --run NEW_DIR --sentence TEXT [--seed S]` plans and sends nothing; then
`factory consent --plan-sha256`, `factory run`, `factory release` as in MG-3656. Run folder files: run.json and the
frozen requests (MG-3656), then `ask.json` (mg.factory.ask/1: sentence, count, profile, note, seed, pilot, plan_sha256),
`brief-pool.json` (MG-3653) and `cells.json` (mg.factory.cells/1, each brief ending "The person also said: <note>" when
there is a note).

| Refusal | When |
|---|---|
| `factory.ask.count` | the count is outside 1..1000 |
| `factory.ask.not_batch` | (command line) the sentence is not a batch |
| `factory.ask.exists` | the run folder is not new and empty |
| `factory.route_unavailable` | the chosen AI is the Claude API (the studio's batch runs on Claude Code until the API factory route is in the studio) |

The studio's Claude Code route for the batch is the MG-3656 route, moved to `mg_qtsupport` (`makeFactoryCliRoute`) so
`midigenesis_ws factory` and the studio share it.
