# XC-13 follow-up: what happened to role answers cut at the token limit

Research, 2026-12-12 EST. Read-only, from stored outputs. Code at the frozen commit 3190b5597 unless "main" is named
(main at db4cb7b6b). It extends rulings §70 and register item 56.

## 1. Answer

- **All 423 were refused.** So were the 39 recorded as ok=false. None of the 462 reached its role, and none was retried.
- **No part of any song was replaced because of this.** In this route a role answer is only a short comment
  (`commentary`). The code that edits notes never reads it.
- **§70's count is too low for lost role answers.** 128 of 146 songs lost at least one answer to the limit, not 35. Counting
  every cause, 139 of 146 lost at least one.
- **§70's wording about offline parts is wrong for these songs.** The update of 2026-12-11 to register item 56 is right. But the
  larger fact is missing there: all 303 role edits applied to these songs came from offline rules, with or without a model answer.
  The model wrote the plan and nothing after it.

## 2. Counts

Songs are the cells with an accepted plan; the other 19 of 165 never reached the role step. "Asks" are questions put to a
role. One ask can take several calls, because the role may use tools first.

| | C | C2 | R-3 | R-4 low | R-4 high | R-6 | all |
|---|---|---|---|---|---|---|---|
| songs | 28 | 26 | 29 | 19 | 30 | 14 | 146 |
| answers at the limit | 90 | 85 | 88 | 2 | 149 | 48 | 462 |
| of these recorded ok=true | 87 | 82 | 83 | 1 | 123 | 47 | 423 |
| refused | 90 | 85 | 88 | 2 | 149 | 48 | 462 |
| retried and later accepted | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| songs with at least one | 28 | 26 | 28 | 2 | 30 | 14 | 128 |
| songs with one recorded ok=false | 3 | 3 | 6 | 1 | 21 | 1 | 35 |
| note parts replaced because an answer was cut | 0 | 0 | 0 | 0 | 0 | 0 | 0 |

Every ask and how it ended:

| | C | C2 | R-3 | R-4 low | R-4 high | R-6 | all |
|---|---|---|---|---|---|---|---|
| asks | 204 | 191 | 206 | 161 | 228 | 100 | 1,090 |
| comment usable | 70 | 56 | 69 | 147 | 47 | 27 | 416 |
| cut at the limit | 90 | 85 | 88 | 2 | 149 | 48 | 462 |
| tool calls used up, no answer | 43 | 49 | 46 | 6 | 32 | 25 | 201 |
| comment too long or not valid | 1 | 1 | 2 | 6 | 0 | 0 | 10 |
| provider error (HTTP 503) | 0 | 0 | 1 | 0 | 0 | 0 | 1 |
| songs that lost at least one | 28 | 26 | 29 | 12 | 30 | 14 | 139 |

Who edited the notes after the plan:

| | C | C2 | R-3 | R-4 low | R-4 high | R-6 | all |
|---|---|---|---|---|---|---|---|
| edits applied | 53 | 59 | 51 | 39 | 69 | 32 | 303 |
| songs with at least one | 25 | 24 | 25 | 18 | 28 | 13 | 133 |
| edits staged by the model | 0 | 0 | 0 | 0 | 0 | 0 | 0 |

How the counts were checked:
- For every song, the calls per role in result.json equal the role calls in the wire log.
- The tool asks that ended without an answer (658), the HTTP 503 (1) and the calls blocked after it (4) sum to the 663
  failures listed in result.json, and agree block by block.
- 462 equals the count in xc13-tables.md section 5, item 4. The literal rule gives 463 because it also counts the HTTP 503.

## 3. Why every cut answer is refused

1. The limit is 400 output tokens per call (specialist_util.cpp, theorist.cpp: `std::min(..., 400)`), while the plan has
   8,192. No plan answer was cut.
2. A cut tool call has incomplete arguments. The response check refuses it as `response.tool_input`
   (response_isolation.cpp lines 166-178). This is 414 of the 423. The wire log sits inside that check, so it shows ok=true.
3. The rest: the tool loop stops a cut reply (`tool.truncated`, toolloop.cpp lines 124-126), which is 6; the text check refuses
   cut JSON (`response.malformed_json`), which is 3.
4. The role then marks itself offline with a reason (specialist_util.cpp lines 161-163; theorist.cpp at the same step) and
   returns no comment. No code asks again.

So role.cpp line 422, which §70 names, is not the line that refused these answers.

## 4. Why no notes changed

The songs use the eight default roles. Three of them can edit notes, and each edit is computed without the model:
- music theorist: from the harmony findings (coordinator.cpp line 649);
- transition specialist: called with the provider removed (line 675);
- revision specialist: called with the provider removed (line 710).

The model could add its own edit only through the propose tool, which only the first two of these roles have. No such edit
was staged in any song: 3 calls to the tool are recorded, all in R-4 low, and none was kept.

One loss cannot be measured. The theorist and the transition specialist had 116 cut answers. Some of those may have been the start of
an edit. The cut content is not stored, so this stays unknown.

**For the paper.** Arm C's final song is the model's plan, realised by the generator and then edited by offline rules. It
should not be called a song written by several model roles. The plan-based comparison (rulings §182 item 2) is unaffected.

**For the MIDI lane.** The same code applies wherever `aisong` runs on this build with its default roles. I did not open the MIDI
lane's records, so I give no counts for it. The studio window also runs five specialists; their edits are offline too
(specialist_stage.cpp line 403).

## 5. Was it announced?

**At the frozen commit: no, not as a fallback.**
- result.json lists 663 tool-loop failure codes by role (`tool_loop_failures`): 414 + 201 + 37 + 6 + 1 + 4. It never says that a role
  fell back.
- Five cut answers in R-4 high came from single requests, outside the tool loop. They and the 10 invalid comments have no
  failure entry in result.json.
- `plan.offline_fallback_used` is false in all 146. It covers only the plan.
- The session log does hold the reason, but only for a role's first review (coordinator.cpp line 531). The studio shows that log
  (composer_session.cpp line 1124); the command keeps only the number of calls from it (real_validation.cpp line 3125).

This breaks the rule that a fallback is always announced. What was lost is a comment, not music.

**On main: already fixed by MG-1141**, passed on gate 5bb6d3c08. Each fallback is now logged and listed in `warnings`,
with counts per role and reason. No new defect is needed for that. RP-470 asks for the same thing and can point to it.

## 6. New defect on main: the "all roles model-written" flag can never be true

`generation.all_roles_model_written` needs every role outcome to have source `model` (tests/tools/real_validation.cpp line
6182 on main). The revision specialist is a default role that never asks a model. Its outcome is always `offline` with 0 calls
(coordinator.cpp, revision branch; revision_specialist.cpp line 54 sets only the role name; the default source is offline, role.h line 76). So one outcome is always
offline, and the flag is false in every normal `aisong` run. The independent check Q11 has the same rule
(tests/oracles/q11/main.cpp: "outcome source") and would refuse every such song.

No test shows this. The clean run in the tests uses a mock, where false is expected, and Q11's planted clean case has no
revision role. This comes from reading the code; I ran nothing.

The flag is also misleading when true, because the roles' note edits are offline in any case.

**Acceptance test.** A clean run with a fake provider that is not marked as a mock, the eight default roles and an ok answer
for every ask:
1. `roles_fallback` is 0 and `all_roles_answered` is true.
2. `all_roles_model_written` is true, because a role that never asks a model (0 calls, no reason) is left out.
3. Q11 passes on that record and its wire log.
4. The record also counts applied edits by author (`model`, `offline rules`). With no edit from the propose tool, the
   model count is 0.
5. With one answer cut at the limit, the flag is false and Q11 fails.

**Also worth a decision:** at medium effort the 400-token limit plus four calls per role lose most comments (C and C2: 126 usable
of 395). At low effort 147 of 161 are usable. Raising the limit costs tokens and changes nothing in the notes.

## 7. Suggested wording and rulings

- Rulings §70, fact: replace "falls back to the offline generator ... can contain offline-generated parts" with the lines in
  section 1.
- Register item 56, disclosure line: "In 128 of 146 arm C songs at least one role answer was cut at the token limit and discarded.
  These answers are comments and change no notes. All note edits after the plan come from offline rules."

## 8. Method and limits

- Scope: arm C, C2, R-3, R-4 low and high, R-6 (165 folders). Not read: the rank-repeat, MIDI and other lanes.
- Each role call in wire.jsonl was matched in order to its line in checkpoint.jsonl, which holds the refusal code, and
  grouped by role with `per_role_calls`. Four checkpoint lines of R-3 P010 are calls blocked after the HTTP 503; they were never sent.
- "Comment usable" repeats the code's checks: valid JSON, 1 to 600 bytes and no style reference. It leaves out the critic's
  extra check for claims of listening and the control-character check, so 416 is an upper bound.
- "Offline edit" rests on the code paths in section 4 and on the recorded number of tool proposals, which is 0 in every song.
  result.json does not store an author per edit.
- No metric value was opened or printed. Comments were checked by the script and not displayed.
