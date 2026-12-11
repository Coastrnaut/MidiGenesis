# Provider state from the command line

The studio command family can set and show the provider state of a song: which provider a command uses, whether
consent is recorded and how much budget is left. It is offline by default. From the command line it can call only
two providers, and both run in the same process: a scripted mock and the replay of a recorded session. Nothing
connects to a network. Claude and local models are not available here. Selecting them exits 7 with
`studio.provider.unavailable_in_cli`.

Exit codes follow the one studio table ([README](README.md#exit-codes)): 8 means consent is required, 9 means the
budget refused the request and 10 means the provider failed. A command never falls back to another provider, never
switches provider and never resends a request.

## Selecting a provider

Each command names its provider with `--provider`. The choice is never stored, so a later command cannot pick it up
by accident.

| `--provider` | Class | Labels |
|---|---|---|
| (none) or `offline` | `offline` (default) | no provider is built or contacted; needs no consent and no budget |
| `mock:<file>` | `mock` | `is_mock` true, `live` false, `cost_usd` 0 |
| `replay:<file>` | `replay` | `is_mock` true, `live` false, `cost_usd` 0 |
| `local:...`, `claude:...`, `cloud:...` | - | refused, exit 7 |

The mock script file looks like this:

```json
{"format": "mg.mock_script", "version": 1, "name": "my-mock",
 "replies": {"format": "mg.authored_replies", "version": 1, "replies": [{"text": "{\"answer\": \"ok\"}"}]},
 "faults": {"format": "mg.fault_schedule", "version": 1, "id": "t1", "faults": [{"call": 1, "fault": "timeout"}]}}
```

`faults` is optional. It uses the fault schedule of the fault-injection mock: `refusal`, `malformed_output`,
`truncated_stream`, `timeout`, `rate_limited`, `server_error`, `uncertain_delivery`, `latency` and `usage`.

A replay file is a session audit with a transcript: raw JSON or an `MGAUDIT1 plain` file. An encrypted audit exits
3. A request that differs from the recorded one exits 10 with `studio.provider.replay_diverged`.

- `studio provider list` lists the classes. `studio provider show <class>` describes one of them.
- `studio provider select --provider SPEC` checks a selection and describes it: class, labels, file SHA-256, whether
  consent is recorded and how many replies or records the file holds. It stores nothing.

## Consent

```text
studio consent record --project DIR --scope mock --i-agree
studio consent show --project DIR
```

Consent is recorded only with `--i-agree`. Without the flag the command exits 2 and records nothing. The scopes are
`mock` and `replay`. Both mock and replay need recorded consent before they are called. This is stricter than the
studio's own rule, so scripts go through the same gate a real provider would.

Since MG-896 the studio CLI and the studio window share one consent store: a per-user file
`consent-store.json` (schema `mg.consent.store/1`). The CLI and a window started without its own settings file use
`MIDIGENESIS_CONSENT_STORE` when it is set, else `%APPDATA%\MidiGenesis\consent-store.json`; a window started with an
explicit settings file uses `consent-store.json` beside it. A CLI grant holds the scope, the actor `cli` and the time,
and is bound to the song: to its project id and to a random consent anchor that the first grant writes into the song.
A grant for one song never covers another song, even one with the same project id minted again by a pinned run. The
song keeps only the anchor, never the consent itself, so a copied or archived song carries no consent. `consent show`
also lists the window's persistent provider grants (`provider_grants`); its session grants are never stored. Nothing
in the store is a credential, a key or prompt text.

A damaged store gives no consent (exit 8, `studio.consent.store_damaged`) and is not overwritten. A store that another
program is writing for more than 5 seconds gives `studio.consent.store_busy` (exit 8); nothing is written.

Consent recorded by an older build moves into the store once: a version 1 row in the song is imported by the first
command that may write the song (a read-only open or a dry run imports nothing and reports no consent), and the old row
stays. The window imports its old settings keys when it starts. An import marker keeps a grant revoked in the window
from coming back; revoking in the window also removes the old settings key.

## Budget

```text
studio budget set --project DIR --session studio --max-requests 10 [--max-input-tokens N] [--max-output-tokens N] [--max-cost-usd X]
studio budget check --project DIR --prompt TEXT
studio budget show --project DIR
```

Each provider call first reserves its worst case against the budget session (`--session`, default `studio`): the
estimated input tokens, the maximum output tokens and a cost of 0 USD. If no session exists the command exits 9 with
`studio.budget.no_session`. If the reservation would pass a limit it exits 9 with `studio.budget.exhausted`. In both
cases nothing is sent. `budget check` gives its verdict (`admitted`, `refused` or `no_session`) with exit 0 and
reserves nothing. `budget set` on a session that already exists exits 7, and the old limits stay.

## Sending

```text
studio provider send --project DIR --provider mock:ok.mock.json --prompt "..." [--session L] [--model M] [--max-tokens N] [--out run.json]
```

`provider send` runs these steps in order:

1. It resolves the provider. With offline it stops here: outcome `offline`, nothing sent.
2. It checks consent (exit 8).
3. It reserves the budget (exit 9).
4. It calls the provider exactly once and settles the attempt.

The reply must be a JSON object, otherwise the command exits 10 with `studio.provider.malformed_reply`. Each failure
exits 10 with `studio.provider.<failure>`, for example `timeout`, `refusal`, `uncertain_delivery`, `rate_limited` or
`replay_diverged`. The message gives the end state: the attempt state, the delivery (`delivered`, `failed`,
`uncertain` or `not_sent`) and one provider call, with no other provider tried and nothing resent.

`--out FILE` writes a run manifest (`mg.studio.provider_run` version 1), on success and on failure. It holds labels,
hashes, codes and counts, and never the prompt or the reply. Its fields are `provider_class`, `provider`, `is_mock`,
`live`, `cost_usd`, `file_sha256`, `consent_scope`, `budget_session`, `attempt`, `delivery`, `provider_calls`,
`resent`, `switched`, `fallback`, `request_hash`, `response_hash`, `redaction_altered`, `outcome`, `error_code` and
`exit`. `--dry-run` runs every check and then sends, reserves and writes nothing (outcome `would_send`).

Later commands that call a provider use the same steps and declare the side effect `provider` in the command catalog.
The census test `cli.r6_studio_provider_state_census` runs every such command, starting from its first catalog
example, through all the provider states. It watches each process from outside: `mg_repo_check offline-probe watch`
reads the operating system's connection tables by owning process id, the same data `Get-NetTCPConnection
-OwningProcess` shows, without administrator rights. The test checks that no process opens a non-loopback connection.
