# Data model: One consent store (MG-896)

## Consent store file (`mg.consent.store/1`)
| field | type | rule |
|---|---|---|
| schema | string | exactly `mg.consent.store/1`; anything else = damaged (fail closed) |
| grants | array of Grant | sorted by kind, then key |
| imports | array of ImportMarker | sorted by item; never removed |

## Grant
| field | type | rule |
|---|---|---|
| kind | `song` or `provider` | |
| project | string | song only: project id |
| anchor | string | song only: 32 lowercase hex |
| scope | `mock` or `replay` | song only |
| provider, destination, model | string | provider only; key = `provider|destination|model`, non-empty provider and destination |
| actor | `cli` or `studio` | who recorded it |
| recorded_at | UTC text | `YYYY-MM-DDTHH:MM:SSZ` |
| source | `recorded` or `imported` | |

Identity: song grant (project, anchor, scope); provider grant (provider, destination, model). Recording an existing
identity replaces it (latest actor and time).

## ImportMarker
| field | type | rule |
|---|---|---|
| item | string | `song:<project>:<scope>:<sha256 of the v1 row text, 16 hex>` or `settings:<legacy key>` |
| imported_at | UTC text | |

## Consent anchor (in the song)
View preference scope `studio.consent`, key `anchor`, value 32 lowercase hex. Not consent, not a secret.

## State transitions
none → recorded (CLI `--i-agree` or window dialog Persistent) → revoked (window revoke / revoke-all; grant removed,
marker kept). Legacy v1 row / settings key → imported (once; marker) → as recorded.
