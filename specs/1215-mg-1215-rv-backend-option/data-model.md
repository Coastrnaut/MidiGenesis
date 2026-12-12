# Data model: MG-1215

## CliBackend (run settings, in memory)
program, programArgs (mock), loopProgram/loopProgramArgs (mock), bridgeProgram/bridgeArgs (mock), cliVersion,
binarySha256, authMode, preflightLine, cellSeconds (MG-1217), loopTurnBudget (optional), mock.

## Result record additions (`result.json`)
- `backend`: "api" | "cli" (every fullsong/aisong record; dry plans too)
- `loop_turn_budget`: int, `turns_counted_by`: "api" | "cli" (runs with tool loops)
- `cli` (CLI runs): `program` (file name only), `binary_sha256`, `cli_version`, `auth_mode`, `isolation`
  {flags, variables}, `cells` (count), `arm: "cli"`, `mock`

## CLI cell record (`cli-cells.jsonl`, schema `mg.rv.cli_cell/1`)
`schema`, `kind` ("request" | "loop"), `key` (window/role label), `backend: "cli"`, `mock`, `cli_version`,
`binary_sha256`, `auth_mode`, `isolation`, `cli_divergences`, `attempt`, `utc`; request cells add `cell` (the MG-1208
cell record); loop cells add `loop` (the MG-1212 record: argv with prompt hashes, stop, turns, census,
`loop_turn_budget`, `turns_counted_by`) and `loop_budget_pair`.

## Wire event
`{"event":"backend","backend":"api|cli","utc":...}` once per run before the first send.
