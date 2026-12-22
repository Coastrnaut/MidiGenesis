# Research: MG-1955

## R1 How the registry song tools read a branch
- Decision: the bridge sets `branch` in the input of `song.read` and `song.history` to the bound branch (only when it
  is not main); the offered schema is unchanged (branch is not offered).
- Rationale: both tools already take an optional `branch` (default main) and read any branch through `snapshot.read`
  (MG-2057). Setting it in the bridge keeps the model from choosing.

## R2 Song-bound tools under a draft
- Decision: not offered under a draft binding.
- Rationale: they set `project_id` and read the workspace's main head; they have no branch input. Withholding them is
  the only way to guarantee no main read (FR-007).

## R3 One shared rule
- Decision: `boundSongVersion` returns branch, revision id, token and an `orch::SnapshotPtr`; both the core route
  (snapshot) and the registry route (branch, guard token) take their values from it; `withReadNote` stamps results of
  both routes.
- Alternatives: per-route reads (rejected: two reads may see different heads).

## R4 Guard code
- Decision: `mcp.roletools.draft_changed` for a draft binding; `mcp.roletools.main_changed` unchanged for main.
