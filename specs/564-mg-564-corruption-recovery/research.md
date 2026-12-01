# Research: MG-564 Corruption recovery

Sources: S921 (SQLite file format: the write-ahead log, new), S368 (SQLite: how to corrupt a database file, reused),
S360 (SQLite WAL, reused). Notes in docs/round3/research/mg-564-corruption-recovery.md.

## R1 What the engine detects and what it does not
- Decision: verdict = open checks + integrity_check + foreign_key_check + blob re-hash + graph check + decode of every
  version; harmless only when every table is byte-identical.
- Rationale: structural checks find damaged b-tree pages but not a changed byte inside an ordinary text value; content
  hashes (blobs, version records) cover music. The full-table oracle exposes any gap honestly.
- Alternatives: integrity_check only (rejected: blind to row content).

## R2 Interrupted journal
- Decision: copy the song file and journal while open; cut the journal at every frame boundary and mid-frame; damage
  single frames.
- Rationale (S921): a frame is valid only when its salts match the header and its cumulative checksum matches; a commit
  needs a valid commit frame, so a cut or damaged frame invalidates it and everything after it. Recovery must therefore
  land on the last fully written commit, which is an acknowledged version.
- Alternatives: killing a process mid-commit (covered by MG-351 and MG-558..562).

## R3 Damage only copies
- Decision (S368): never alter the live file while it is open; operate on copies taken from a closed (or deliberately
  open-for-journal) state, hash originals before and after.
