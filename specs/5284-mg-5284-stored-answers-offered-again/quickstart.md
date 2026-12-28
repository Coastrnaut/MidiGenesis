# Quickstart: validating MG-5284

Prerequisites: a configured `windows-msvc-ninja` tree with `mg_core_tests` and `mg_studio_tests` built through the build token.
No provider, no key, no outbound connection: every case uses the scripted stand-in.

1. Route cases: `ctest --preset agent-ninja-release -R "backlog\.mg_5284\." --timeout 900` (`api_verb_route_check` cases: facts on
   the opening line, take/settle/give back, resolve against a candidate and against the head chart, new-song listing, whole after
   Cancel). Expect `api_verb_route_check: OK (<case>)`.
2. Window cases, offscreen: `QT_QPA_PLATFORM=offscreen ctest ... -R "test_mg5284_"`. Each stop case runs a child of the test binary
   that ends itself at the planted point; the parent then opens the song and checks the panel text, the file names and that the
   stand-in received 0 sends.
3. Expected: SC-001 (offered after a stop before the store, every verb and the New song window), SC-002 (held once after a stop
   after the store), SC-003 (applied with the same presses), SC-004 (Discard, order), SC-005 (no text or path in calls.jsonl).
4. Plants (patches in C:/GIT/MidiGenesis-tmp/spec-handover/mg-5284/): settle before the store; skip the resolve; drop the facts;
   leave Discard unmarked. Each turns its own case red with its own failure.
