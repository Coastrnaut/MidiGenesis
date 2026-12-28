# Quickstart: validating MG-5284

Prerequisites: a configured `windows-msvc-ninja` tree with `mg_core_tests` and `mg_studio_tests` built through the build token.
No provider, no key, no outbound connection: every case uses the scripted stand-in.

1. Route cases: `ctest --preset agent-ninja-release -R "backlog\.mg_5284\." --timeout 900` (`api_verb_route_check` cases: facts on
   the opening line, take/settle/give back by key and call, the taken name known everywhere, the kept line and the open list, the
   give-back rule for a new song's taken file, new-song listing with the two-step mark, whole after Cancel as a guard). Expect
   `api_verb_route_check: OK (<case>)`.
2. Window cases, offscreen: `QT_QPA_PLATFORM=offscreen ctest ... -R "backlog\.mg_5284\."`. A stop in the route runs a child of
   `mg_core_tests`; a window's stop between take and store runs a child of `mg_studio_tests`. The parent then opens the song and
   checks the panel text, the file names, the record lines and that the stand-in received 0 sends; `openingWritesNothing` checks that
   the song and the answer file are byte for byte unchanged after the opening.
3. Expected: SC-001 (offered after a stop before the store, every verb and the New song window), SC-002 (held once after a stop
   after the store, also after a failed mark and an edit), SC-003 (applied with one press of Apply, nothing kept or taken at the
   opening), SC-004 (Cancel and "Put aside", order after the check), SC-005 (no text or path in calls.jsonl).
4. Plants (patches in C:/GIT/MidiGenesis-tmp/spec-handover/mg-5284/): skip the chart check, skip the base revision, settle before the
   store, skip the resolve, ignore the song-stored mark, leave Cancel unmarked. Each turns its own case red with its own failure.
