# Evidence: MG-1965 (2026-12-22, slot 6, branch feat/r7-g050-mgl)

Build (token, -j 5): mg_core_tests, midigenesis, midigenesis_studio_core, midigenesis_ws: rc 0.

`ctest --preset agent-ninja-release -j 8 --timeout 900 -R "prompt_defaults|prompt_kit|plan_unstated|accept_plan_value|repair_turn|song_create|songwriter|studio_song|plan_prompt|llm_plan|llmplan|song_plan|unstated|cap_0002|pinned|r6_studio|refused_plan|plan_honesty|song_layers"`:
104 tests, 103 passed at first; `cli.r6_studio_core_host_parity` failed only because midigenesis_studio_core and
midigenesis_ws were not rebuilt in this slot (different build provenance); after building them it passed (1/1).
`ai.prompt_defaults_marked` passed. tests/fixtures/pins-manifest.json is unchanged (git status clean): the option off
leaves every pinned request as it was (U1).

Planted fault: the registered rule without the marks sends a plain "Tempo: 120 BPM" for an unstated tempo; the test's
predicate statesDefaultAsChosen reports it (asserted). Old flow: a flow record stripped of `plan_defaults` resumes with an
unmarked request (request event without `defaultsMarked`); a new flow has both fields.

Converge (2026-12-22): converged, 0 findings (FR-001..009, SC-001..005 checked); tasks.md unchanged.
