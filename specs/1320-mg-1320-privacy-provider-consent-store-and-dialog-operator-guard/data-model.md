# Data model: MG-1320

## Register (`mg.consent.entry_points/1`)
| Field | Type | Rule |
|-------|------|------|
| schema | string | exactly `mg.consent.entry_points/1`, else `consent.entry.register` |
| note | string | states that only a person sets a review to `reviewed` |
| definitions | string[] | repo-relative files that define consent machinery (not entry points) |
| entries | Entry[] | 1..64, ids unique |

Unknown fields anywhere: `consent.entry.register` (closed objects).

## Entry
| Field | Type | Rule |
|-------|------|------|
| id | string | `gui.*`, `cli.*` or `factory.*`; unique |
| route | `window` \| `command_line` | |
| sources | string[] | repo-relative files, each must contain a consent marker (`consent.entry.stale`) |
| keyboard_flow | string[] | at least one step; a window entry names Enter, Escape and Tab |
| pointer_flow | string[] | window entries: at least one step naming close; CLI: `[]` allowed |
| default_action | `decline` | anything else: `consent.entry.preselected` |
| enter / escape / close / no_input | `decline` \| `not_applicable` | window entries all `decline` |
| scope_default | string | optional (e.g. `session`); never grants |
| controls | {id, role: decline\|allow\|scope\|other}[] | window entries: exactly one decline and one allow |
| keyboard_order | string[] | control ids in focus order as laid out (recorded, not ruled) |
| initial_focus | string | control id focused on open; never the allow control (`consent.entry.order`); CLI: `none` |
| prominence | map id → primary\|equal\|secondary | allow never above decline (`consent.entry.prominence`) |
| explicit_flag | string | command-line entries only, e.g. `--i-agree`; empty → `consent.entry.preselected` |
| wording | string | 1..2000 chars, no control characters (`consent.entry.wording`) |
| text_constant | `consent_text` \| `local_consent_text` \| `wording_hash` \| `none` | window: not none; `wording_hash` = the route stores a hash of the wording with each grant (Claude Code box, src/qt/cli_studio_route.cpp:251) and has no version |
| text_version | integer | equals the compiled constant (`consent.entry.wording`); absent for `wording_hash` and `none` |
| author_role | role | engineering\|research\|music\|pm\|owner |
| review | Review | |

## Review
| Field | Type | Rule |
|-------|------|------|
| state | `pending` \| `reviewed` | |
| reviewer_role | role | required when reviewed; != author_role (`consent.entry.review_not_independent`) |
| date | YYYY-MM-DD | required when reviewed (`consent.entry.review`) |
| outcome | accepted \| changes_needed | required when reviewed |

## Finding (check output)
`<code> <entry id or file>: <reason>`, one line each, sorted by code then subject; the run ends with
`consent_entry_points_check: OK` only when the expected findings (none for the committed register, exactly the planted
one per plant) were seen.
