# Data model: MG-849

- **Guide config** (guide-facts): name, path, required sections, minimum facts, required codes, extra rules, extra
  mutations. Three entries: ai-composer, privacy-security, developer-architecture.
- **Finding** (guide-facts): line, class, detail; printed `ERROR <guide path>:<line> <class>: <detail>`.
- **Audit defect** (guide-audit-facts): `<F8-0N> <file> <detail>`; a check counter increments per condition.
- **Field list** (audit-fields): name `k...Fields` -> ordered list of strings, from code and from the doc tables.
- **Catalogue** (song-album-guide): commands (tool -> sub-command path -> option set), tools (name -> server,
  description), metrics (id -> "kind, category, scope s"), presets (id -> "name (a, b, c BPM)").
- **Song guide defect**: class (one of 11) and line `<CLASS> <file>:<line> <detail>`.
- **Parity case**: check, case name, old/new verdict (exit, defect count, defect digest).
