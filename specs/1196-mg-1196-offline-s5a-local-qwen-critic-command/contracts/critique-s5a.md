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
