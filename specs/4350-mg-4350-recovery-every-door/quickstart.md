# Quickstart: MG-4350

Build (after the lead's go), from slot-7:

    cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=6 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_studio_tests

Run:

    cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "test_mg4350|test_studio_recovery|test_mg4049"

Expected: backlog.mg4350.ac01 to ac14 pass (see contracts/doors.md). On the code before the feature startScreenRecent and
draftBranchClose fail with the messages in the test; newSongWay passed there in its first form, and its present form has only
the planted fault as its red proof. On the code before the repair of 2026-12-23 crashOnDraft, exportNotWritten and
updatedSongDraftClose fail; the other new cases pass and have a planted fault each.
Planted faults (patches in C:/GIT/MidiGenesis-tmp/spec-handover/, never committed): the question installed only with
`--workspace` -> startScreenRecent fails; no emit of `workspaceAttached()` -> newSongWay fails; `attachImpl` always on
main -> draftBranchClose fails; `NEWEST` (the branch of the newest checkpoint, the rejected rule) ->
outsideCheckpointStaysMain fails. Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/slot7/4350/.

Planted faults of the repair (planted-4350-*.patch in the same folder; logs in C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/):

| Patch | Fault | Fails |
|---|---|---|
| no-start-mark | no start mark at a branch change | crashOnDraft |
| export-ends-open | a failed Export ends the open | exportNotWritten (and test_studio_recovery) |
| export-silent | the window doesn't say that nothing was exported | exportNotWritten |
| no-old-close | a song without a remembered branch always opens on main | updatedSongDraftClose |
| any-close | every newest close names the branch, also one without the window's drafts | updatedSongRealStop |
| recover-read-only | Recover answers like Open read-only | recoverThroughRecent, crashOnDraft |
| plan-text-lost | the plan text isn't put into the editor after the open | recoverThroughRecent, planTextAfterRecover, draftBranchClose, updatedSongDraftClose |
| recovery-first | the recovery question comes before the one about the unsaved song | unsavedSongFirst |
| no-after-steps | the after-open steps don't run (as before the feature) | newSongWay (both ways); a song from the start screen takes the steps by a direct call, so it stays green |
| no-direct-steps | the direct call of the after-open steps is gone | recoverThroughRecent, planTextAfterRecover, draftBranchClose, updatedSongDraftClose, exportNotWritten |
| outside-version-silent | a version newer than the close doesn't count | outsideVersionSameBranch |
