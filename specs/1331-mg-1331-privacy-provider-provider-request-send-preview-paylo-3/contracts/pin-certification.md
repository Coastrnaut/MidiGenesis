# Contract: pin certification (MG-1331)

| Reply under a pin | model | model_reported | pin_held | Stop (part B) |
|---|---|---|---|---|
| names the pin | pin | (absent = true) | true | none |
| names another listed model | other | (absent = true) | false | connect.served_model_mismatch |
| ok, names no model | pin (requested id) | false | false (was true) | connect.served_model_not_reported |
| failed call | unchanged | unchanged | unchanged | none (existing failure codes) |

Local plan call: no grant -> exit 8 `studio.consent.required`, 0 connections; grant -> 1 call, provenance `endpoint` =
granted origin; bypass form -> exit 7, 0 connections.
