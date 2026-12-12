# Data Model: MG-1152 F0b-4 both-arm synthetic ceiling receipt

All money is integer micro-USD. All hashes are lowercase hex sha256 unless named a git blob or commit id.

## Domain file (`mg.f0b4.domain/1`, committed JSON; input)

| Field | Type | Rule |
|---|---|---|
| `schema` | string | exactly `mg.f0b4.domain/1`, else refused (`f0b4.domain_schema`) |
| `denominator` | integer | exactly 40, else refused (`f0b4.denominator`) |
| `arms` | object | exactly the keys `gen` and `pplus`; each a list of path entries; an empty or missing arm is refused (`f0b4.arm_empty`) |
| `arms.<arm>[].id` | string | `[a-z0-9-]`, 1-64 chars, unique within the arm |
| `arms.<arm>[].script` | string | repo-relative path of a committed path script |
| `scale_reference` | object, optional | `{source: repo-relative committed JSON, fields: [string]}` (FR-007) |

Validation order: schema, arms present and non-empty, count per arm == `denominator` == 40, ids unique, every script
committed and unmodified (R3), scale reference committed and fields present. Any failure refuses before any child runs.

## Path script (`mg.f0b4.path/1`, committed JSON; input)

One declared synthetic path: the arm, the F16 brief id it uses (MG-1133 study input), and the ordered scripted mock
turns (model replies: text, tool calls with arguments, final answers) the arm's scripted mock adapter plays. The script
declares no prices and no token counts: the worst case of each request comes from MG-1127's bound over the serialized
request. A script whose `arm` differs from the domain arm listing it is refused (`f0b4.script_arm`).

## Path result (one JSON line from the child `real_validation f0b4-path`)

| Field | Type | Meaning |
|---|---|---|
| `schema` | string | `mg.f0b4.path-result/1` |
| `label` | string | always `mock` |
| `arm`, `path_id` | string | echo of the inputs |
| `end` | enum | `ceiling` (the cap check refused the next request), `done` (script completed), `other` |
| `reason` | string | for `other`: the refusal or validation code (for example a G2/G4 code, `answer_invalid`); empty otherwise |
| `requests` | integer | requests that passed the cap check and reached the mock adapter |
| `booked_worst_micro_usd` | integer | booked worst case of those requests |
| `next_worst_micro_usd` | integer | worst case of the refused request (only for `ceiling`) |
| `spy_sends` | integer | transport-spy count; must be 0 |

State per path: `pending -> running -> {ceiling | done | other}`; a timeout or unreadable result refuses the receipt
(`f0b4.child_result`), it is never counted as a path end.

## Ceiling C

`--ceiling-micro-usd` positive integer; the same value for both arms; any non-integer text is a usage error (exit 2).
The price table (MG-1127, dated) is a separate input; its sha256 and `date` field are recorded.

## Receipt (`mg.evidence.f0b4-receipt/1`, output)

See [contracts/receipt-schema.md](contracts/receipt-schema.md). Per arm: `denominator`, `paths_run`, `ceiling_stops`,
`stopped_ids`, `other_ends` (id and reason), `done`; `g1` per arm (`pass`/`fail`, limit 4) and overall; inputs
(domain record, price table, study binary, census); `spy_sends_total` (0); `label` `mock`; `run_utc`.

Relationships: one domain -> 80 path scripts -> 80 path results -> one receipt. The census (MG-1145) must name the same
study-binary sha256 as the `--study-binary` file (else `f0b4.census_binary`).
