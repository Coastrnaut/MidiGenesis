# Data model: MG-1051

## Checklist (`tools/release/checklist.json`)
```json
{ "schema": "midigenesis.release_checklist", "version": 1,
  "kinds": { "<kind>": { "recorders": ["engineering"], "summary": "..." } },
  "areas": [ { "id": "tests_build", "title": "Tests/build", "blocking": true, "requires": ["gate_manifest", "ci_run"] } ] }
```
Rules: exactly the 15 §8 area ids (authority, offline_first_song, scoped_safety, arrangement, inspector_presets,
midi_daw, musician_tasks, starter_midi, native_kit, independent_science, tests_build, speed_readability,
security_reliability, documentation, integration), unique; every required kind defined; no unknown keys.

## Evidence record (`<evidence>/*.json`, schema `midigenesis.release_evidence`, version 1)
area, kind, candidate (40 hex), tree_clean (bool), status (technical_pass | human_observed | not_run | unavailable |
blocker), attempts (int >= 1), passed_on_rerun (bool), recorded_by (engineering | research | owner | pm | qa),
files ([{path, sha256}], paths relative, no `..`), note.

## Owner authorization (`schema midigenesis.release_authorization`, version 1)
action (merge | release | tag), candidate, tag (action tag only), recorded_by "owner", owner_words, time, session.

## Effective status of a record
stale (candidate differs | record tree dirty | evaluation tree dirty | file missing | digest differs) >
passed_on_rerun (status technical_pass with passed_on_rerun true) > declared status. A record whose recorder is not
allowed for its kind is rejected (reason `recorder <r> not allowed for <kind>`).

## Verdict and decision
verdict: blocked (any area blocker) | complete (every blocking area technical_pass/human_observed) | incomplete.
decision (merge, release): `authorized: <action>` when verdict complete and an authorization for the same candidate
names the action, else `HOLD (<why>)`. Without `--action` the decision line reports merge. Action tag: authorized when an
authorization for the same candidate names action tag and the tag, independent of the verdict.
