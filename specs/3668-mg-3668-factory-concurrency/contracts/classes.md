# Contract: refusal classes (MG-3668)

| class | from | cell | run | next_action |
|---|---|---|---|---|
| ok | a reply | replied | goes on | - |
| refused_by_model | failure kind refusal, or stop reason refusal | held | goes on | reword the brief (recorded brief edit), then `factory rerun --cell N` |
| spend | spend limit, authentication, a reply naming a usage, credit or spend limit | refused | stops (`factory.spend_refusal`) | wait for the limit to reset or raise it, then run again |
| rate_limit | rate limited, overloaded | refused | pauses (`factory.rate_limited`) | run again later |
| malformed | malformed response, empty reply | failed | goes on | `factory rerun --cell N` |
| timeout | the wall limit | uncertain | goes on | `factory rerun --cell N` |
| other | anything else | failed | goes on | read the record, then `factory rerun --cell N` |
