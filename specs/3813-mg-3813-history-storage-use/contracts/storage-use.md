# Contract: storage use list (MG-3813)

- `storageConsumers(const StorageReport&)`: pure; ranked as in data-model.md.
- `largestVersions(const StorageReport&, std::size_t limit)`: pure; ranked as in data-model.md.
- Window Tools > Storage and cleanup, list `storageUse` ("What uses the space, largest first"), read only, in this order:
  1. one line per kind: "<musician name>: <size> (<share>%), <n> items";
  2. up to five lines "Version <number> added <size>";
  3. "Song file on disk: <size>";
  4. "Backups on disk: <size> in <n> backup(s)", with "; <k> cannot be read" when k > 0, "Backups: none", or "Backups: their
     folder cannot be read (<code>)".
- Statement `storagePermanent`, above the candidates, always visible: "Removing a candidate is permanent. Undo and Restore
  version cannot bring it back."
- Preview result ends with "Removal cannot be undone."; the button is "Remove previewed permanently"; the question keeps
  "This cannot be undone."; after a removal the status says "Removed permanently".
