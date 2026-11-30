# Data Model: docs/research/sources.json

Top level object:

| Field | Type | Rule |
|---|---|---|
| schema_version | int | must be 1 |
| access_date | string | ISO `YYYY-MM-DD` |
| sources | array of Source | length ≥ 40 |
| feature_map | object MG-ID → FeatureMapEntry | keys must cover MG-137..MG-301 exactly (no unknown keys) |
| excluded | array of Exclusion | may be empty |

**Source** (all strings non-empty unless noted):
`id` (`S\d{3}`, unique), `category` (one of `theory`, `cognition`, `rhythm`, `mir-features`, `evaluation`, `algorithmic`, `math-stochastic`, `orchestration`, `api-spec`, `protocol`, `format-spec`, `legal-license`, `security`), `title`, `authors`, `year`, `venue`, `doi` (DOI string or `none`; DOI must match `^10\.\d{4,9}/\S+$`, unique), `url` (http(s) with host, no whitespace), `access_date` (ISO), `verification_level` (`full text`, `abstract`, `official page`, `publisher page`, `bibliographic record`), `verified_via`, `claim`, `locator`, `limitations`, `provenance_license`, `decision`, `informs` (non-empty list of MG IDs within range).

**FeatureMapEntry**: `{ "sources": [Source.id...], "rationale": string }` — either `sources` non-empty (all referencing existing ids) or `rationale` non-empty beginning with `No external source needed:`.


**Exclusion**: `candidate`, `reason`.

Validation additionally: no text field of any Source contains a forbidden clearance phrase; every Source.informs ID appears in the feature_map with that source listed (consistency).
