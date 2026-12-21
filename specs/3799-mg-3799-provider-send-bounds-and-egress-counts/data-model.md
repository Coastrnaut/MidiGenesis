# Data model: MG-3799

**Route entry** (one per used route; key: `claude_api`, `local_server` or `claude_code`)

| Field | Meaning | Rule |
|---|---|---|
| models | name to {prepared, cut} | 0 <= cut <= prepared; never added up over models |
| replacements | paths, e-mails, secrets, personal terms and track names replaced | whole number, only grows |
| bind check | `this_computer`, `not_this_computer`, `not_applicable` | the worse finding wins |
| network requests | started requests, or none with a reason | none is never written as 0 |

A model name is cut to 128 bytes; at most 64 models per route, later ones go to the name "other".
