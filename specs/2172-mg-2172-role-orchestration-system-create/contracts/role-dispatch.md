# Contract: role dispatch section and critic tools (MG-2172)

## Coordinator session JSON
`Coordinator::toJson()` gains `role_dispatch`:
```json
{"schema":"mg.role.dispatch/1",
 "dispatched":["harmonic_analyst","rhythmic_analyst","mix_texture_reviewer","music_theorist","transition_specialist","independent_critic","revision_specialist","reviewer"],
 "never_run":[{"role":"lead_composer","reason":"not_in_session"},{"role":"melody_specialist","reason":"not_runnable"},{"role":"coordinator","reason":"dispatcher"}]}
```
(never_run abbreviated). Existing keys are unchanged.

## Completeness check
`std::vector<std::string> orch::roleDispatchProblems(const Json& roleDispatch)`; empty = every built-in profile once.

## Critic tool set
`independent_critic` = previous 10 entries + `evaluate.critique_support` (read, workspace binding, song-bound) +
`mgl.grammar` (analyze, both bindings, optional `code`). At most 16.

## evaluate.critique_support in the role bridge
The offered schema is `{critique}` only: `facts`, `session_id`, `candidate_id` and `project_id` are not offered. The bridge adds
`project_id` = bound workspace id. With a bound song workspace, no `facts` and no `session_id`, a `project_id` equal to the
bound id measures facts from the bound song's main head (`facts_source: "song"`); a different id is
`mcp.critique.unknown_project`; an unreadable bound song fails with the song workspace's error code. All other inputs behave as in MG-747.
