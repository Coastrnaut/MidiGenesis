# CLI contract: mg_evidence fidelity-*

Exit codes: 0 ok, 2 usage, 3 io, 5 validation, 7 refused. Every command refuses an output inside a Git working tree, and refuses existing outputs unless `--overwrite` is given (exit 7).

- `fidelity-compare --source A.mid --target B.mid [--json]` prints the categorised diff for one pair (counts c01..c16, per-level verdicts, up to three examples). Exit 0 whether or not the pair is lossless. Exit 5 when a file fails to parse; it is still printed as c01.
- `fidelity-members --definition DEF.md --out-dir DIR [--set-a MANIFEST.tsv] [--set-b-corpus CORPUS.tsv]` writes members.tsv and members.json. It refuses when the definition's sha256 is not the pinned `ef73b4f7…a5e288` (exit 5), when set A does not have exactly 400 rows (exit 5), or when a source has fewer than 200 fold-0 rows (exit 5).
  - The set A manifest format is `# id\tmgchart_path\tdialect`. A row whose chart file is missing is kept; the run turns it into category 1.
  - The set B corpus is the MG-3709 corpus.tsv, read by the header names `path`, `fold` and `source`, plus `genre` when present.
- `fidelity-run --members DIR/members.tsv --members-sha256 HEX --midigenesis EXE [--import-command 'SUBCOMMAND'] --out-dir DIR [--jobs N]` writes run.json first and then rows.tsv. Rows are byte-identical for any N.
- `fidelity-report --rows rows.tsv --run run.json --members members.json --out report.json` writes the aggregates and the verdicts.
- `--import-command` names the MG-3714 subcommand of the same binary. It is called as `EXE <subcommand> IN.mid --out OUT.mgchart`, which is MG-3714's `midigenesis chart-import FILE.mid --out SONG.mgchart`. Without the option, the import stage yields category 2 `no_midi_to_mgchart_importer`.
- Test-only options of `fidelity-members`: `--definition-sha256 HEX` (pin a synthetic definition), `--set-a-size N` and `--per-source N`. members.tsv's first line `# definition <sha> pinned|test`, and the run and report records (`definition_pinned`, `definition_sizes`), show when they were used. The run of record uses none of them.
