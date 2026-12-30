# Quickstart: MG-5350

In a build of the branch, offscreen:

```
ctest -R "^backlog\.mg_5350\." --timeout 300
ctest -R "^(backlog\.mg_5308\.|test_studio_merge|test_studio_promotion|test_safe_questions|test_mg4112|test_mg4888|test_mg2901)" --timeout 300
```

Expected: at the test commit the `mg_5350` tests are red except `merge_asks_nothing` and `candidate_asks_nothing`; with the code all are green. The texts are in
[contracts/changed-branch.md](contracts/changed-branch.md).

By hand: open a song in the studio, let the command line store a new version of main, then use both commands before the window has followed.
