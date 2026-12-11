# Handoff to the engineering lead: B1 receipts owed (RP-201)

From research (RP-201 feature agent), 2026-12-10 EST. A brief, not a change: research edits no src/, tests/, tools/,
scripts/, CMake or MG specs/. Closure table: `docs/lab/research-review-audit/rp-201/b1-closure.md`.

| Id | B1 item | Receipt to commit (path + commit) | Fields and comparator |
|---|---|---|---|
| MG-1152 (B1 receipt) | 1 | both-arm F0b-4 synthetic ceiling receipt on the exact candidate binary, mock provider | per arm: initiated paths = 40, terminal non-answer stops (ceiling incl. w-bound, deadline F1, F2 timeout) <= 4; same C in both arms; arm-neutral path spec byte-identical in both arms; 16/16/8 profile paths per arm; denominator and domain file commits and their times; F0b-4 price receipt time (both earlier); 0 sends |
| MG-1147 (GEN G6 mock) | 3 | complete mock F16 receipt | same C in both arms; 16 of 16 windows completed in each mock song (15/16 is not complete); 0 sends; binary hash |

Reviewers: RT, a non-writer of MG-1079 003 and MG-1152. Please name each receipt (path, commit) to research when it
lands.
