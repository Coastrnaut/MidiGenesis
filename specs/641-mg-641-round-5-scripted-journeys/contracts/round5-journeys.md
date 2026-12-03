# Contract: Round 5 scripted journeys (MG-641)

## Programs

### `mg_core_tests round5_journeys_check <tests/fixtures/round5_journeys> [options]`

Options: `--write-oracles DIR` (write every record to DIR/<journey>.json and pass), `--actual-dir DIR` (write the
actual record of each differing journey there), `--only ID` (run one journey).

Output on success: one `journey <id>: OK steps=N stages=<list> (scripted mock providers; not a real model)` line per
journey, then `round5_journeys_check: OK journeys=5 steps=N`. On failure: `FAIL <id> step <name>: <why>` or
`ORACLE <id>: <json path>: expected <x> actual <y>` and `regenerate: <command>`; exit 1. Usage error: exit 2.

### `round5_cli_journey.py WS_EXE FIXTURES WORK [--write-oracles DIR]`

Runs `midigenesis_ws create`, `album set`, four `album add-track` (from the fixtures' tracks), `album sequence`
(preview, stale apply refused with exit 7, apply), `album check`, `album metrics`, `album export`; record
`cli_album_process` compared with `oracles/cli_album_process.json`. Prints `round5_cli_journey: OK steps=N`.

### `round5_journey_oracles.py [--self-test]`

Checks every `oracles/*.json`: schema, the 6 expected journeys, `evidence_class == "scripted-mock"`, `mock == true`,
`counts_as_real == false`, steps numbered 1..n with unique names, known stage and surface names, every step with a
`provider` has `mock == true`, every refusal step has a code, the union of stages covers all 8 stages, no user-profile
path, drive path or key-shaped text, canonical formatting. Prints `round5 journey oracles: OK journeys=6 stages=8`.
Self-test mutates a valid record once per defect class and prints
`round5 journey oracles selftest: all N defects detected`.

## Journeys and required observations

| journey | required steps (in order, abbreviated) |
|---------|----------------------------------------|
| song_claude_mock | brief saved -> plan attempt (2 requests, repair turn, proposed, mock) -> flow step review -> generation text -> mgl.lint (0 errors) -> compile session candidate -> evaluate.metrics song family -> evaluate.gate -> critic (mock diff accepted) -> person applies diff -> lint revised -> compile revised session candidate -> before/after metric (evaluate.metrics on both candidates) -> compile song candidate -> export refused before approval -> simulated approval -> song.export (MGL+MIDI hashes, SMF parses) |
| song_local_refused_repair | plan attempt local mock (2 invalid replies, refused, text kept, 2 requests) -> person repair (proposed, personRepaired, 0 further requests) -> lint -> compile session candidate |
| provider_failure_offline | plan attempt (provider failure, 1 request, provider_failed, no resend) -> offline plan refused without shown announcement -> offline plan with shown announcement (offline_fallback) -> compile session candidate -> metrics |
| mcp_agent_song | song.read -> mgl.lint (error found, rule code) -> mgl.lint fixed (0 errors) -> compile session candidate -> metrics -> gate -> diagnose -> lint revised -> compile revised -> before/after metric -> person edit -> compile song candidate with stale token refused -> compile song candidate -> export refused -> simulated approval -> export; no path argument in any call |
| album_sequence_export | album committed by person -> 4 x (mgl.lint, addTrack) -> sequence preview (unchanged) -> stale apply refused -> apply -> arc check -> album metrics -> export bundle (file names + hashes, manifest hashes match) |
| cli_album_process | as above through the executable |

## Extension rule

A later feature extends a journey by adding steps (and stage names) and regenerating that journey's oracle in its
own commit; a new journey is added to the program's journey table, the checker's expected list and this contract.

Implementation note (2026-12-03): every session-only `mgl.compile_candidate` creates its own session project, and
`evaluate.compare` compares candidates of one project; compiling the revision into the first session project is refused
(`mgl.compile.timeline_mismatch`, the empty session base has another tempo map). The revision step therefore measures
the same metric on both candidates with `evaluate.metrics` and records before, after and changed.

## Which pending feature extends which journey

| feature | journey(s) | expected change |
|---------|------------|-----------------|
| MG-620 harmony-aware themes, MG-621 chord-aware melody engines, MG-636 engine robustness per section, MG-638 whole-mix register planner | all six (engines change the compiled notes) | regenerate hashes, note counts and metric values; review the diff |
| MG-628 songwriter guide in role prompts | song_claude_mock | none while request digests stay out of the record; add a step if a role stage joins the flow |
| MG-637 plan directive realization | song_claude_mock (`person_applies_diff`) | replace the scripted person's text edit with the product step when it exists |
| MG-632 owner preference loop | song_claude_mock, album_sequence_export | add a preference step after the before/after metric or the arc check |
| MG-633 provider batch campaigns | new journey (mock campaign) | add `batch_campaign_mock` to the program table, the checker list and this contract |
| MG-634 prompt aliases and analysis profiles | metric steps (`metricsStep`) | add the profile argument; regenerate metric values if they change |
| MG-631 two-order judge (merged) | album_sequence_export | follow-up: a mocked two-order judge step between two sequencing alternatives |
| MG-639 build cache and project count | none | - |
| MG-640 song and album guide | none (the guide may cite the journeys as reachable command examples) | - |
| MG-642 real song production check | none (runs the same stages with real Claude and local Qwen under an owner cap; never mixed into these mock oracles) | - |
