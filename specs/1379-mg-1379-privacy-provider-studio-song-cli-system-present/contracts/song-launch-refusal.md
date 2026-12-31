# Contract: song-flow launch refusal result (MG-1379)

Command: `midigenesis_ws studio song create --project P --brief B --until plan --provider <class:spec> [--dry-run] --json`.

On a consent refusal (exit 8) or budget refusal (exit 9) the envelope is
`{ok: false, error: {code: C, message}, result: {draft, step: "brief", calls: 0, attempt, fallback: {used: false, reason,
reason_code: C}, prerequisites: [...]}}` where the refused item is `{name, status: "refused", detail, reason_code: C}`.

Example (no budget session):

```json
"prerequisites": [
  {"name": "brief", "status": "ok", "detail": "the brief was read; nothing was saved"},
  {"name": "provider", "status": "ok", "detail": "resolved: mock"},
  {"name": "consent", "status": "ok", "detail": "consent is recorded for this provider class"},
  {"name": "budget", "status": "refused", "detail": "the budget session does not admit the request",
   "reason_code": "studio.budget.no_session"}
]
```

A resumed flow, whose draft exists, says "the brief was read and saved before any request". When the consent record can't be read, the
consent item says "the consent record cannot be read" and has the store's code.

Invariants:

- every `refused` item has a non-empty `reason_code` equal to `error.code`; no `ok` or `not_checked` item has one;
- `fallback.reason_code == error.code`;
- identical codes with and without `--dry-run`;
- `calls` is 0, no song branch is made, no budget reservation is recorded;
- a successful dry run (`outcome: would_send`) is unchanged: four `ok` items, no `reason_code`, `fallback.reason` null.

Library: `Json launchPrerequisites(const std::string& providerName, const std::string& refusedAt, const std::string& reasonCode = "",
bool briefSaved = true)`
in src/cli/studio/studio_song_launch.h.
