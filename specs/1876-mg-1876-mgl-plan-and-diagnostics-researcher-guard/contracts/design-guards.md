# Contract: experiment design guards (`op freeze`)

Refusals (exit 7, no lock written):

| code | when | message names |
|---|---|---|
| op.freeze.design | design.json unreadable, not an object, or a field of the wrong type | the field |
| op.freeze.method_not_validated | a method missing from the record or not `validated` | the method |
| op.freeze.method_minimum | planned value below the recorded minimum, or not stated | method, planned, minimum |
| op.freeze.unregistered_difference | two arms differ at a path outside varied_fields | path, both arm ids |
| op.freeze.identical_arms | two arms' requests are equal | both arm ids |
| op.freeze.credential | a credential-named field in a request | arm id and path (never the value) |

Order: design, methods, credentials, arms. Without design.json nothing here runs. The runner refuses a sealed
experiment whose design.json changed (`freeze_mismatch: design.json`).
