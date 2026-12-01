# Data model: MG-450

Table `prompt_history` (migration 0008, STRICT):

| Column | Type | Rule |
|---|---|---|
| seq | INTEGER PRIMARY KEY | assigned by the store |
| branch_id | TEXT | REFERENCES branches(id) ON DELETE RESTRICT, NOT NULL |
| revision_id | TEXT | REFERENCES revisions(id) ON DELETE RESTRICT, NOT NULL (branch head when recorded) |
| source | TEXT | IN ('plan', 'quick_start', 'reuse') |
| prompt_text | TEXT | <= 16384 bytes (the brief description) |
| brief_json | TEXT | <= 65536 bytes (canonical mg.composer.brief/1) |
| created_at | TEXT | 24-character UTC time |
| erased_at | TEXT | NULL or 24-character UTC time; when set, prompt_text = '' and brief_json = '' |

Index `prompt_history_created (created_at)`.

`PromptRecord` (store port) mirrors the row. Bound: 5,000 entries per workspace (core check before insert).

`PromptEntry` (composer): seq, source, branch, revision, createdAt, erasedAt?, brief? (parsed; nullopt when erased or
unreadable), readable flag.
