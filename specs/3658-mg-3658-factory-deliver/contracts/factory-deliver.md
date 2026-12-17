# Contract: factory deliver

```
midigenesis factory deliver SONGDIR --album DIR [--idea TEXT] [--author AUTHOR]
        [--index FILE [--index-root DIR] [--label TEXT] [--workflow TEXT] [--model TEXT] [--arm TEXT]]
        [--prints FILE] [--json]
```

Exit 0 delivered or unchanged; 5 refused (factory.deliver.held, factory.record_mismatch, factory.event_chain_broken,
factory.folder_foreign, factory.prints.duplicate); 2 usage; 3 file problem (factory.io, factory.index.bad,
factory.holdout_path). Output (`--json`): the delivery record plus `state` delivered|unchanged.
