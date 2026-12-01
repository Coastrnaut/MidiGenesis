# Data model: MG-576

## Guide sections (docs/guides/privacy-security.md), in order

`## Provider data flow`, `## What is sent and what is not`, `## Transcripts and retention`,
`## Archives, backups and exports`, `## Credentials`, `## Audit records`, `## Threat model alignment`,
`## Limitations`, `## Related documents`, `## Source facts`. Minimum 30 source facts. Required codes:
`privacy.raw_media`, `payload.mismatch`, `response.injection`, `response.unexpected_tool`, `consent.revoked`,
`net.offline`.

## Threat alignment row

| Field | Rule |
|---|---|
| Threat | `Tnn` existing in docs/security/threat-register.json |
| What could go wrong | free text |
| Tests | one or more backticked test names, each listed in that threat's register mitigations |

Required IDs: every register ID >= T26, plus T09, T10, T11, T25.

## Register threat (existing schema, T26..T32)

`id, category, area, asset, entry_point, threat, likelihood, impact, mitigations[{description, status=implemented,
tests[]}]`; tests resolvable by threat_check (CTest names or `stem::function`).
