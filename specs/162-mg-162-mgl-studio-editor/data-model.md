# Data model: MG-162 MGL studio editor

- **HighlightKind**: Keyword, Identifier, Number (Integer/Decimal/Fraction), String, Symbol (pitches, chords, numerals),
  Punctuation, Comment.
- **HighlightSpan** `{start, length, kind}` in UTF-8 bytes of the line. **LineHighlight** `{spans (ascending, non-overlapping),
  endsInBlockComment}`. `highlightLine(line, startsInBlockComment)`.
- **CompletionKind**: Keyword, Section, Track, Theme, Phrase, Harmony, Engine, Instrument, Role.
- **CompletionItem** `{text, kind}`; **CompletionResult** `{replaceFrom, replaceTo (bytes), prefix, context, items}`.
  Contexts: `keyword` (default), `engine` (after ENGINE), `role` (after ROLE), `instrument` (after INSTRUMENT), `section`
  (after SECTIONS, IN, or a comma in a SECTIONS list), `theme` (after FROM, or THEME inside a block), `harmony` (after HARMONY
  inside a block, FOLLOW HARMONY), `track` (FOLLOW TRACK, PATCH TRACK), `phrase_item` (start of a PHRASE block item: themes and
  phrases), `none` (declaration names: after SECTION/TRACK/THEME/PHRASE/HARMONY at top level, inside strings and comments).
- **PlanCheck** `{document (optional), diagnostics, preview (optional PreviewReport)}`: parseAny → validateSemantics →
  previewCompile(base); diagnostics concatenated (preview diagnostics only codes not already reported), capped at 100.
- **Editor session (GUI)**: text, seed (default 1, 0..2^31-1 in the spin box), last PlanCheck, preview revision (string, empty =
  none), status text.
- **State transitions**: Edited → (400 ms / Check) Checked → Preview → Previewed(revision) → Apply: if revision unchanged →
  Applied (document step) else Refused(stale) → Previewed(new revision).
