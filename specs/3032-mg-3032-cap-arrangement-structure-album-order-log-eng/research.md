# Research: MG-3032

## R1 Where the names are
- Decision: `album_budget` evaluation `split[].track`; `album_track` evaluation `track`, `branch`; `album_stop` evaluation `run`, `branch`, `track_branches` (AlbumRun::toJson, src/composer/autonomous_album.cpp).
- Rationale: these are the records the loop writes for every run.

## R2 Chain check
- Decision: `verifyDecisionChain` over the run's records as read (album_loop_common.h `records(run)`).
- Alternatives: the CLI `auto log --album-run` (already covered by MG-1137's cli.auto_log_album_run; in-process planted copies are simpler and need no store edits).

## R3 Planted logs
- Decision: in-memory copies changed four ways (stop run + 1, one track id, one removal, one swap); the stored log is untouched (as in log_chain_check.cpp).
