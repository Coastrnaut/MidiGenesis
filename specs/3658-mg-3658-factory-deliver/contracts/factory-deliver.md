# Contract: factory deliver

```
midigenesis factory deliver SONGDIR --album DIR --run RUNDIR [--idea TEXT] [--author AUTHOR]
        [--index FILE [--index-root DIR] [--label TEXT] [--workflow TEXT] [--model TEXT] [--arm TEXT]]
        [--prints FILE] [--prompt FILE] [--json]
```

Exit 0 delivered or unchanged; 5 refused (factory.deliver.held, the MG-3659 record codes factory.record_mismatch,
factory.record_unrecorded, factory.record_chain, factory.record_missing, factory.folder_foreign, factory.prints.duplicate, factory.deliver.outside_run, factory.deliver.out_repo;
`--prompt` whose sha256 is not the post's `pin:prompt` is factory.record_mismatch); 2 usage; 3 file problem (factory.io, factory.index.bad,
factory.holdout_path). Output (`--json`): the delivery record plus `state` delivered|unchanged.

The delivery is recorded as one MG-3659 `state` event (value `delivered`, reasons [], data.attempt, data.delivered {folder,
version, files {name: sha256}, index_row, prints}) with an empty `files` list, appended through the MG-3659 record API.

Owner decision 208: SONGDIR, the album, the index and the print store must lie inside RUNDIR (the arm's run folder) and
never in a `MidiGenesis-out` folder; pushing to the out repository stays outside the app (decision 202).
