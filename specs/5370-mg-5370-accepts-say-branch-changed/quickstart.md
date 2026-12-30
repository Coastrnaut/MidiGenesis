# Quickstart: MG-5370

In a build of the branch, offscreen:

```
ctest -R "^backlog\.mg_5370\." --timeout 300
ctest -R "^(backlog\.mg_5350\.|test_ab_audition|test_candidate_decisions_panel|test_journey_followups|test_review_hub|test_refused_edit_stays|test_mg4147|test_safe_questions|window_user_flows)" --timeout 300
```

Expected: at the first test commit aa1c7795f5 (without `part_question_interrupted` and `part_taken_during_the_question`, which came later) the `mg_5370` tests are red except those named `..._asks_nothing_more`.
The red run of `part_taken_during_the_question` and `part_preview_made_again` against the first code is at 695b85fa7f (the repair is bada38d189). `part_question_interrupted` came together with its code and has no
red run. At the tip all are green. The texts are in
[contracts/accept-changed-branch.md](contracts/accept-changed-branch.md).

By hand: open a song in the studio, let the command line store a new version of main, then use both ways before the studio has followed.
