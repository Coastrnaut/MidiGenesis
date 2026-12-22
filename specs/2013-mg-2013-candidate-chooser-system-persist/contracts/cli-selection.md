# Contract: `midigenesis_ws promote` selection (MG-2013 AC-2)
- New options: `--part` (use the part-acceptance step; alone = whole candidate, as src/gui/compare_dock.cpp does), `--tracks N[,N...]` (candidate-side track numbers), `--bars FROM-TO`, `--chords`, `--sections`, `--preview-hash HASH` (apply only), `--label TEXT` (default "accept part of candidate").
- Preview (no `--apply`): prints `{operation: "accept_selection", preview_hash, summary, problems[], target}`; writes nothing.
- Apply: needs `--base TOKEN` and `--preview-hash`; refusals cand.partial.unsafe, cand.partial.preview, cand.partial.selection, ws.service.stale/locked/read_only, exit codes from `exitCodeFor`.
- Without selection options: unchanged MG-654/690 behaviour.
