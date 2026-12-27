# Research: MG-4839

## R1. What a mark does (read at 5403759da5)

- `src/mgl/patch.cpp`: the NOTE option and the region operation set the note's label, nothing else. The pipeline transform `articulation`
  (`src/generators/pipeline.cpp`) does the same.
- The three usual exports write no trace of it: `src/gui/mainwindow.cpp`, `src/gui/export_assistant.cpp` and `studio_album_export.cpp` take the map "none".
- MusicXML and `midi-export --articulations` use it.
- `ex_articulation_contrast` halves lengths and the rhythm guide's staccato multiplies them by a ratio. Both set the length themselves. Their texts are true.

## R2. Where the text lives

- **Decision**: one constant, `kMarkOnlyText`, for the compile note, the coverage page and the grammar export. The hand-written grammar page has the same
  words, and a test compares them. **Alternative**: four texts; they would drift again.

## R3. Where the note is made

- **Decision**: in compile, after the patches are applied, once. **Alternative**: in the text check (`validate`); its result must not change for plans that are only checked.
- Severity "note": repair requests to AI models take errors only, so no request changes.

## R4. The model reference

- **Decision**: a new version beside the old one, in the shared model-text commit of MG-4837, MG-4839 and MG-4867. The example's staccato note gets LENGTH 1/16 there.
