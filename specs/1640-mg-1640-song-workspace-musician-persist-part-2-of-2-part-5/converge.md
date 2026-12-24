# Outside converge: MG-1640

- date 2026-12-24
- commit 8d6b3e0d23
- batch groups-1378-g7 (outside converge, decision 446 A3, 5b)
- outcome gaps (10)

The feature is the core function `revertVersion(DocumentBridge&, baseToken, version, caller)`
(include/midigenesis/pianoroll/version_revert.h:36, src/pianoroll/version_revert.cpp). grep over src/ and include/: it has
no caller outside its own file. The spec puts the studio "Revert this version" command and the CLI form out of scope
(spec.md:130-132, "the GUI split MG-1640-gui"); the studio still refuses track/passage undo for workspace songs. So no
CLI command, MCP tool or studio window action reaches it: every behavioural item is "not reached".
Gate test: backlog.cap_0229.ac05_revert_older_edit_keeps_later (tests/core_standalone/version_revert_check.cpp, tier_gate,
Passed in join-r1-product.log); neighbours backlog.cap_0204.ac04_scoped_undo_keeps_independent_changes and
core.workspace_service_standalone (tier_gate, Passed).

| Item | (a) caller from entry point | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 revert one version by id | not reached (revertVersion, no product caller) | backlog.cap_0229.ac05_...; tier_gate; Passed | "there is no version X" (version_revert.cpp:79) | yes (not reached) |
| FR-002 notes and settings back to pre-version state | not reached | backlog.cap_0229.ac05_... part 1; tier_gate; Passed | n/a | yes (not reached) |
| FR-003 one new version, by the person, "Revert version N" | not reached (label :115, User only :71) | backlog.cap_0229.ac05_...; tier_gate; Passed | "Revert version N" | yes (not reached) |
| FR-004 overlap with later versions refused, listed | not reached (:120-121 pianoroll.undo_conflict -> conflict code) | backlog.cap_0229.ac05_... part 2; tier_gate; Passed | conflict message | yes (not reached) |
| FR-005 other song parts / locks refused | not reached (:111-112 unsupported part, :123-129 locks) | backlog.cap_0229.ac05_... part 2; tier_gate; Passed | "the revert would change material inside ..." | yes (not reached) |
| FR-006 first version / off the branch line refused | not reached (:83, :85, :104) | backlog.cap_0229.ac05_... part 2; tier_gate; Passed | "version N is the first one; nothing is before it" | yes (not reached) |
| FR-007 no network/provider, never edits a stored version | n/a (constraint; core file has no network code; stores through DocumentBridge::edit) | backlog.cap_0229.ac05_... (hashes unchanged); tier_gate; Passed | n/a | no |
| SC-001 planted three-version song | not reached | backlog.cap_0229.ac05_...; Passed | n/a | yes (not reached) |
| SC-002 overlap refused, >= 1 overlap, 0 versions | not reached | backlog.cap_0229.ac05_...; Passed | n/a | yes (not reached) |
| SC-003 refusals add 0 versions | not reached | backlog.cap_0229.ac05_...; Passed | n/a | yes (not reached) |
| SC-004 hashes kept | not reached | backlog.cap_0229.ac05_...; Passed | n/a | yes (not reached) |

## Gaps
FR-001..FR-006 and SC-001..SC-004 (10): the revert is proven in the core test only; no person can run it. The product
reach is the separate MG-1640-gui split named in the spec. Task T008 appended.
