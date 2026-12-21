# Data model: MG-3799

**Route entry** (one per used route; key: `claude_api`, `local_server` or `claude_code`)

| Field | Meaning | Rule |
|---|---|---|
| models | name to {prepared, cut} | 0 <= cut <= prepared; never added up over models |
| replacements | paths, e-mails, secrets, personal terms and track names replaced | whole number, only grows |
| bind check | `this_computer`, `not_this_computer`, `not_applicable` | the worse finding wins |
| network requests | requests to a model that were started, repeats included; or none with a reason | none is never written as 0 |

The names are the ones asked for; their number is the number of models the person used.
