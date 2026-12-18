# Quickstart: MG-3528

1. Build Release (agent-ninja-release).
2. `ctest --preset agent-ninja-release -R "multikey|keys_terms"`: preflight refusal, byte-identical old ledger, terms
   round trip, key-shaped refusal.
3. By hand (no key needed): `studio keys terms nosuch --version 2026-11-01 --source https://example.invalid/terms --ledger
   out.json --json` is refused with keyring.unknown_label; `studio keys list --ledger out.json --json` shows `terms`.
