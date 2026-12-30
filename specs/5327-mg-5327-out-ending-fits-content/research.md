# Research: MIDI over a project, plan or chart

- **Decision**: a project is recognised by its first bytes. **Rationale**: every project begins with a line that holds a hash of 64 digits, then
  `"format":"midigenesis.project"` (keys are sorted, src/core/project.cpp `projectTextWith`). 512 bytes hold both; the plan kept in the same line comes later.
  **Alternatives**: load the project (up to its size limit, and a damaged one wouldn't be recognised); trust the ending only (the order asks for the content).
- **Decision**: plans and charts are recognised by their ending only. **Rationale**: a chart has no mark of its own, and a plan begins with comments or `MGL 1`, which a note
  about MGL can do too. The general rule for older files is MG-5325. **Alternatives**: `mgl::classifyFile`, which lives above the core and judges whole texts.
- **Decision**: the names are judged before the command runs. **Rationale**: a long command must not end in a refusal that was known at its start.
  `export` is the exception: with several ports it makes the names itself after it has read the song; it asks before it writes.
- **Decision**: 13 commands instead of the six of the order. **Rationale**: `saveAny` and its two copies (src/cli/main.cpp) write MIDI for every ending but
  `.mgproj` in small letters, and `kick-lock` even accepts `.MGPROJ` and then writes MIDI. **Not covered**, because they write other things or refuse an existing
  file already: `chart-*` (chart text), `lanes`, `occurrences`, `part-clip`, `studio`, `midigenesis_ws`; `suggest --score-batch` names its files `*.mid` itself.
- **Checked**: no test, guide or script in the repository gives one of the 13 commands a name with one of the three endings for MIDI (search of tests/cli,
  tests/golden, tests/regression, tests/gui, tests/qt, docs/cli, docs/guides), except the refusals of MG-4755's table, whose message comes first.
