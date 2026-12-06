# Contract: cli.r6_journeys

- Command: `cmake -DWS=<midigenesis_ws> -DMCP=<midigenesis_ws_mcp> -DLEGACY=<midigenesis> -DREPO=<repo> -DWORK=<dir> [-DUPDATE_GOLDENS=ON] -P tests/journeys/r6/journeys.cmake`
- Success line: `r6_journeys: OK (cli <n> steps, mcp <m> steps, cross-path 4/4, provider calls 0 in 2/2 reports, self-test 1/1 planted rejected)`.
- Failure: `error: journey <j> step <s> ...` lines then FATAL `r6_journeys: FAILED (<k>)`.
- Golden format: see plan.md "Goldens and update path".
