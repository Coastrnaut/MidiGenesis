# Data model: MG-2511

`ScreeningExplanation`: code (composer.template.hidden | .override | .artist), where (field), position (1-based code point;
0 = whole text), found ("U+200C zero width non-joiner" | the phrase | the reference), why, writingSystems ("" when none),
fix. Order: hidden characters in text order (at most 8, then a count line in the text form), then the override phrase,
then the artist reference.
