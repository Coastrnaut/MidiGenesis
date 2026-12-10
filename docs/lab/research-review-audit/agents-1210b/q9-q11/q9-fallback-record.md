# Q9 fallback record (Q9-4) - template, state: open

Research draft for RP-197 (2026-12-10 EST). Rule: `q9-rule.md` §12. Research drafts this record; Q9R or the owner fills
one branch; the PM files it. It is valid only if dated (EST) before registration and before any pilot send, and it
applies to every cell in both arms. It is not changed after the first pilot send.

## State

`open` (no branch chosen). Registration is blocked while the state is `open`; no branch is chosen by default.

## Branch 1: primary rule (Q9R PASS)

Text: "Q9 = 1 iff 9a, 9b and 9c hold, for every cell in both arms, under q9-rule.md at the hashes below."

| Field | Value |
|---|---|
| q9-rule.md sha256 | (Q9R) |
| q9-cases.md sha256 | (Q9R) |
| q9-reference-list.json sha256 (Q9-1) | (Q9R) |
| q9-emittability-report.json sha256 (Q9-2), bound accepted | (Q9R) |
| q9-calibration-report.json sha256 (Q9-3), recomputation agrees on every case | (Q9R) |
| Q9R (not the writer; blind to arm outcomes) and EST date/time | (Q9R) |

## Branch 2: uniform fallback (owner words)

Text, fixed before H1: "9c descriptive for every cell in both arms; 9a and 9b stay in Q; results say 'no injection of
listed reference material' only."

| Field | Value |
|---|---|
| Owner's words, verbatim | (owner) |
| EST date and time | (owner) |
| Relayed by (session, time) | (owner) |

## Both branches

| Field | Value |
|---|---|
| Exposure: had any RC1 or exploratory result been seen by the chooser at the time of the choice (yes/no, which) | (owner or Q9R) |
| Sensitivity row "9c failures that replay from a GEN tool call" in the protocol (section reference) | (PM) |

## Refusal conditions (the registration checklist refuses the record if any holds)

1. It names more than one branch, or a third option (for example 9c descriptive in one arm only, or new thresholds).
2. It scopes the choice to some cells, songs or arms.
3. It is dated after registration or after any pilot send, or has no EST time.
4. Branch 1 is chosen without every Q9R field filled.
5. Branch 2 is chosen without the owner's verbatim words.
