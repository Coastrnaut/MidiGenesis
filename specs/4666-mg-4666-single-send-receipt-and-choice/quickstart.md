# Quickstart: check MG-4666

Only with the scripted provider. No key, no real program, Qt offscreen, through the wrappers for builds and tests.

1. Build `mg_core_tests` and the window tests.
2. `ctest -R "^(core\.api_verb_route|test_uncertain_request_choice)$"`: green.
3. Tests of the touched areas: the notice (`test_api_verb_route`), the AI panel, the guide's check, the UI inventory.
4. Each planted fault A to G of the spec, one at a time: the test named there is red, and green again without it. Written as patches; run only after the yes that the project's rules ask for.

Expected with a request that was stopped after its send (0.0420 USD held):

| Step | Seen | Record | Journals |
|---|---|---|---|
| open the song | notice with "Decide…" | unchanged | unchanged |
| close the record | "No requests with no known outcome." | one line more | unchanged |
| open the song again | no notice | unchanged | unchanged |
| instead: ask again and send | the panel's line, then the answer | link, open and closing line | one more reservation, booked |
