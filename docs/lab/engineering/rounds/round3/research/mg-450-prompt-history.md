# MG-450 Prompt history: research notes

Round 3 research note. Two new sources (S804, S805) and one registered source (S534) inform MG-450; all are recorded in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S804 | ICO, Right to erasure (UK GDPR guidance) | When does the right apply; backups | Erasure covers live systems and backups, but backup copies may remain until overwritten if put beyond use, and people must be told what happens to them. | Erase the prompt's words from the live workspace at once and tell the musician that backups, exports and earlier saved drafts may keep copies. | Rewrite backups; delete silently. | `core.composer_history` erase notice; `test_prompt_history_sqlite` byte scan |
| S805 | SQLite, SQL expressions: LIKE | Section 5 | LIKE folds case only for ASCII by default; % and _ are wildcards unless escaped. | One ASCII case-insensitive substring rule in the core so both stores agree. | SQL LIKE in the store; full-text index. | `core.composer_history` search oracle |
| S534 | SQLite, PRAGMA secure_delete | secure_delete | Deleted content is overwritten with zeros. | The SQLite store overwrites the entry's text in place and relies on secure_delete for freed pages. | Plain UPDATE (old bytes may remain in free pages). | `test_prompt_history_sqlite` byte scan |

Decisions without an external source:

- The history is a separate table (migration 0008) because checkpoint drafts and events are immutable and cannot be
  erased; the brief's earlier copies in drafts are disclosed, not rewritten.
- Recording happens after the MG-447 brief save and before the request is handed on; a failed record stops the start.

Limitations:

- S804 is a design reference about personal data practice, not a compliance claim for MidiGenesis.
- Copies of a deleted prompt can remain in checkpoint drafts, backups and archives made earlier (disclosed to the musician).
