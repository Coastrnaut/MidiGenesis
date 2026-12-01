# Data model: MG-537 Accessible alerts

| Field | Values |
|---|---|
| kind | Save, Provider, Approval |
| level | Polite, Assertive |
| text | the visible status text (from the save badge, the composer status or a count) |
| time | QDateTime of posting |

History: last 20 alerts, in memory only, newest last. A new alert equal in text to the previous alert of the same
kind is dropped. Nothing is persisted or logged.
