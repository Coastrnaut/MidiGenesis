# Contract: `studio critique run --provider local:qwen`

Options (besides the existing ones): `--provider local:qwen`, `--endpoint URL` (default http://127.0.0.1:1234; http,
no user information, valid port), `--model NAME` (default qwen/qwen3.8-27b), `--timeout-s N` (1..900, default 300).
`--critic` may be omitted or `role`; `--critic independent` with any provider exits 2 (studio.usage.critic).
`--endpoint`, `--model`, `--timeout-s` without `--provider local:qwen` exit 2 (studio.usage.local_option).

Order: usage -> revision -> endpoint parse (2) -> consent (8, studio.consent.required) -> loopback (7,
studio.provider.not_loopback) -> host network code (7, studio.host.no_local_model) -> dry run stops here (exit 0,
nothing sent or recorded) -> critique with at most one request -> outcome.

| Outcome | Exit | Code | Recorded |
|---|---|---|---|
| answered | 0 | - | one staged critique |
| connection failed, nothing sent | 7 | studio.provider.unavailable | no |
| redirect / non-loopback resolution | 7 | studio.provider.not_loopback | no |
| timeout / error after sending | 10 | studio.provider.timeout / studio.provider.failed | no |

Never retried, resent or sent to another provider. Other `local:*` names and cloud providers: 7,
studio.provider.unavailable_in_cli (unchanged).
