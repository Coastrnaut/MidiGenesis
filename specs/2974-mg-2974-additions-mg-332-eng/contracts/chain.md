# Contract: cli.ws.mg2974_offline_chain

Invocation: `cmake -DWS=<midigenesis_ws> -DWORK=<folder> -P tests/cli/ws_mg2974_offline_chain.cmake`.
Exit 0 and a last line `mg2974 offline chain: OK 11 steps, 2 refusals` when every row of data-model.md holds; otherwise
`FATAL_ERROR` naming the step, its exit code and the first 400 characters of its output.
