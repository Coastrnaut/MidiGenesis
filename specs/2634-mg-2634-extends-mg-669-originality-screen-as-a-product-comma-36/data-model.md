# Data Model: MG-2634

- ScreenScope: tracks (names, may be empty = all), firstBar..lastBar (1-based inclusive, 0..0 = whole song). Report key `scope` {tracks, bars [first, last]} only when given.
- DetectorVerdict: subsystem, detector, version, score (number or null), verdict (match | no_match | unknown | not_applicable), rule (text), reason (when unknown or not applicable).
- Comparison per source: source, entries [DetectorVerdict], conflict (bool), match_side [subsystem], no_match_side [subsystem].
- Rate with interval: count, of, rate = count/of, low, high, level 0.95, rule "wilson".
