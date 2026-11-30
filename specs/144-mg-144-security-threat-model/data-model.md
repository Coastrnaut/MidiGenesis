# Data model: MG-144
`threat-register.json`: {schema "midigenesis.threat-register", version 1, scale ["low","medium","high"],
 surface_allowlist: [{file, call, justification}],
 threats: [{id "T01".., category (S|T|R|I|D|E), area, asset, entry_point, threat, likelihood, impact,
            mitigations: [{description, status "implemented"|"planned", tests: [...]? , feature "MG-xxx"?}]}]}
