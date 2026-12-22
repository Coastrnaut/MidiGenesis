# Data model: MG-2367

## ReadinessStep
| Field | Meaning | Rule |
|-------|---------|------|
| number | 1..4 | fixed order: install, register, restart, handshake |
| name | short step name | `install a copy outside the build tree`, `register with the host`, `restart or reload the host`, `confirm the handshake` |
| state | one of `ready`, `action needed`, `to do by you`, `not observed` | install: `action needed` iff the exe looks like a build tree, else `ready`; register and restart: `to do by you`; handshake: always `not observed` |
| action | one line of advice | host-dependent for steps 2 and 3 |

No stored state; computed per request.
