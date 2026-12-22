# Data model: MG-3846

## Stored request (JSON object), new optional keys
| Key | Type | Written when | Read into |
|---|---|---|---|
| tempoEnd | number | `tempoEnd` has a value | `ComposeRequest::tempoEnd` |
| sections[i].tension | number | section i has a declared tension | `FormSection::tension` of section i |
| chordSnap | object role name -> number | any role's `roleParams` has `chord_snap` | `roleParams[role]["chord_snap"]` |

Absent keys read as before: no end tempo, no tension, no chord snap. A key of the wrong type reads as absent; an unknown
role name in chordSnap is skipped (as `strategyOverride` does).
