# Data Model: Lock override records the real actor

## CliDriver (enum, mg::ws)
- `Person` (interactive terminal, no agent marker), `Script` (no terminal, no agent marker), `AgentSession` (marker).
- Library default: `Script`.

## Actor (extended)
- New field `driver` (CliDriver, default Script); meaningful only when `nonInteractive`.
- `Actor::cli(bool allowLockOverride = false, CliDriver driver = CliDriver::Script)`.

## Override author (revision author text)
| Driver | Author | Author type | Badge |
|---|---|---|---|
| Person | `user:lock-override` | person | person |
| Script | `script:lock-override` | person | system |
| AgentSession | `agent-session:lock-override` | person | unknown provider |

Written only when the commit cleared a lock with the override; otherwise the plain actor label (`user`).
Old records with `user:lock-override` read unchanged.
