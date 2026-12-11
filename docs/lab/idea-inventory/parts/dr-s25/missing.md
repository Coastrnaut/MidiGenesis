# dr-s25 missing and partly-done ideas

Slice: docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v6.4.md, v6.5.md, v6.6.md and v6.7.md (direct read at f91f77541, every line). All four are versions of the 400 USD GEN vs P+ study design; every row below is a dup-of an earlier inventory row, noted after this slice's reading was sealed.

## Song checks a musician's file must pass
- R-IDEA-42505 (missing): silent 8-bar span check (each aligned span needs a fresh note-on). The owner chose yes (2026-12-10 17:50 EST) and the design makes it part of Q5 and an issue the validator reports, but no validator rule or ledger id was found.
- R-IDEA-42507 (partly done): one Q1-Q11 endpoint per song. The SMF and NE5 oracle pieces exist; a single checker with a positive and negative fixture per row waits on MG-1148.
- R-IDEA-42508 (partly done): per-note lineage sidecar. The checker side exists (tests/oracles/ne5/q10.h); the product sidecar writer does not.

## Generation loop behaviour
- R-IDEA-42501 (partly done): validator issue text returned as a plain turn after each draft, identically in both routes. Only the window_check_draft tool exists; MG-1144 is pending.
- R-IDEA-42512 (partly done): a content refusal is only the API's refusal stop reason; refusal-like text goes to repair. provider.cpp maps the stop reason; the study handling and the two fixtures are not built.

## Recovering from provider trouble
- R-IDEA-42514 (partly done): one shared stop-class list (ceiling, deadline, defect, driver fault, provider-side, held, block and study halts) with no resend of uncertain requests. MG-1079, MG-1134 and MG-1151 cover pieces; no per-cell stop-class field exists.
- R-IDEA-42523 (partly done): pace from rate-limit headers before sending; 429 on a sent request is a stop with no resend and no key switch. Local pacing exists in budget.cpp; header reading does not.
- R-IDEA-42524 (missing): outage decided by script (status feed or 3 consecutive transport/5xx failures) with a 24-hour restart rule. No code and no id.
- R-IDEA-42530 (partly done): crash-safe spend journal with stale-lock takeover after replay and fault fixtures (disk full, corrupt journal, killed holder, counter overflow). Project locks record the holder pid; the journal fixtures sit under RP-202 and MG-1079, not built.

## Study checks and governance
- R-IDEA-42519 (partly done): zero-send G1 synthetic path check. The profile extraction scripts exist; the mock runner is MG-1152, pending.
- R-IDEA-42526 (missing): Exploratory label and public timestamped posting of the H1 and H2 hashes before the first paid pilot send. The owner accepted it (18:19 and 18:40 EST); posting needs its own approval and nothing is built.
- R-IDEA-42528 (partly done): .gitattributes LF rule for the b105 design files. Only agents-1210b/h1-record/** has one.
