# MG-1363 converge

Date: 2026-12-24. Code commit: 2dadc548f3 (branch feat/group-22-ai-routes, merged with integ/rolling 635d5b5629).
Outcome: DONE (library level; no released command turns the hold on). Targeted run green.

| Id | Entry point | Registered test |
|----|-------------|-----------------|
| FR-001 | src/ai/provider/ceiling_verdict.cpp:5 verifyCeiling (loop count, transport count, reservation) | backlog.cap_0077.ac01_ceiling_verdict |
| FR-002 | existing final-turn rule (src/ai/provider/toolloop.cpp, core.final_turn); verdict reason ceiling.final_not_text | backlog.cap_0077.ac01_ceiling_verdict, core.final_turn |
| FR-003 | src/ai/keys/budget.cpp:716 (markArmWait from retry-after; arm_wait=<ms> on the attempt line, budget.cpp:238) | backlog.cap_0077.ac02_rate_limit_arm_wait |
| FR-004 | src/ai/keys/budget.cpp:716 (maxRetries 0: no resend; the next send waits out the hold, cancellable) | backlog.cap_0077.ac02_rate_limit_arm_wait |
| FR-005 | src/ai/keys/key_ring.cpp failure class (RateLimited stays RefusedByProvider) | backlog.cap_0077.ac02_rate_limit_arm_wait |
| FR-006 | RetryPolicy::holdNextAfterRateLimit defaults to false; loopback/scripted only | core.budget_*, core.r6_multikey_* (unchanged) |
| SC-001 | 3 ceiling cases plus the tool-on-final-turn case | backlog.cap_0077.ac01_ceiling_verdict |
| SC-002 | planted-1363-hidden-retry.patch, planted-1363-reservation-unchecked.patch | reservation-unchecked turned ac01 red (C:/GIT/MidiGenesis-tmp/spec-handover/group22-plants1-red.log); hidden-retry turned ac01 red and, as a resend in every budgeted send, also other budget users (C:/GIT/MidiGenesis-tmp/spec-handover/group22-plants2-red.log) |
| SC-003 | planted-1363-replay-after-429.patch, planted-1363-rollover-on-429.patch | rollover-on-429 (rewritten at the rollover test, key_ring.cpp send) turned ac02 red, with core.r6_multikey_rollover (C:/GIT/MidiGenesis-tmp/spec-handover/group22-plants2-red.log); replay-after-429 turned ac02 red (the loopback saw 3 requests, the 429 not returned to the caller; C:/GIT/MidiGenesis-tmp/spec-handover/group22-plant-1363-replay-after-429.log); clean tree green (group22-plants3-green.log) |

Acceptance (seven fields):
```
PATH   no released command sets holdNextAfterRateLimit yet (default off); the budget wrapper and tool loop are driven by a counting loopback transport
INPUT  a 429 with retry-after 1500 ms on key A, policy maxRetries 0 with the hold
SEES   the attempt line "... arm_wait=1500"; the next send starts only after 1500 ms; a cancel during the hold sends nothing
STORED the attempt record with armWaitMs; the key ring keeps key A active
KILL   not run: nothing new is booked (the 429 attempt is booked as before)
NOT    the hold off: no arm_wait field and no wait; a 429 never rolls the key over
TEST   backlog.cap_0077.ac01_ceiling_verdict, backlog.cap_0077.ac02_rate_limit_arm_wait (gate tier), library level (no PATH yet: rule 4)
```
Notes: the only text change is the optional " arm_wait=<ms>" attempt-line field, written only under the opt-in policy (waits for owner if a person-facing view shows it). Checklist boxes are left to the outside reader.
