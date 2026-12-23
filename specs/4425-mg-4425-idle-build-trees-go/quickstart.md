# Quickstart: MG-4425

1. See what could go (changes nothing): `cmake -DACTION=builds -P cmake/agent_slot.cmake`. Every line has a reason
   ([contract](contracts/builds-command.md)).
2. Remove these trees: `cmake -DACTION=builds -DDELETE=ON -P cmake/agent_slot.cmake`. The last line gives the GB.
3. A folder that should go is kept because of a changed file: commit or put back the file named in the line, then repeat.

Test on made-up folders (no build needed):

`cmake -DROOT=<checkout> -DWORK=<empty folder> -P tests/r6/agent_slot/slot_builds_test.cmake` ends with
`r6_agent_slot_builds: OK`. In CTest: `ctest -R "^governance\.(r6_agent_slot_|build_token)"`.
