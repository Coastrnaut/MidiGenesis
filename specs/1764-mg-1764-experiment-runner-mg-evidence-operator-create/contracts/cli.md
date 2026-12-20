# Contract: kit run and kit replay cell workspaces (MG-1764)

## kit run (unchanged usage)

`mg_evidence kit run --plan FILE --run-dir DIR [--environment FILE] [--studio EXE] [--resume]`

For each cell that enters its operation, in this order:

1. remove `DIR/work/<cell id>/` if present; create it and `DIR/work/<cell id>/cache/`. Failure: the cell's terminal line
   is `failed` with code `evidence.kit.cell_workspace`; the operation does not run.
2. append the `started` line with `workspace`, `cache`, `workspace_listing_sha256` (data-model.md).
3. run the operation with `workDir` = the cell folder and `cacheDir` = its cache.
4. remove the cell folder; append the terminal line.

Exit codes unchanged.

## kit replay (unchanged usage)

`mg_evidence kit replay --run-dir DIR --out DIR2 [--studio EXE]`

Each recorded receipt fed to a cell must hold `attempt_id` = the cell id and `seq` = the cited sequence. Otherwise the
cell's row is `refused: receipt of another cell <file>` (or `refused: receipt sequence <file>`), its operation does not
run, and `refused_receipts` counts it. Exit 0. Replayed cells run in `DIR2/work/<cell id>/` with `cache/`, removed after.
