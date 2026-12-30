# Contract: places that create a branch without a first version

The check fails when a file isn't listed, a count differs or a listed file has no such place.

| File in src | Calls | Reason |
|---|---|---|
| workspace/service.cpp | 2 | the functions themselves |
| workspace/writer_queue.cpp | 2 | hands the call on |
| workspace/commands.cpp | 1 | the person asked for a branch |
| cli/studio/studio_branch.cpp | 2 | the person asked for a branch, or for one at a named version |
| workspace/favourite_branch.cpp | 1 | a branch at a stored version |
| orchestration/approval_inbox.cpp | 1 | a branch at a stored version (a recovered candidate) |
| workspace/album_store.cpp | 1 | an empty song of an album, which the person asked for |
| cli/studio/studio_song.cpp | 1 | the place of a paid run, before its first request |
| orchestration/sentence_song.cpp | 1 | the place of a paid run, before its first request |
| cli/studio/studio_auto.cpp | 2 | 1: the place of a run, before its work. 1: automatic revision, two steps, MG-4684 |
| composer/autonomous_album.cpp | 1 | the place of a run, before its work |
| cli/studio/studio_script.cpp | 1 | the place of a script, before its lines |
| mcp/workspace.cpp | 1 | a song in memory, not stored |
| arrange/template_alternative.cpp | 1 | two steps, MG-4684 |
| orchestration/candidates/reimport_candidate.cpp | 1 | two steps, MG-4684 |

Order in cli/studio/studio_song.cpp: the draft stands before the first `planner.begin(`.
