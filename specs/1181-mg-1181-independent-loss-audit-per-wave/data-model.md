# Data model: MG-1181

## Audit file (`tests/fixtures/wave_audits/<wave-id>.tsv`)

Header row, then one obligation row per line:

| Field | Rule |
|---|---|
| source | path of the source record (for example `specs/0123-mg-123-x/spec.md`) |
| obligation | id such as `FR-004`, `SC-002`, or `L-1` / `Q-1` / `N-1` for hand-listed limitation, qualification, negative result |
| kind | `requirement`, `success-criterion`, `limitation`, `qualification`, `negative-result` |
| mapping | successor id, or `superseded:<id>`, or `withdrawn` |
| note | meaning note when reworded; owner words, time (EST) and session when `withdrawn`; else `-` |

Then a blank line and the signature block, one `key<TAB>value` per line: `auditor`, `time_est`, `wave_sha256`,
`statement` (exactly `0 unmapped obligations`).

Rules: `negative-result` rows never map to `withdrawn`; every FR/SC line of each retired spec.md appears; successor ids
exist as an MG id in the ledger or as `specs/<folder>/spec.md:FR-NNN` in a folder that is not retired; `manual:<id>`
is accepted by form (the docs CI job checks it).

## Wave writers

## Writers file (`tests/fixtures/wave_audits/<wave-id>.writers`)

One session name per line; blank lines ignored. Wave list formats of MG-1125 and MG-1086 are not changed.

## Finding codes

`AUDIT_MISSING`, `AUDIT_UNMAPPED`, `AUDIT_SUCCESSOR_MISSING`, `AUDIT_BAD_DISPOSITION`, `AUDIT_SIGNATURE`,
`AUDIT_AUDITOR_IS_WRITER`, `AUDIT_WAVE_CHANGED`.
