# Data model: E48 (MG-804)

- **StatementVerdict**: id, song, class, construction label, part labels, flagged, not_checkable.
- **Stage1**: recall {k, n, rate}, false_flag {k, n, rate}, not_checkable_share {k, n}, passes.
- **ArmRate**: arm (stored, mock_faithful, mock_planted, critic), items, statements, contradicted, unsupported,
  not_checkable, rate = (contradicted + unsupported) / checkable statements, per_item rows; model and date for stored.
- **SplitterRecall**: cited facts n, matched k, rate.
- **SongConsistency**: song, pairs, unchanged, flips, repeat_identical.
