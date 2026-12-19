# Contract: branch from a favourite

`ws::branchFromFavourite(WorkspaceService&, SessionView& view, const transport::TransportState& playback,
std::string_view versionName, std::string branchName, const Actor& caller)`

- Creates an Alternative branch whose head is the named version (`createBranchFromVersion`); on success `view` names the
  new branch (name and id) and the result returns the branch and view.
- `playback` is only read (the snapshot's owner, key, position and state are reported back unchanged).
- Errors: those of `createBranchFromVersion` (`ws.version.unknown`, `ws.version.content`, `ws.service.name`,
  `ws.service.read_only`, ...). On error `view` is unchanged and nothing is written.

Test: `backlog.cap_0223.ac05_branch_create_keeps_playing_take` prints `favourite_branch_check: OK`.
