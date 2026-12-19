# Data model: Translation fidelity test set

All files are written in an out-dir outside every Git working tree. TSV is LF-terminated, and its header is a `# ` comment line.

- **members.tsv**: `# set\tid\tpath\tsha256\tsource\tdialect\tgenre`. Set A rows carry source `factory` and a dialect. Set B rows carry `lakh` or `giga` and a genre. Rows are sorted by set, then by draw order.
- **members.json**: schema `mg.fidelity.members.v1`, holding the definition sha256, per-set counts, the sha256 of members.tsv, and the corpus sha256 for set B.
- **run.json**: schema `mg.fidelity.run.v1`, holding the binary path, binary sha256, `--version` text, definition sha256 and members sha256. It is written before the first round trip.
- **rows.tsv**: `# set\tid\tstage_reached\tlossless\tnote_ok\ttrack_ok\tmeta_ok\tc01..c16\texamples`. The examples column holds up to three `cNN@tick:part:numbers` items.
- **report.json**: schema `mg.fidelity.report.v1`. Per set: n, completed, lossless_end_to_end, lossless_conditional, shares, Wilson lower bounds, threshold, verdict, per-category file and item counts, and per-level failure counts. Set B adds descriptive breakdowns by source and genre. It also carries the hashes of the definition, members, run and rows. It never contains a path or a per-song row.
