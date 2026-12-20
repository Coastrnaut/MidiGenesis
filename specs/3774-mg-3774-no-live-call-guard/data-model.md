# Data model: MG-3774

- **Live-call switch** - environment variable `MG_NO_LIVE_CALLS`; on iff the value is exactly `1`; read at each start or request.
- **Planted stand-in ports** - environment variable `MG_PLANTED_STAND_IN_PORTS`; comma-separated decimal ports 1..65535;
  invalid items are ignored; registration appends without duplicates.
- **Planted marker** - a fixed byte string compiled only into the test runners; a program file carrying it is a stand-in.
- **Live route** - one of `claude_cli`, `claude_api`, `compatible_https`, `local_http`.
  HTTP classification: loopback host -> `local_http`; host `api.anthropic.com` -> `claude_api`; otherwise `compatible_https`.
- **Refusal** - failure code `provider.live_refused`, kind policy-refused; reason text
  "MG_NO_LIVE_CALLS=1 is set: no live model call outside a consented run; nothing was started"; one stderr line
  `provider.live_refused route=<route> target=<target>: <reason>` (target: program file name, or host:port).
- **Usage-argument refusal** - code `cli.usage.bad_argument`; recorded in the usage log as a failed reading.
