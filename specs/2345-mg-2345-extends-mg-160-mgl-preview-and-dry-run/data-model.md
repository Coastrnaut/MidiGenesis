# Data model: MG-2345

- PhraseExpansion: section, track, phrase, items (at most 32), total (all items).
- PhraseExpansionItem: ref (theme or phrase name) or rest (length "n/d"); transforms (plan-language labels, e.g.
  "invert(D5)"); start (whole notes from the phrase start, "n/d"); depth (0 direct); via (nested phrase name or empty).
- Report bound: at most 64 lists; `phrase_expansion_more` counts the rest.
