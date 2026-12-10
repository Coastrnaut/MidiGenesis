# Data model: entry crosswalk (MG-1015)

## Crosswalk row (`tests/evidence/entries/crosswalk/entries.tsv`)

Header line (exact, tab-separated):
`id purpose feature r6 frozen_sha256 input_class depends_on call_provenance disposition kept_invariants successor historical_commit approval reviewer approval_date notes`

| Column | Rule | Source / check |
|---|---|---|
| id | `E` + two digits; unique; one row per registry id | registry `entries[].id` |
| purpose | non-empty one line | reviewed text |
| feature | equals registry `feature` (MG-NNN) | registry |
| r6 | equals registry `r6` (R6-NNN) | registry |
| frozen_sha256 | 64 hex, equals `frozen.json` `entries[id]` | frozen.json |
| input_class | `dev-inputs` or `holdout-input` (E43, E63 only) | repository fact |
| depends_on | registry `depends_on` joined with `,`, or `none` | registry |
| call_provenance | registry `studio_steps` joined with ` \| `, or `none` | registry |
| disposition | `kit-operation`, `invariant-tests`, `retire`, `research-decides` | proposal |
| kept_invariants | non-empty (`-` allowed only for retire rows with nothing kept) | reviewed text |
| successor | non-empty: handle or MG id | reviewed text |
| historical_commit | 40 hex | Git reachability (FR-008) |
| approval | `pending`, `approved`, `rejected` | research |
| reviewer | `-` when pending; non-empty name otherwise | research |
| approval_date | `-` when pending; `YYYY-MM-DD` otherwise | research |
| notes | free text or `-` | reviewed text |

No field contains a tab, `;`, `[` or `]`.

## Retirement answer

`allowed` iff row exists ∧ disposition = retire ∧ approval = approved ∧ reviewer and date set ∧ historical commit
resolves. Otherwise refused with the first failing reason in this order: `no crosswalk row`, `disposition is not
retire`, `approval rejected`, `research approval pending`, `historical commit not reachable`.

## Call record (AC03)

{program, config, argv} as compared by `callLogDifference(expected, listing)`: `null` when equal in order, else
{position, kind ∈ extra|missing|reordered|changed, expected, actual}.
