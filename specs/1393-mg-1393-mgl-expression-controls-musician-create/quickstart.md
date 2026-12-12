# Quickstart: pressure and MPE (MG-1393)

1. Compile the MPE example of docs/lab/reference/mgl/README.md with `--project mpe.mgproj`.
2. `midigenesis analyze mpe.mgproj` lists one zone with two voices under `expression`.
3. Change a pressure value to 200: `midigenesis mgl validate` refuses it with `mgl.sem.range`.

Test: `ctest -R backlog.cap_0103` (run deferred to the final test run).
