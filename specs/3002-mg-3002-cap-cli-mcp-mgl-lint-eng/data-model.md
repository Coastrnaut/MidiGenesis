# Data model: MG-3002

| Entity | Fields | Rules |
|--------|--------|-------|
| Refused word | kind (voicing, cadence, articulation, clear target, transform, development, role, instrument), text as written | enum kinds quote the token text; role quotes the stored lower-case word |
| Accepted values | ordered list per kind | enum: the parser's hint list; role: `roleName` order; instrument: `theory::instruments()` order |
| Instrument hint | `did you mean <name>?` or `instruments: <name>, ...` | the first exactly when a near name exists; the second otherwise; under 1,024 bytes |
