# Data model

`StageProgress`

| Field | Meaning |
|-------|---------|
| `name` | plan, foundation, rhythm, orchestration, review |
| `index`, `count` | place from 1, number of stages of this compose (4 without a review) |
| `state` | `running`, `done`, `partly deferred`, `deferred` |
| `planned`, `written`, `deferred`, `notAccepted` | parts; for the review, rounds |
| `seconds` | time since the stage started |

Transitions: `running` (one or more) then exactly one of the other three.
