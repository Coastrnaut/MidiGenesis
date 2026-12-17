# Quickstart: verify MG-3634

From a slot or the main checkout, through the test token (CLAUDE.md slot rules):

```
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release -j 8 & call exit %^errorlevel%"
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- cmd //c "start /belownormal /wait /b ctest --preset agent-ninja-release -R ^mcp\.chart_cli_parity$ -j 8 & call exit %^errorlevel%"
```

Expected: `chart_cli_parity_check: OK`. Failures print `PARITY FAIL <what>`. The work folder
`build/.../tests/chart_cli_parity` keeps every CLI output (`NAME.out`, `NAME.err`, `NAME.rc`) and `catalog-mcp.json`.
