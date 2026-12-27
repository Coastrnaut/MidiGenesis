# Quickstart: MG-4765

Prerequisites: a Release build of `mg_studio_tests` (Ninja agent preset), offscreen Qt. No network, no real model, no credential.

```text
ctest --preset agent-ninja-release -R "^backlog\.mg_4765\." -j 8 --timeout 900
ctest --preset agent-ninja-release -R "^core\.role_tool_loop_resume" -j 8 --timeout 900
ctest --preset agent-ninja-release -R "composer|resume|mg_4735|mg_4783|mg4749|role_model|ai_song_flow" -j 8 --timeout 900
```

| Test | Shows | Plant that turns it red |
|---|---|---|
| `another_model_is_asked` | US1: both names, 0 requests before the answer, No (Cancel, Enter, Escape) changes nothing, Yes goes on without repeating a turn, both names in the record, the next Resume | 1 no comparison, 2 the record forgets the first model |
| `same_name_other_kind`, `window_that_cannot_ask` | the edge cases of US1 | 1 |
| `same_model_is_not_asked` | US2: Claude and local AI, no question | 6 the window hands over no name (row "local AI") |
| `flow_names_its_model` | US2: "Compose with AI", plan, approval, generation, Resume | 3 the flow's name isn't handed over |
| `local_model_has_its_name` | FR-009, with the text of the real question | 6 |
| `no_ai_is_not_resumed` | US3: none chosen: not resumed, still resumable | 4 no refusal before the questions |
| `consent_refused` | US3: Yes, then no consent: not finished offline | 7 no refusal at the start |
| `older_record_is_asked` | US3: a record without the field | 5 an unnamed model counts as the same |
| `tools_switched_off_asks` | US4: the real question; Cancel, Enter, Escape: 0 requests; Yes asks once | look-ignored, question-pays-by-default |
| `lost_request_asks_too` | US4.5, US5.6: a request of the first part without an answer, with the same settings and with others | 412-no-answer-not-asked |
| `going_back_to_the_settings_asks` | US4.7: settings A, B, A | 412-later-generations-unread |
| `run_limit_stops_by_name` | US5.8: no calls left for the run; the line names the role | 412-limit-goes-offline, 4765-stopped-role-unnamed |
| `waiting_plan_keeps_its_connection` | US6.1 to US6.3: a plan waits; Resume elsewhere (consent refused, or cancelled at "ask again"), a start with refused settings, another model chosen; then Approve and Reject | 4765-resume-over-a-waiting-plan, 4765-settings-refused-too-late, 4765-refused-start-renames-the-run |
| `refused_resume_keeps_the_ended_run` | FR-019: a run that has ended, with changes that wait; Resume elsewhere is refused for the consent: the record keeps its number, settings and model | 4765-refused-start-renames-the-run |
| `cancelled_plan_allows_resume` | US6.4: the waiting run is cancelled, then Resume goes on | 4765-resume-refused-after-cancel |
| `no_run_calls_left_is_not_resumed` | FR-018: a changed role has a call left, the run has none: no question, nothing sent | 412-run-spent-not-said |
| `core.role_tool_loop_resume` (run ids da, db) | FR-016: limit 4; three answered and changed: 1 more; one lost and three answered: 0 more | 412-later-roles-not-counted |
| `core.role_tool_loop_resume` (run id dc) | a replaced request of `genre_specialist` isn't asked about again | 412-role-name-cut |
| `core.role_tool_loop_resume` (run id cf) | US4.7, FR-014: settings A, B, A, and A's answer is lost: the person is asked about it, nothing is sent before | 412-lost-answer-of-other-settings-hidden |
| `core.role_tool_loop_resume` (run id dd) | FR-016: requests with tools and without tools count as one role's | 4765-tools-off-counted-apart |
| `core.role_tool_loop_resume` (run id de) | FR-007: the first review gets no answer: the second isn't sent or asked about | 4765-second-review-asked |
| `backlog.mg_4735.resume_*` (five tests) | the log of a run that stopped at a limit names the limit, its value and its page | 4765-stop-without-its-reason |
| `core.role_tool_loop_resume` (run ids df, dg, dh) | FR-018, US5.7: the second review's stored answer is used; one that was never asked is named as offline; with other settings the role keeps to its limit | second-review-dropped, second-review-offline-unsaid, second-review-limit-ignored |
| `core.role_tool_loop_resume` (run id di) | FR-014: two decisions are stored together or not at all | decisions-one-by-one |
| `unusable_answer_asks` | US4.5: something came back, but the song holds no answer: the question names the charge | only-answered-counts |
| `fewer_calls_than_roles_is_said` | FR-018: two roles, one call left: the question says so, one request is sent | 412-fewer-calls-not-said |
| `lost_answer_without_calls_has_no_retry` | FR-017: no Retry, nothing sent; Abandon goes on and stops by name | 412-retry-without-calls |
| `plan_not_asked_over_a_damaged_record` | MG-4783 FR-016: no plan is paid for first | plan-asked-first (MG-4783) |
| `no_calls_left_is_not_resumed` | US4.6: no question, nothing sent | no-call-left-asked, limit-starts-afresh |
| `other_abilities_ask` | US4: another model that can use tools; a window that can't ask | look-ignored |
| `tools_off_keeps_answers_and_plan` | US4: no tools, then a free model: every answer used, resumable again | free-model-forgets-answers |
| `model_gone_keeps_the_run` | US5: refused by the provider: stops, not offline, asked again later | goes-on-offline |
| `decision_stored_after_consent` | FR-014, FR-015, FR-017: a lost answer, consent refused, then given | decision-before-consent, uncertain-is-final, lost-answer-enter-pays |
| `no_price_is_not_resumed` | US5: a paid model without a price | price-not-looked-at, price-asked-too-late |
| `limit_keeps_the_run` | US5: a request limit: the text names it and Resume | limit-not-named |
| `core.role_tool_loop_resume` | FR-012 (the author of a change), the look, "Abandon" under a changed request, cut-off answers | author-is-the-new-model, unnamed-author-lost, loop-asks-nobody, abandoned-begins-again, cut-off-answer-is-none, look-records, look-skips-lost-requests, refusal-ends-the-loop, only-answered-counts, and the `412-*` that no window test above names |

Plants: 1 to 7 (renewed for the code of now) in `C:/GIT/MidiGenesis-tmp/w-4783/plants-g9/4765-*.patch`, the named ones in `C:/GIT/MidiGenesis-tmp/w-4783/plants-4765/`, both
outside the repository.
