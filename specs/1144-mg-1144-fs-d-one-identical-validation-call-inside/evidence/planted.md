# MG-1144 planted removals (T032)

Run 2026-12-21, 05:57 to 06:38 EST, on 0576986260, Release, through the test token. All faults were in one temporary build, never
committed, and an environment variable switched on one at a time (the method of the MG-1200 census faults). Each run was all
11 `fullsong.fsd_*` and `fullsong.issue_text_*` tests. The faults were then removed.

| fault | tests that failed | signal |
|---|---|---|
| none (same build) | none, 11 of 11 passed | |
| (a) no check call in arm T | fsd_same_call_both_arms, fsd_record, fsd_matched_requests, fsd_planted_negatives | drafts 1, validation calls 0 |
| (b) P+ without the rejected draft | fsd_same_call_both_arms, fsd_plan_feedback | no previous answer before the feedback |
| (c) P+ sends codes instead of lines | fsd_same_call_both_arms, fsd_plan_feedback, issue_text_positions | the text sent holds only the codes |
| (d) no `checks` in the record | fsd_record | 0 checks, expected 2 |
| (e) a rejected draft's note kept in the song (P+) | fsd_record | the final song hash differs from the run without a rejected draft |
| (f) no feedback turn | fsd_same_call_both_arms, fsd_plan_feedback, issue_text_positions | no feedback in the P+ requests |
