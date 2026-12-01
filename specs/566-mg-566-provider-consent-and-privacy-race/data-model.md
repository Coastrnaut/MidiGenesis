# Data model: MG-566

No stored data changes.

| Entity (test) | Fields | Rules |
|---|---|---|
| Consent grant | provider, destination (127.0.0.1:port), model, scope | revoke removes session and persistent grants |
| Journaled request | intent (task, digest), dispatch, receipt or failure | queued after withdrawal: refused, failure recorded |
| Counters | server requests, transport attempts | unchanged after withdrawal until a new grant |
| Stored result | proposal from the completed request's receipt | present after withdrawal, switch and restart |
