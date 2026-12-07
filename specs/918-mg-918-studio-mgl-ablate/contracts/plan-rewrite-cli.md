# Contract: `studio mgl ablate` and `studio plan set` (MG-918)

Studio family `mg.studio.cli/1`; both hosts. Songless (`--input` is the plan file). Side effect `read` (writes only
`--out`). Base revision `none`. Exit codes 0, 1, 2 (usage), 3 (io), 4 (parse: the plan is not valid UTF-8, `studio.parse.input`), 5 (validation),
7 (output exists).

## mgl ablate

`studio mgl ablate --input PLAN --kind full|flat|looped|no-theme|no-register --out F [--dry-run] --json`

| key | value |
|---|---|
| schema | `mg.mgl.ablate/1` |
| kind | the kind given |
| status | `ablated` or `not_applicable` (E02 `not_ablatable`) |
| outcome | same as status |
| input | {name, sha256} |
| sections_before, sections_after | SECTION statements before and after |
| out | output file name, or null when not_applicable |
| sha256, bytes, written | of the written plan; null/0/false when not_applicable or dry run (sha256 still given on dry run) |

Kind map to E02 REWRITES: full=full, flat=flat, looped=looped, no-theme=theme, no-register=register. FOLLOW HARMONY is
never removed. Errors: unknown kind exit 2 (`studio.usage.kind`); ENERGY not a number or a 0-bar looped pick exit 5
(`studio.validation.mgl.ablate.*`).

## plan set

`studio plan set --input PLAN --param density|energy|tension|velocity|swing --value V [--energy E] [--section S]
[--probe] --out F [--dry-run] --json`

| key | value |
|---|---|
| schema | `mg.plan.set/1` |
| param, value, energy, section | as given (energy, section null when absent) |
| probe | bool |
| probe_track | `E03_SWING`, `E03_DRUMS` or null (with --probe exactly when edit_plan's flag is true) |
| changed | [{line, before, after}] |
| input | {name, sha256} |
| out, sha256, bytes, written | of the written plan |

Value ranges: 0..1 (velocity 0..2), energy 0..1; outside exits 2 (`studio.usage.value`, `studio.usage.energy`).

## Condition-9 keys (read by MG-930 and MG-938)

ablate: status, kind, sections_before, sections_after, out, sha256. plan set: probe_track, changed, out, sha256.
A real-studio fixture of each command holds every key; the key-presence test fails when one is missing.
