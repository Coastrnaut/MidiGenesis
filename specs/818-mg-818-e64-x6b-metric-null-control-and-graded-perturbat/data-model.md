# Data model: MG-818

- **Values**: metric id -> value or null (from `analyze --all`, report.metrics[].value; `unknown` true -> null).
- **Null cell**: `{song, status, moved_project[], moved_smf[], format_loss[]}`.
- **Perturbation cell**: `{song, kind, strength, status: observed|excluded:<reason>|writer_moved|not_applicable,
  notes_changed, moved[], change{metric: delta|null}}`.
- **perturbations.json**: `{kinds: {kind: {strengths[], expected[]}}, seed_base: 20261203, cells[]}`.
- **Result**: `outcome`, `primary {metric, estimate, moved_metrics[{metric, songs[]}], invalid_until_fixed[],
  n_songs, mde: "not_applicable: ..."}`, `secondary {graded[{kind, metric, monotone_share, spearman, n}],
  unexpected{kind: [{metric, songs}]}, format_loss{metric: songs}}`, `coverage[]`.
