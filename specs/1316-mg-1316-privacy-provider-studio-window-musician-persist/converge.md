# Converge: MG-1316 (group 19, 2026-12-24)

- Date: 2026-12-24 (EST). Commits on feat/group-19-studio-window: 42bb6503bf (core), 2ee04612d3 (studio window), and the
  test-order fix in 82c799755b. Logs: C:/GIT/MidiGenesis-tmp/group-logs/g19/t1.log, t3.log, t4.log (green); plants and red
  logs under C:/GIT/MidiGenesis-tmp/spec-handover/ (planted-1316-*).
- Outcome: DONE. FR-001..FR-009 and SC-001..SC-004 are built and tested. No golden change: the request records of every
  other plan request are byte-identical (core.llm_song_plan and core.plan_continuation pass unchanged); a retry adds
  `"kind": "retry"` and `"retryOf"` only to its own request event.
- Visible text added (not privacy or consent wording): the button "Retry this step" (accessible name "Retry the
  rate-limited plan request") and the status "The plan request was rate limited by <provider>. Nothing is sent
  automatically. Retry this step sends the same request once; Continue offline uses the built-in planner." (contract).
- Deviation from tasks.md, recorded: the core check counts every non-plan event before and after the retry instead of
  calling composer::saveForDispatch (no brief is saved by the core path at all); the window test checks that no event
  other than plan events is written by the press.

| FR / SC | Entry point (file:line) | Test (labels) |
|---|---|---|
| FR-001, SC-001 nothing sent until the press | src/gui/ai_song_flow.cpp:330-336 (showOutcome, rate-limited status) | test_ai_song_flow_retry_rate_limited (tier_gate); backlog.cap_0030.ac01_retry_rate_limited_stage_only_reques |
| FR-002 offered only for the newest rate-limited attempt | src/gui/ai_song_flow.cpp:396 (retryAvailable), :985 (button visibility); src/orchestration/llm_song_plan.cpp:951 (retryRateLimited refusals) | both tests |
| FR-003, SC-002 one press, one request, recorded first | src/gui/ai_song_flow.cpp:405 (retryPlanStep) > llm_song_plan.cpp:951 > recordRequest :881 (kind retry, retryOf) | both tests |
| FR-004 same brief hash, base and bytes | llm_song_plan.cpp:951 (retry_changed refusal when the digest differs) | both tests |
| FR-005, SC-003 no brief save, no Brief tab read, no stored plan changed | ai_song_flow.cpp:405 uses repairBase(), never brief_() | both tests (an edited Brief tab is not sent; non-plan events unchanged) |
| FR-006 same provider label and model | llm_song_plan.cpp:951 (retry_provider names both) | backlog.cap_0030.ac01 |
| FR-007 same consent, budget and privacy chain | retryPlanStep takes the flow's provider_() connection and privateRefusal/privateWords as begin() | test_ai_song_flow_retry_rate_limited |
| FR-008 status text | ai_song_flow.cpp:334 | test_ai_song_flow_retry_rate_limited (exact text) |
| FR-009, SC-004 mocks only; planted skip-the-step flow rejected | scripted providers only | plants below |

Planted faults (each red, green after revert): planted-1316-any-failure (a server error also retried),
planted-1316-digest-unchecked (a changed request retried), planted-1316-no-retry-mark (retry not marked),
planted-1316-gui-reads-brief-tab (the retry reads the Brief tab), planted-1316-gui-no-retry-button (the button never shows).

Acceptance (research template):

```
PATH      window: AI song page > "Ask AI for a plan" (rate limited) > "Retry this step" (offscreen)
INPUT     brief "A bright pop song with a clean guitar."; a scripted provider answering 429 rate limited, then 429, then a plan
SEES      "The plan request was rate limited by scripted-flow-mock. Nothing is sent automatically. Retry this step sends
          the same request once; Continue offline uses the built-in planner."; the "Retry this step" button
STORED    one plan.llm.request event per press, the retry's with kind "retry" and retryOf = the failed attempt; no other event
KILL      not a process kill here (a gap): the window is closed and the song opened again after the second rate limit: the retry is still offered, the press sends the
          stored brief's request once (calls 3), nothing was sent while closed; no automatic resend
NOT       the Brief tab edited to "zebra trombone" after the failure: the retried request does not contain it; a server
          error (500) shows no retry button and retryPlanStep() sends nothing
TEST      test_ai_song_flow_retry_rate_limited (gate tier) calls the window's button; backlog.cap_0030.ac01 the core rules
```

Task boxes: T005 stays open (the core check does not cover the read-only workspace, the reopen with a resaved brief, or
the three planted flows as written; the window test covers the reopen). T001 and T013 wait for the final merge.
