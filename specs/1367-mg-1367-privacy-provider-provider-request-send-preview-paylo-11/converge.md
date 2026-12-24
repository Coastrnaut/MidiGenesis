# Converge: MG-1367 (group 19, 2026-12-24)

- Date: 2026-12-24 (EST). Commits on feat/group-19-studio-window: e0125ff795 (AC-5 name), cce2879ae8 and the namespace fix
  after it (AC-2). Logs: C:/GIT/MidiGenesis-tmp/group-logs/g19/t1.log, t4.log (green); plants and red logs under
  C:/GIT/MidiGenesis-tmp/spec-handover/ (planted-1367-*).
- Outcome: PART. Built: FR-002/SC-002 (AC-2) and FR-005 (AC-5). Not built: FR-001/SC-001 (AC-1, the offline-state walk
  in the studio window), FR-003/SC-003 (AC-3, the key-check audit entry), FR-004/SC-004 (AC-4, egress events in the
  guarded transport), FR-006 for the parts not built. They wait for the next run of this id; no FR id changed.
- Owner item: the MG-1371 budget line (off by default) is the one allowed match of FR-002 when the person turns it on;
  the review's "conflict 0081.2" stays an owner ruling (spec clarification). No text sent to an AI changed here.

| FR / SC | Entry point (file:line) | Test (labels) | Status |
|---|---|---|---|
| FR-002, SC-002 no timing words | src/orchestration/llm_song_plan.cpp:472 (llmPlanRequest system text), src/orchestration/long_plan.cpp:100 (outline request), src/ai/brief.cpp:532 (interpreterText via prepareBrief); scanner include/midigenesis/ai/timing_terms.h, src/ai/consent/timing_terms.cpp | backlog.cap_0081.ac02_keep_timing_allowance_out_request (tier_gate) | DONE |
| FR-005 call identity names sampling, weights, server | the MG-1228 record (tests/ai/identity) | backlog.cap_0081.ac05_record_sampling_parameter_local_runt (ai, tier_gate) | DONE (name only) |
| FR-001, SC-001 offline states | studio window walk (planned tests/gui/test_mg1367_offline_states.cpp) | backlog.cap_0081.ac01 (planned) | not built |
| FR-003, SC-003 key-check audit | src/qt/ai_account.cpp testKey (planned) | backlog.cap_0081.ac03 (planned) | not built |
| FR-004, SC-004 egress events | src/qt/llm.cpp guarded transport (planned) | backlog.cap_0081.ac04 (planned) | not built |

Planted faults (red under ac02, green after revert): planted-1367-plan-remaining ("Time remaining: 40 s." appended to the
plan request's system text, caught at "system"), planted-1367-brief-allowance ("Spend allowance: 1 call." in the
interpreter text, caught at "turn 1").

Acceptance (research template):

```
PATH      no product PATH: the check builds the requests through the product builders (llmPlanRequest, planByOutline with
          a scripted provider, sentence prepareBrief) — rule 4: AC-1's window walk (planned) adds the PATH
INPUT     the default plan draft; the sentence "funk at 104 bpm in E minor with a slap bass"
SEES      "mg1367_timing_terms_check: OK (3 song paths, ...)"; the planted builder reported "remaining at system"
STORED    nothing
KILL      not applicable
NOT       planted-1367-plan-remaining: the plan request carries "remaining" and the check fails
TEST      backlog.cap_0081.ac02_keep_timing_allowance_out_request (gate tier)
```

Task boxes: T003, T007, T018 ticked. T006 stays open: the check does not scan sendBrief's request separately (the send
uses prepareBrief's request) and has no whole-word negative case ("remainingMicros").
