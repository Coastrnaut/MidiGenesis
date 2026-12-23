# Converge: MG-4339 a connected assistant gets nothing of a marked song

Read at af83ffc220, stage 1. **Nothing is built and no test has run**: the files pass the compiler's syntax check, one by one. So no row says "passed";
a row says where the code and the test that will show it are, or names the gap. The patches of the planted faults are
`C:/GIT/MidiGenesis-tmp/spec-handover/planted-4303-*.patch` (MG-4303, contracts/route-tests.md).

| Item | Code | Test | State |
|---|---|---|---|
| FR-001, US1/AC1, US1/AC2, SC-002 | src/mcp/protocol/server.cpp:299, src/mcp/protocol/server.cpp:343, src/mcp/protocol/server.cpp:231 | `private.route.r12_song`, `private.route.r12_song_states` | in the code; not run |
| FR-002, US2/AC1 to AC3 | src/mcp/workspace.cpp:200, src/mcp/workspace.cpp:234, src/mcp/workspace.cpp:167 | `private.route.r12_files` | in the code; not run |
| FR-003 | src/mcp/protocol/server.cpp:307, include/midigenesis/ai/private_gate.h:58 | `private.route.r12_song` | in the code; not run |
| FR-004 | src/mcp/protocol/server.cpp:293 | `private.route.r12_song` (runs through the server's own list) | in the code; not run |
| FR-005 | src/mcp/protocol/server.cpp:349 | `private.route.r12_song` | in the code; not run |
| FR-006, US1/AC3 | answers aren't touched without a mark | `private.route.r12_song`; the existing `mcp.*` tests | in the code; not run |
| SC-001 | as FR-001 | `private.route.r12_song` | in the code; not run |
| SC-003 | patches `route-r12-song`, `route-r12-late`, `route-r12-files`, `route-r12-list` | each patch names its test | written; not applied to a build |

## Gaps

- Found at the merge of integ/big-gate: MG-3953 lists the song with its title in `workspace.list_projects` of the song server, a tool that counted as one without song content. It is refused there now (src/mcp/protocol/server.cpp:346); the test asks for it and patch `route-r12-list` takes the rule out again.
- Songs that an assistant makes in its own session live in memory only and can't be marked by a person; they aren't checked.
- A session with an opened file that became private is refused as a whole; the fixed pages about MidiGenesis stay readable.
