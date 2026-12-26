# Quickstart: MG-1204 validation

Through the test token (`cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- …`):

1. `ctest --preset agent-ninja-release -N -R "client_cli_parity|authored_replay|test_review_hub"`: 8 shards plus test_review_hub.
2. `ctest --preset agent-ninja-release -R "^cli\.(r6_studio_client_cli_parity|r6_operator_authored_replay|(studio_client_cli_parity|operator_authored_replay)\.shard[234])$" -j 24`:
   8 OK lines; sum the counts (evidence/counts.md) against one unsharded run (`-DSHARD` absent, `cmake -P` by hand).
3. ×20: add test_review_hub, test_levels, test_role_views_dock, test_ab_audition; `--repeat until-fail:20 -j 24`
   with a build or gate on the machine → evidence/repeat-20.md.
4. Planted: temporarily add a `problem()` for each shard's first case/unit; all 8 shards fail → evidence/planted.md; revert.
