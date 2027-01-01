# Contract: MG-1303

## Connect dialog

| Result of the check | Dialog | Announcement |
|---|---|---|
| key format, consent missing, invalid key, no access, no models, no Opus, pinned model missing, key not stored | stays open | none |
| network, rate limit, provider error, unreadable list | closes, as today | once: could not be reached |

## Remedy (`mg::ai::messageWithRemedy`)

Spend limit (not `keyring.*`): the message, then the billing advice. Overloaded: the message, then the overload advice. Any other kind: the message alone. No full stop at the end.

## Claude Code (`CliStudioRoute`)

- `setupSummary()`: reads only; starts and writes nothing.
- `turnOn(sha256)`: equal to the summary of now: on, stored and logged. Otherwise `cli.route.setup_not_shown`, nothing changed.
- Settings that can't be read refuse with `cli.settings.unreadable`, as before.
