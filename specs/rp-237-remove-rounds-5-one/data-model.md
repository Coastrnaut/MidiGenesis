# Data model: RP-237

- **Move row** (`move-table.tsv`): path; rp189_class; doc_readers, eng_doc_readers, code_readers, spec_readers,
  ledger_readers, manifest_readers (whole numbers); verdict (one of "can move", "blocked: engineering doc readers",
  "stays"); reasons (semicolon list, empty for "can move"); proposed_path (empty when verdict is "stays").
- **README draft**: purpose; how to find a record by its old path; groups kept elsewhere, each with count and reason.
