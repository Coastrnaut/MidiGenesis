# Research: MG-1709 plan size limit parity

## Which limit

- Decision: 262144 bytes (256 KiB).
- Rationale: MCP clients already see 262144 in the `mgl.validate` and `mgl.format` schemas; the CLI's 16 MiB is its
  generic read cap (`kMaxInputBytes`), never a documented plan limit. 256 KiB plans are far above any plan in the
  examples, fixtures or experiments (the largest example plan is a few KiB).
- Alternatives: 1 MiB (would need the MCP server message limit of 1 MiB to carry JSON escaping overhead, so plans near the
  limit could not reach the tool at all); 16 MiB (cannot travel over MCP).

## Bytes or characters

- Decision: bytes of UTF-8 text on both sides.
- Rationale: the CLI sees a file of bytes; JSON-schema `maxLength` counts characters, which is why MCP and CLI disagreed
  on multi-byte plans. Counting bytes in the tool and raising the schema bound removes the mismatch.

## Where the shared definition lives

- Decision: header-only `include/midigenesis/core/plan_size.h`.
- Rationale: both `midigenesis` and `mg_mcp` link mg_core; a header needs no CMake source list change and stays Qt-free.
  `src/mgl` (the language) is owned by another slot and is not touched.

## Exit code on the CLI

- Decision: 5 (validation), with `error: <message>`.
- Rationale: the file was readable; the plan fails a rule of the command, like other plan validation refusals.
- Alternative: 3 (I/O), today's code for an over-cap read; rejected because the size is a plan rule, not an I/O failure.

## How the MCP half runs in the test

- Decision: the in-process `builtinRegistry().call`, which validates the input schema before the handler, as the server
  does.
- Rationale: the same pattern as `mcp.chart_cli_parity` (MG-3634); a plan of 262145 bytes fits in one MCP message, so the
  stdio transport adds nothing for this question.
