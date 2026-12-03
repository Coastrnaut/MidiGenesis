# MG-587 One-step Claude connect: research note

Sources: S1030 (List Models API reference), S1031 (Claude API errors); full entries in `docs/lab/engineering/research/sources.json` and
`docs/lab/engineering/research/source-register.md`. Both were read once, read-only, on 2026-12-01. No API request was made and no key was
used; the real connect check is MG-606 (owner cap).

## Questions and findings

| Question | Finding | Source | Design consequence |
|---|---|---|---|
| How can a pasted key be validated without spending? | The model list is an authenticated GET; a bad key returns 401 `authentication_error`; listing generates no tokens. | S1030, S1031 | Connect validates with `GET /v1/models`. |
| How large are pages and how do they continue? | `limit` 1..1000 (default 20); `has_more`, `last_id`, `after_id`. | S1030 | `limit=1000`, follow `after_id`, at most 10 pages. |
| Which model is the newest Opus? | Newest models are listed first; `created_at` is the release time (epoch when unknown); `line` names the model line (null when none, not to be inferred from the id); `lifecycle` active/deprecated/retired. | S1030 | `line == "opus"`, active before deprecated, retired excluded, newest `created_at`, then list order. |
| Which failures need distinct messages? | 401, 403, 429, 529 and the other status types. | S1031 | Typed connect errors: invalid key, no access, rate limited, provider error, network. |

## Limitations

- Field names and semantics as documented on the access date; responses from older API versions without `line` fall
  back to the display name (heuristic, documented).
- Mock transports and a loopback mock server exercise the protocol only; they are never a real connection.
