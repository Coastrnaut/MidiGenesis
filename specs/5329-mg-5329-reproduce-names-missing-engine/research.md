# Research: MG-5329

## D1 Why the right answer never comes

- **Finding**: the export writes `deterministic: false` when a request is missing, when an engine is AI or mock, and when an engine is
  not in the catalogue. `reproduce` turns each `false` into the AI sentence before it asks anything else.
- **Decision**: ask for the reasons themselves, and the mark last.
- **Alternatives**: write the reason into the export. Rejected: files that exist would keep the wrong answer.

## D2 Then or now

- **Finding**: `missingAssets` says what was missing at the export. The person asks whether the song can be made here and now.
- **Decision**: look the names up in the running program's catalogue.

## D3 Order of the reasons

- **Decision**: AI or mock, request, engine. Parts of a song made from a plan or a chart carry names such as `mgchart` that no
  catalogue engine has. Such songs have no request, so they get the request sentence and no engine is called missing.

## D4 Words

- **Decision**: "is not in this program's engine list". It holds for an engine of another version and for a part that a tool made.
- **Alternatives**: "install a newer version". Rejected: the program cannot know which version has the engine.
