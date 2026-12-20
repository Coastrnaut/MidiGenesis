# Contract: live-call guard (MG-3774)

## Environment
| Name | Meaning |
|------|---------|
| `MG_NO_LIVE_CALLS` | `1` = refuse every live route unless the target is a planted stand-in; anything else = off (unchanged behaviour) |
| `MG_PLANTED_STAND_IN_PORTS` | comma list of loopback ports that are planted stand-ins (tests only) |

## Refusal
- Failure code `provider.live_refused` (kind PolicyRefused), raised before any process start, name lookup or connection.
- One line on standard error: `provider.live_refused route=<claude_cli|claude_api|compatible_https|local_http> target=<name or host:port>: <reason>`.
  Never prompt text, keys or environment values.
- No retry, no switch to another provider, no silent offline fallback; the caller reports the failure as for any policy refusal.

## Usage reader
- Starts the program with an argument list; the item after `-p` must be exactly `/usage` and `-p` must appear once;
  otherwise failure `cli.usage.bad_argument`, nothing starts, a usage-log line records it.
- With the switch on and a program that is not a planted stand-in: `provider.live_refused`, recorded in the usage log.

## CTest
- Every registered test carries `MG_NO_LIVE_CALLS=1` in its ENVIRONMENT property.
- `governance.no_live_calls_env` (`mg_repo_check no-live-calls --ctest-json FILE`): exit 0 and
  `no live calls: OK tests=<n>` when all carry it; exit 1 with `DEFECT ... test '<name>' runs without MG_NO_LIVE_CALLS=1` otherwise.
