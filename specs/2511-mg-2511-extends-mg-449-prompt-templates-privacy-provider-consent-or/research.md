# Research: MG-2511

- **Decision**: explanations are a separate function over the same helpers, not new fields on TemplateIssue.
  **Rationale**: keeps every existing refusal (code, where, message) byte-identical and the GUI that shows them unchanged.
  **Alternatives**: adding fields to TemplateIssue (changes aggregate initialisers across the module, rejected).
- **Decision**: writing-system notes for U+200C (Persian, Arabic-script languages, Indic scripts), U+200D (Indic scripts,
  emoji sequences), U+200E/U+200F (Arabic and Hebrew text direction), U+061C (Arabic text direction), U+00AD (hyphenation in
  many languages), U+2060 (line-break control in many languages). **Rationale**: Unicode Standard ch. 23 (format characters)
  describes these uses; others (tags, private use, C0/C1, bidi overrides) have no common legitimate use in typed text.
- **Decision**: fix wording: for joiners "retype the word without the invisible joiner; the word may join differently, and a
  visible space or hyphen can stand in"; for marks "remove the mark; the preview shows the text direction without it"; for
  phrases "rephrase in musical terms"; for artist references "describe the sound in genre and arrangement terms".
- **Decision**: names come from a small table for the screened ranges; unnamed ones read "invisible control character".
