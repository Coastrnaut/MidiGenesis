# Contract: octave clefs, header places and size (mgl import, MG-4064)

Adds to the ABC and note-list import contract of MG-1600 (specs/1600-…/contracts/import.md, not edited).

1. In a `V:` line, any word that ends in `+8` or `-8` (`treble-8`, `clef=treble-8`, `bass+8`, any case) refuses the
   import: `line <L>, column <C>: '<word>' changes the octave the voice sounds in and is not supported`
   (code mgl.import.abc). Nothing is written. Plain clefs and layout words import as before.
2. A refusal from the plan's header checks (metre, tempo; for a note list also key and ppq) starts with the place of its field: `line <L>, column <C>:`
   for ABC, `/meter:`, `/tempo:`, `/key:` or `/ppq:` for a note list. The ABC reader itself refuses every bad `K:` value
   with its line, so none reaches the plan's check. A well-formed mode without a scale in a note list is refused at the
   path `/key/mode`; its message does not begin with `/key:`, but the printed line shows the path.
3. A file larger than 1048576 bytes is refused from its size before it is read: `the input is <n> bytes; limit is
   1048576` (code mgl.schema.too_large), exit 4. Nothing is written.
