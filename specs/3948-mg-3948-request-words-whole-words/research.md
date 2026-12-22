# Research: MG-3948

## How a new request is told from a stored one

- Decision: an argument whose default is the earlier reading; new entry points pass the newest.
- Rationale: the same pattern as the key and tempo grammars and as `newBrief` (MG-3385). A forgotten caller keeps old results.
- Alternatives: change the default and pin the old callers (a forgotten one would silently change stored work); a global setting (hidden state).

## How a stored brief says how it is read

- Decision: an optional whole number `reading` in the brief, written only when the readings differ.
- Rationale: briefs are hashed and strictly parsed; an extra field in every new brief would change all hashes and make them unreadable for
  the version before. Written only when needed, it touches the few briefs concerned.
- Alternatives: a new schema id (every reader and stored draft would need a migration); the date of the file (not reliable).

## Which joined forms count

- Decision: the short list of FR-002. The words are musical terms that name the part.
- Alternatives: stemming (reads "leading" as "lead" again); no joined forms (loses "bassline").

## Which readers are left alone

- `src/evolution/comparative_benchmark.cpp` and `lab_commands.cpp`: recorded experiments, they must reproduce.
- `src/analysis/adherence/brief_parse.cpp`: a versioned measure; a change there is a new measure version and needs its own id.
- `src/ai/ai.cpp planEngineCatalog`: uses the genre only.
