# dr-s17 missing and partly-done ideas

Slice dr-s17 (pin f91f77541, direct read): docs/lab/paper/exp/briefs.json (lines 1-247) and docs/lab/paper/ledger.json (lines 1-5435). One missing row; five partly-done rows.

## Research evidence and paper honesty
- R-IDEA-41706: several claim reasons were closed as done below the 3-link target (for example C09-R4, C12-R2, C14-R1, C16-R2, C19-R1 at 2 links). The shortfall should be one visible disclosure list with its null searches, not hidden behind "done".
- R-IDEA-41707: the novelty audit (RP-025) still notes four unread sources (SeraEdit, ComposerX camera-ready, M6(GPT)3, MusicAgent) and model licences; close them or stop citing their details.

## Test coverage
- R-IDEA-41722: requirement-to-test mapping exists only as a one-off Round 5 report (RP-173); the living mapping file (RP-229, MG-1174) is parked until after rc.2.
- R-IDEA-41727: the end-user audit (RP-178) found 15 partially covered and 4 uncovered flows out of 118; no later re-map against current tests was found in this slice.

## Research tooling
- R-IDEA-41723: the source-register validator spec (RP-174) is only partly in code: duplicate DOIs are caught (tools/repo_check/checks/research_register.cpp:177), but no arXiv-id or normalised-title duplicate rule or layout change was found.

## Research ledger hygiene
- R-IDEA-41760 (missing): done records in docs/lab/paper/ledger.json still carry open-work text (RP-130 'merges awaiting re-review', RP-150 'T014 OpenAlex rerun open', progress.open on RP-038..117), progress counts that disagree with the closing review (RP-070), and titles that read 'same' or end mid-word (RP-120, RP-135..137). No check over the paper ledger was found; propose one.
