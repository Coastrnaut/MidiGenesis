# Quickstart checks: Symbolic checks (RP-221)

P = `docs/lab/research-review-audit/after-t6/rp-221-symbolic-checks.md`.

1. `grep -c "^| S[01][0-9] " P` gives 12; each row names a level, rule, declared input, overlap and executor slot.
2. `grep -c "^| S[01][0-9]-[PF] " P` gives 24.
3. No check mentions audio, rendering or loudness as its input.
4. The Report has the list-sha slot, a fixture table with 0 rows and "songs: none until the lead's list".
5. No number from a run appears in P.
