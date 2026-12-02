# Contract: Round 4 journeys and their summary

## Harness

`task_success_harness --plan PLAN --out FILE --journeys r4_start_offline,r4_claude_connect,r4_local_detect,r4_fallback,r4_ai_song,r4_tool_loop,r4_tabs,r4_review [--runs N] [--counts-only]`

Exit codes and report schema as MG-552. Each journey records `feature: "MG-606"`. Required acceptance:

| Journey | Condition | Status |
|---|---|---|
| r4_start_offline | nothing_contacted | met |
| r4_claude_connect | connected_with_consent | met |
| r4_local_detect | loopback_only | met |
| r4_fallback | fallback_announced_once | met |
| r4_ai_song | main_unchanged_until_approval | met |
| r4_tool_loop | tool_loop_offered | met |

## Summary document

`python -I scripts/round4_journeys_report.py [--write] [--record R] [--doc D]` renders the summary from the record;
the default mode checks. Defects (one line each, `DEFECT <class> ...`): `stale` (rendered bytes differ), `label`
(record label or scripted flag missing), `journey` (a required r4 journey missing), `incomplete` (a run not completed
or a step error), `claim` (human-usability wording in the doc outside the disclaimer). Exit 0 ok, 1 defects, 2 usage.
`--self-test` seeds each defect on temporary copies.
