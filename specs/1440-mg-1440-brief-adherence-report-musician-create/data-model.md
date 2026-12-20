# Data model: MG-1440

StyleProfile (`midigenesis.style_profile/1`):
- `declaration`: fixed text "The person declared that they own these files or may use them (not verified)."
- `sources`: [{`file` (name only), `sha256`}] in name order; 1..500.
- `defaults`: `tempo_min`, `tempo_max`, `tempo` (whole BPM, median of first tempos; even count: lower middle),
  `key` ("E:major"; absent when no file has pitched notes), `notes_per_bar` (median, 2 decimals),
  `programs` (up to 8 GM programs 0..127, most notes first, ties lower first; channel 10 excluded).
- `method`: text naming each statistic and "no model is trained and no weights are stored".
