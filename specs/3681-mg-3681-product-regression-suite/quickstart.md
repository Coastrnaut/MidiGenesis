# Quickstart: validate MG-3681

1. Release build (agent preset, build token, below normal, `-j 8`).
2. `ctest --preset agent-ninja-release -R "^regress\."`: all pass (join_first_pass, credit_only, short_evidence,
   term_set, silent_140, length_141, route_fallback, labels).
3. Targeted set: `ctest --preset agent-ninja-release -R "^(cli|core)\.factory_|chart_headroom|analysis\.must_sound_"`.
4. `regress.labels` also proves SC-002: every guarded ctest runs in test-product.
5. SC-003 (by hand, never committed): revert the joined-reply condition in src/orchestration/factory_post.cpp, rebuild,
   and `regress.join_first_pass` fails ("joined reply: first_pass=ON"); restore it.
6. Read contracts/cases.md: every case has one status (SC-001).
