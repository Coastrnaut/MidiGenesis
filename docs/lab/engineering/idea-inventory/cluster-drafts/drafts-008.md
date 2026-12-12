# Cluster drafts 008 (E4): codex-wave-025 b and child-b rows

Drafts for the one b row and the three child-b rows of reader-receipts/claude-ledger-crosswalk-codex-025.tsv. No ids are
allocated and there are no ledger edits. The owner has decided nothing on any of them. Ledger read at
origin/records/g-r8-7 (9cfb4d2f1); code read on review/discovery (ffe55c45f). Each gap was verified in code.

Grouping follows steer.md 11.7.97 item 2: rows share a draft only when the action, preconditions, artifact and acceptance
all match. A shared subsystem is only a label. So the CLI and GUI plan-value approvals are two drafts, not one, even though
both reach `SongSessionPlanner::adoptAndStart`. Each AC row is one behaviour that can fail on its own. Every row runs
offline (zero outbound connections, 0 USD) on synthetic fixtures with the mock provider, and touches no holdout. Each row
has a passing fixture and a planted wrong implementation that must fail.

| draft | source rows | kind | nearest item | AC rows |
|---|---|---|---|---|
| DRAFT-APV-CLI | codex-wave-025:46 | new id (MG-674 and MG-696 have passed; cycle-time rule 8) | MG-674 (pass), MG-696 (pass) | 3 |
| DRAFT-APV-GUI | codex-wave-025:43, :50 (duplicate source keys for R-IDEA-5313, kept both) | new id | MG-674 (pass) | 3 |
| DRAFT-E15-EMIT | codex-wave-025:53 | new id (product emission; MG-779 is the experiment run and its scope does not include emission) | MG-779 (pending), MG-948 (pass), MG-292 (pass) | 3 |

## DRAFT-APV-CLI: `--accept-plan-value` on the studio song commands

**Source.** b1-prompts-1/ideas.tsv:18 (R-IDEA-1016) records R6-017, including `--accept-plan-value`, as implemented. It
is a record (an idea-inventory table), so it stays r pending with child_b=yes.

**Gap (verified).**
- MG-674's scope (pass) says: "CLI flag `--accept-plan-value <field>` on the studio song commands". The same claim
  appears in the header comment at include/midigenesis/orchestration/llm_song_plan.h:130-131 and the test comment at
  tests/orchestration/recheck/plan_brief_scripted_approval_check.cpp:1-2.
- But `studio song create` declares no such parameter, and its schema rejects unknown keys
  (src/cli/studio/studio_song.cpp:693-699, `additionalProperties: false`).
- Line 586 calls the `adoptAndStart` overload that takes no `acceptPlanValue`.
- MG-674's spec deferred the flag to MG-696 (specs/674-…/spec.md:114). MG-696's scope and acceptance never name it.
- MG-674's acceptance is met through the API-level scripted approver only. So the gap is a deferred CLI surface, not a
  failed API test.
- Not on origin/main either.

**Operator action.** Run `studio song create --brief b.json --provider mock:<script> --accept-plan-value tempo`, where the
mock plan's tempo differs from the brief's.

| AC | behaviour | passes when | planted wrong implementation that must fail |
|---|---|---|---|
| AC-1 | the flag is accepted and takes the plan value for the named field only | plan tempo adopted; metre conflict keeps the brief value and is reported | a flag parsed but ignored (brief tempo kept), or a flag that accepts every conflicting field |
| AC-2 | the decision and its source are recorded in the revision and the run manifest | the manifest names field=tempo, source=cli flag | a decision recorded with no source, or recorded only in memory |
| AC-3 | an unknown field is refused with the field named | `--accept-plan-value key` exits 2 naming `key` | silent acceptance of an unknown field |

**Counterexample that refutes the gap.** Any studio song command that passes `acceptPlanValue` to `adoptAndStart`.

## DRAFT-APV-GUI: keep-the-plan-value choice in the studio AI song flow

**Sources.** e-round6-tools/ideas.tsv:315 and e-round6-tools/missing.md:71-72 are the same idea, R-IDEA-5313 ("let the
studio GUI offer the plan-vs-brief accept choice"). Both are records, so they stay r pending with child_b=yes. The two
duplicate source keys are kept.

**Gap (verified).**
- src/gui/ai_song_flow.cpp:340 calls the `adoptAndStart` overload with no `acceptPlanValue`
  (llm_song_plan.h:290 vs :295). So a musician approving an AI plan in the studio always keeps the brief's tempo and metre.
- The conflict is reported, but the musician cannot choose the plan value.
- This is a different action (a GUI control rather than a CLI flag) and a different artifact, so it is a separate draft
  (11.7.97).

**Musician action.** In the studio, approve an AI plan whose tempo differs from the brief.

| AC | behaviour | passes when | planted wrong implementation that must fail |
|---|---|---|---|
| AC-1 | the conflict is shown with a per-field choice before approval | offscreen Qt test: both the brief value and the plan value are visible for tempo | a dialog that shows only a generic warning |
| AC-2 | choosing the plan value adopts it for that field only | the adopted revision has the plan tempo and the brief metre | a choice that changes both fields, or neither |
| AC-3 | with no choice made, the brief value is kept and the decision is recorded | the default keeps the brief, and the adoption event records "kept brief" | a silent switch to the plan value |

**Counterexample that refutes the gap.** A GUI path that passes `acceptPlanValue`.

## DRAFT-E15-EMIT: product emission of the C22 mock-dispatch fields

**Source.** paper/v2/deviation-log.md:49 (E15, chore C22, owner chose "Fix it (A, Recommended)", 2026-12-07). This row is
an ask, and its acceptance text is given in the source at items (2), (3) and (5).

**Gap (verified).**
- No code under src/ or include/ emits `declared_categories`, `payload_categories`, `transport_attempts` or
  `network_objects`. That holds on review/discovery and on origin/main, and `git log -S declared_categories` on src and
  include finds nothing.
- The only reader is tools/evidence/entries/e15.cpp:555-556. It returns `unobservable:payload_categories` when the key is
  missing, and tests/r6/e15/test_e15.cpp:149 expects that not_estimable path.
- rounds/round7/equivalence-report.md:774 and equivalence/e15.md:69-71 record that C22 was not on main at the port base.

**Operator action.** Run a mock-provider dispatch through the studio CLI after recording mock consent and a budget.

| AC | behaviour | passes when | planted wrong implementation that must fail |
|---|---|---|---|
| AC-1 | each mock dispatch result carries the four keys | key-presence test on a fixture captured from real studio output; the E15 runner fails on absence (no default to 0 or empty) | a runner or emitter that defaults a missing key to 0 or [] |
| AC-2 | `payload_categories` is derived from the serialised payload the mock receives | a planted undeclared category in the payload is reported as a mismatch; a planted declared category absent from the payload is reported | `payload_categories` copied from `declared_categories` or from the request builder's list (true by construction) |
| AC-3 | offline units stay isolated from the mock consent and budget | an offline unit run after a mock unit shows no consent record and `transport_attempts` = 0 | mock consent stored in shared state, so a later offline unit can dispatch |

**Counterexample that refutes the gap.** A src/ emitter of these keys on any branch the ledger records. Check the
round8/* branches before allocation; origin/round8/integ is no longer on the remote.
