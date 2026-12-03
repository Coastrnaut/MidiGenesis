# MG-564 Corruption recovery: research notes

Round 3 research note. One new source (S921) informs MG-564 and two earlier sources are reused (S368, S360); all are
recorded in docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S921 | SQLite: Database File Format | 4.1 WAL File Format, 4.2 Checksum Algorithm | A journal frame is valid only when its salts match the journal header and its cumulative checksum matches; a transaction is committed by a valid commit frame, so a cut or damaged frame invalidates it and every later frame. | Reopening with a truncated or damaged journal lands on the last fully written commit, i.e. an acknowledged version, never on half-written music. | Kill a writer mid-commit (covered by MG-351, MG-558..562). | `test_fault_corruption` incompleteJournal |
| S368 (reused) | SQLite: How To Corrupt An SQLite Database File | 1.2-1.4, 2.1 | Copying or deleting files of a database in use, or mismatched journals, corrupt it. | Damage is applied to copies only; the live file is never altered while open; originals are hashed before and after. | Damaging the live song (rejected). | every slot (hash checks) |
| S360 (reused) | SQLite: Write-Ahead Logging | 1, 2.1, 3 | Commits append to the journal; readers combine the database and the journal; checkpoints fold it back. | The state a crash leaves is the database file plus a journal of committed frames, which the test reproduces by copying both while open. | | incompleteJournal |

Decisions without an external source:

- A damaged copy is "harmless" only when every stored table reads back byte-identical (sorted rows, typed values) and
  every version decodes to its saved music; an undetected difference anywhere counts as silent.
- Positions are systematic (every page at four offsets, header fields, every n-th byte) plus seeded random positions
  (seeds printed) so every run is reproducible.

Limitations:

- One changed byte per copy or a truncation; forgeries that recompute checksums are out of scope (MG-354 gates).
- No real failing media; the damage is synthetic.
