# Contract: batch outcome take index and origin (MG-2321)

`runBatchExport(items, root, db, maxConcurrent, cancel, opt)` returns one outcome per item, in item order. For item i:
- `takeIndex == i`, `originName == items[i].name`, `originSeed == items[i].request.seed`, set before any refusal,
  cancellation or failure;
- when a library entry is added, its tags include `take:<i>` and `origin:<name>` (commas as `_`);
- `<directory>/full_composition.mid` is byte-identical to the same file of `exportBundle(composeSong(items[i].request),
  &items[i].request, ..., opt)`.
Nothing else in the MG-105 contract changes.
