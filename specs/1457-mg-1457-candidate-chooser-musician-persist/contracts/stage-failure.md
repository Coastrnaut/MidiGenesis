# Contract: stage failure salvage (MG-1457)
- Off (default): `runFullSongWorkflow` returns the same error as before for any stage failure.
- On: a failure after the plan stage returns `Result<FullSongReport>` ok with `stageFailure` set; kept drafts exist unchanged; main unchanged; no review stage; no further provider call.
- Plan-stage failure: error in both modes.
