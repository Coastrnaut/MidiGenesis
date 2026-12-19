# Contract: `mg_evidence groove-reference` (MG-3708)

```text
mg_evidence groove-reference list --info INFO.csv --out LIST.tsv --counts COUNTS.json [--json]
mg_evidence groove-reference stats --groove-list LIST.tsv --groove-counts COUNTS.json --groove-table GROOVE.tsv
        --funk-table FUNK.tsv --drum-map MAP.tsv --research RESEARCH.md --zip ZIP --funk-status STATUS.tsv
        --window-bars N --out STATS.json [--json]
```

- list: reads info.csv (header row with columns drummer, session, style, beat_type, midi_filename); writes LIST.tsv
  lines `FILE<TAB>drummer<TAB>style` (FILE = midi_filename resolved from the info.csv folder, written relative to
  the list's own folder) for beat files of funk, soul, hiphop and rock whose session does not
  contain `eval_session`, in info.csv order; writes COUNTS.json (canonical). Missing column or bad CSV:
  `evidence.validation.groove_info` (exit 5); unreadable file: exit 3.
- stats: reads both tables (part-mode header required, else exit 5 `evidence.validation.groove_table`), joins Groove
  rows to the list by the `file` cell, reopens each listed file (relative to LIST's folder) for the descriptive
  statistics with the same map and windows, hashes RESEARCH, ZIP, MAP and STATUS, and writes STATS.json
  (contracts/groove-statistics-file.md). Refuses to overwrite an existing STATS.json (exit 7).
- Both are offline; neither writes anything else.
