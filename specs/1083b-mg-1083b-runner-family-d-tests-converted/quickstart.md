# Quickstart: MG-1083b

From the slot root, through the tokens:

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b
   cmake --build --preset agent-ninja-release -j 8 & call exit %^errorlevel%"`
2. Tests: same wrapper with `-DPOOL=test` and `ctest --preset agent-ninja-release -R
   "^^governance\.(r6_deviation_^|r6_runner_refuses_unvalidated_method^|r8_python_census)" -j 8 --timeout 900`.

Expected: `r6_deviation_planted: OK checks=N`, `r6_deviation_report: OK checks=N`,
`r6_runner_refuses_unvalidated_method: OK checks=N`, `python census: OK (...)`.
Evidence: evidence/*.assertion-map.md, evidence/side-by-side.txt, evidence/mutation-log.txt.
