# Edit-path inventory (MG-336)

Every production path that changes a song, the entry point it uses and the workspace service operation it ends in.
There is one authority: `WorkspaceService` (src/workspace/service.cpp) with its single compare-and-commit path (ADR
R3-0001, ADR 0008). Checked by `mg_repo_check edit-paths` (CTest `governance.edit_paths`): every entry file exists
and contains its symbol, every service operation is a service write, and every change kind of the service appears in
the Kind column. Version, branch and checkpoint records are written only by the service and the storage
implementations (architecture rule `workspace-writes-service-only`); workspace databases are opened only by the
storage adapter, the studio document and the workspace command line (`workspace-open-hosts-only`).

| Kind | Edit path | Entry file | Entry symbol | Service operation | Actor |
|---|---|---|---|---|---|
| manual_edit | Studio note edit (one version per gesture) | src/workspace/document_bridge.cpp | DocumentBridge::edit | commit | user |
| lock_change | Studio lock or unlock (an edit that changes the lock summary) | src/workspace/document_bridge.cpp | ChangeKind::LockChange | commit | user |
| mgl_compile | MGL editor compile (plan attached) | src/workspace/plan_bridge.cpp | compilePlan | commit | user |
| undo | Studio undo (appends a version equal to the target) | src/workspace/document_bridge.cpp | DocumentBridge::undo | restore | user |
| redo | Studio redo | src/workspace/document_bridge.cpp | DocumentBridge::redo | restore | user |
| restore | Restore an earlier version as a new version from the studio (MG-386; restore decision recorded) | src/workspace/document_bridge.cpp | DocumentBridge::restoreTo | commit | user |
| restore | Restore a version (shared command revision.restore) | src/workspace/commands.cpp | revision.restore | restore | bound by host |
| agent_patch | Workbench preview saved as a candidate on a draft branch | src/workspace/workbench_bridge.cpp | saveCandidate | commit | agent:workbench |
| agent_patch | Composer session proposal saved as a candidate | src/gui/composer_session.cpp | ws::saveCandidate | commit | agent:composer |
| agent_patch | Assistant proposal over local MCP (song.propose) | src/mcp/tools/song_workspace_tools.cpp | ws::saveCandidate | commit | agent:assistant |
| approval | Studio approval of a session proposal (origin branch checked, MG-382) | src/workspace/document_bridge.cpp | DocumentBridge::approve | commit | user |
| approval | Studio acceptance of a stored candidate (origin branch checked, MG-382) | src/workspace/workbench_bridge.cpp | acceptStoredCandidate | commit | user |
| merge | Selective merge committed by the person (MG-384; conflicts resolved first, MG-385) | src/workspace/document_bridge.cpp | DocumentBridge::merge | commit | user |
| merge | Merge (shared command change.commit with merge parents) | src/workspace/commands.cpp | mergeParents | commit | bound by host |
| constraints | Constraint edit (shared command change.commit) | src/workspace/commands.cpp | withConstraints | commit | bound by host |
| manual_edit | Command-line request (midigenesis_ws command) | src/cli_ws/ws_cli.cpp | executeCommand | commit | user |
| manual_edit | Assistant read and write requests over MCP | src/mcp/tools/song_workspace_tools.cpp | ws::executeCommand | commit | agent:assistant |
| manual_edit | Legacy import into a new workspace | src/workspace/legacy_import.cpp | importLegacy | commit | user |
| checkpoint | Draft bundle and session record saved with a checkpoint | src/workspace/plan_bridge.cpp | saveDraft | checkpoint | user |
| branch | Branch creation (shared command branch.create) | src/workspace/commands.cpp | branch.create | createBranch | bound by host |
| branch | Recovery branch for an imported journal | src/workspace/legacy_import.cpp | kRecoveredBranchName | createBranch | user |
| branch | Alternative from a named version (MG-381) | src/workspace/service.cpp | createBranchFromVersion | createBranch | user |
| workspace | New workspace (midigenesis_ws create and import) | src/cli_ws/ws_cli.cpp | WorkspaceService::create | create | user |
| merge | Acceptance of a staged candidate promotion (MG-388; candidate as second parent, promote decision) | src/workspace/document_bridge.cpp | DocumentBridge::promote | commit | user |
| branch | Candidate promotion to a named alternative (MG-388; branch, name, promote decision and record in one save) | src/workspace/service.cpp | promoteCandidate | promoteCandidate | user |
| approval | Selective acceptance of part of a candidate (MG-508; tracks and bars, exact previewed version, approve decision, no merge parent) | src/workspace/document_bridge.cpp | DocumentBridge::acceptPartial | commit | user |
| branch | Keep the selected compared candidate as a named alternative (MG-507; selection verified, receipt proves main unchanged) | src/orchestration/candidates/candidate_branch.cpp | keepAsAlternative | promoteCandidate | user |
| branch | Explicit cleanup of unreferenced assistant candidates (MG-389; previewed plan, confirmation code, one save, history.cleanup record) | src/workspace/service.cpp | cleanupCandidates | cleanupCandidates | user |
| any | Studio commands of the song store program (midigenesis_ws studio; the host opens the song under its lock, the command commits through the service) | src/cli_ws/studio_host.cpp | openExistingWorkspaceDirectory | commit | user |
| any | Serialized execution of the above on the writer thread | src/workspace/writer_queue.cpp | WriterQueue::enqueue | commit | as submitted |

Not edit paths: the MG-382 branch switch (StudioDocument::switchBranch, resolveSwitchTarget) writes nothing itself; it
stores the pending edit through the autosave commit above and dirty drafts through the checkpoint path before it follows
the target branch. Readers of published snapshots: the piano roll and timeline read models, the library index
(MG-334), health (MG-335), exports and the MG-105 file library.
