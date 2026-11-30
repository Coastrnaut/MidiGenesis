# Contract: ux_trust_check.py

- `python -I scripts/ux_trust_check.py render [--root DIR]` rewrites the generated message section of docs/round3/ux/trust-language.md.
- `python -I scripts/ux_trust_check.py check [--root DIR]` exit 0, last line `trust language: N labels, M messages, 0 defects`; exit 1 with `ERROR <rule> <message-id>: <reason>`; rules: schema, parts, actions, coverage, saved-claim, done-claim, listen-claim, cost-claim, free-claim, deletion-claim, local-claim, blame, resend, glossary, stale; exit 2 unreadable.
