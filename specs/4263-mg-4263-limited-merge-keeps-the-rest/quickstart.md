# Quickstart: MG-4263 (after the build; no build while a gate runs)

1. Build `midigenesis_ws mg_core_tests mg_studio_tests` (agent preset, -j 5, build token).
2. `ctest --preset agent-ninja-release -R "^(backlog\.mg4263\..*|core\.r6_studio_branch|gui\.merge\..*|backlog\.mg4159\..*)$"`.
3. By hand (research's case, MidiGenesis-tmp/research-r/u51/m3.py): a draft changes a note on track 1 and on track 2;
   `studio branch merge --track 1` names track 2 in `left_out` and `partial: true`; a full merge then takes the track 2
   change only. On a workspace made by the old program, the full merge lists the track 2 change in `earlier_partial`.
