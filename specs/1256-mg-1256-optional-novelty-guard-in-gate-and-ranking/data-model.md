# Data Model: MG-1256

## ArchiveSettings (autonomy_select.h)
- `noveltyGuard` (bool, default false). JSON: `novelty_guard` written only when true (MG-764 JSON unchanged when off).

## ArchiveEntry
- `novelty` (optional double, `development.novelty_ratio` of the candidate's score; null when the metric is unknown)
- `noveltyDecided` (bool)
- JSON keys `novelty`, `novelty_decided` written only when the report's settings have the guard on.

## Selection reasons
- `better` | `guard` | `not_better` (MG-764) | `better_novelty` (MG-1256, guard on only)

## studio auto run result (guard flag given)
- `novelty_guard`: "on" | "off"
- `archive`: [{revision, satisfied, hard_total, chebyshev, novelty (number|null), novelty_decided (bool)}] (the selector's
  last archive; empty for arms without the archive selector)
- `selection_decided_by_novelty`: bool
