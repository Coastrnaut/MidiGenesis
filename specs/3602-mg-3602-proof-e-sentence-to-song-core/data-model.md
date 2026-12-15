# Data Model: Proof E

## Brief (`mg.brief/1`)
| Field | Type | Rule |
|---|---|---|
| schema | "mg.brief/1" | required |
| sentence | string 1..4000 chars | verbatim |
| intent | string <= 400 chars | one line |
| profile | "id@version" | a known profile, else unresolved |
| tempo | {value: number 20..300, unit: "bpm"} | |
| metreMap | [{bar >= 1, num 1..32, den 1/2/4/8/16}] | first bar 1, ascending |
| key | {tonic, mode} | mode from the profile's scales |
| tuning | string | recorded, "not checked" |
| sections | [{name, bars 1..256}] | 1..64 rows |
| lanes | [{id, role, range{low,high}, articulations[]}] | id in the profile's dialect lanes; range inside the lane's |
| groove | {swing 50..75, feel string} | |
| checks | [string] | profile check ids |
| kitRef | string | the profile's kit |
| locks | [lane id] | lanes the writer must leave empty |
| explicit, inferred | [field path] | every set field is in exactly one |
| unresolved | [{field, reason}] | Write refused while non-empty |
Derived: `hash` = SHA-256 of the canonical JSON (sorted keys, no spaces); `parent` = hash of the brief it was edited from.
Lifecycle: draft (editable) -> kept (immutable, hashed) -> used by a run. Editing a kept brief makes a new draft.

## Profile
id, version, dialect (funk | industrial), lanes (code, role, low, high, articulations), kit (drum names), defaults
(tempo, metre, key, sections, groove), checks, offlinePreset, formatGuide; `hash` = SHA-256 of its text.

## Run record (`mg.proof_e.run/1`)
run id `pe_<16 hex>`, branch `brief/<run>`, backend label and version, mock flag, brief hash, profile hash, steps
[{step: brief|write|repair, attempt, request sha256 and bytes, status ok|uncertain|failed|cancelled|declined, reply
sha256 and bytes, call record id}], chart check (errors, warnings), repair record (F2 `mg.chart.repair/1`), comparison
[{field, brief, song, ok}], outcome kept | refused(code) | cancelled | applied(version) | offline.

## Events on the draft branch
F2's run events (`mg.chart.repair.event/1`): `chart.repair.sent` {run, attempt, kind brief|write|repair, backend, request
sha256 and bytes} before the send; `chart.repair.outcome` {run, attempt, status, reply sha256} after it;
`chart.repair.ended` {run, outcome}. A sent event without an outcome (or with uncertain/cancelled) is open until the
person closes it. `proof_e.brief` {run, brief_sha256, profile_sha256, brief} records the brief a run writes from.
