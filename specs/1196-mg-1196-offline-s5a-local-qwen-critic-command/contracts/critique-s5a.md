# Contract: studio critique facts and critique s5a

## critique facts
`studio critique facts --song <file.mgl> [--seed N]`
- stdout: the fact lines (data-model), nothing else. Exit 0.
- Missing or unreadable file: input error code, nothing on stdout.

## critique s5a
`studio critique s5a --song <file.mgl> --out <folder> [--seed N] [--max-output-tokens N] [--timeout-s N]`
- Order: check consent, check loopback, write `prompt.json`, send one request, write `reply.txt` and `hashes.json`.
- Refusals before any connection: `studio.consent.required`, `studio.provider.not_loopback`, no facts
  (`studio.critique.no_facts`).
- Failures after sending: provider error (no reply written), `studio.critique.reply_not_json` (reply written,
  provider-output code), truncated reply (written, `truncated: true`).
- Never resends; never switches provider; cost cap 0 USD.
- Every code is listed in the exit-code catalog.

## Research ruling §165 part 2

- S5a system text and facts output sha256-equal to commit `3190b5597`'s on dev fixtures.
- real_validation's S5a request body bytes unchanged on a dev fixture (byte check only).
- `hashes.json` field `build` (product version, commit); a run on an MG-1196 build is a new segment.
- Only `local:qwen` accepted; other providers refused with `studio.provider.unavailable_in_cli`; no remote fallback.
