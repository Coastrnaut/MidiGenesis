# Data model: MG-583

## Source (register entry, `docs/research/sources.json`)

Existing schema (MG-140): id (`S` + 3 or 4 digits; new entries S990..S1009), category, title, authors, year, venue,
doi, url, access_date, verification_level, verified_via, claim, locator, limitations, provenance_license, decision,
plus Round 3 fields method, design_hypothesis, alternatives, test, informs (list of MG IDs). Every new entry informs
MG-583 and the Round 4 features its decisions are owned by; each informed feature has a `feature_map` entry listing it.

## Decision row (note, section "Decision table")

| Column | Rule |
|---|---|
| ID | `R4-D` + two digits, unique |
| Sources | one or more registered IDs (`S` + 3/4 digits) |
| Decision | non-empty |
| How verified | starts with `test`, `checker`, `inspection` or `owner-review`, then `:` and a concrete artefact |
| Owners | one or more MG-584..MG-610 |
| Topic | one or more of T1..T7 |
| Owner decision | `OD-R4-1`..`OD-R4-5` or `-` |

## Topic

T1 first-run onboarding, T2 AI connection (key to model), T3 tabbed and workspace layouts, T4 command palette,
T5 panel discoverability and progressive disclosure, T6 guided empty states, T7 AI fallback and error states. Each has
a `## T<n> ...` findings section.

## Research-review inventory row

`| S<id> | title | verification level | access date | features |` in `docs/round3/research/research-review.md`.
