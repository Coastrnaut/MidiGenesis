# Research: MG-272 Metric localization

## Existing code inspected

- `metric_registry.cpp`: `computeAllMetrics` = baseline (`computeMetrics`) + `computeExtendedMetrics` (families in
  registry order; MG-269 audio renders the preview). Localization must reuse these, not re-implement metrics.
- `detail::melodyPhrases` (MG-266 phrase rule) gives phrase boundaries.
- `Note::id` gives stable note identities; `TimeMap::barToTick / tickToBar` give bar ranges.
- MG-067 critic issues (`CriticIssue {section, startBar, bars, ...}`) show the product's existing region vocabulary.

## Decisions

- **Slicing by restriction**: the same metric on a subset of notes; no per-metric attribution code, so every
  current and future symbolic metric is localizable and definitions cannot drift. Limitation: metrics that
  depend on context across slice borders (transitions, phrase relations, section-level energy fits) see less
  context in a slice; their slice values can be unknown or differ in meaning; documented and reported via the
  per-slice unknown flag and explanation.
- **Median reference** (robust to the outlier being searched for; Hampel 1974 on the breakdown of the mean
  versus robust estimators). A fixed threshold on the normalized scale (0.15) is used instead of a MAD scale
  because many slices of a regular piece have identical values (MAD 0), which would make every small
  difference infinite in MAD units.
- **Audio excluded**: audio descriptors describe the whole render (timbre, mix, release tails); slicing notes
  would describe a different render. Refused explicitly.
- **Suggestions**: templated text naming slice, values, direction and notes; advisory only.
- Rejected: Shapley-style attribution (exponential cost, needs a value function per metric); per-note
  leave-one-out (cost O(notes) registry passes).

## Sources

- **Hampel 1974**, "The influence curve and its role in robust estimation", JASA 69(346) 383-393,
  DOI 10.1080/01621459.1974.10482962 (Crossref checked 2026-11-30). Claim used: the median has a bounded
  influence / high breakdown point compared to the mean, so a single outlying slice cannot move the
  reference value it is compared with. Limitation: with two known slices the median is their mean.

Register note: source cited here; adding it to the shared source register is left to the lead's register pass.

## Worked fixture

8 bars of C major (Lead quarter notes on scale tones, Piano triads I-IV-V-I) plus a separate "Keys" track
holding a cluster C#-D-F#-G# (61, 62, 66, 68) on bar 5 only. Dissonance-rate bar slices: bars without the
cluster have no dissonant pairs except passing seconds; bar 5 has a high rate -> flagged first; its note ids
include the four cluster notes. Track slices: the Keys track is flagged.
