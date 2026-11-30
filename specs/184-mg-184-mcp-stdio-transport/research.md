# Research: MG-184 MCP stdio transport

Facts from the MG-182 record (`docs/mcp/protocol.md`, pages accessed 2026-11-30).

## D1 Framing and I/O
- **Decision**: read stdin in binary chunks, split on `\n`, strip one trailing `\r`, skip empty lines; write each response with
  one `fwrite` + `\n` + `fflush`; stdin/stdout in binary mode on Windows so no CRLF translation touches stdout.
- **Rationale**: P5 newline-delimited messages without embedded newlines; text-mode stdout on Windows would insert `\r`.
- **Alternatives**: `std::getline` on `std::cin` (unbounded line allocation for hostile input — rejected).

## D2 Oversized lines
- **Decision**: once a line exceeds 1 MiB the reader drops bytes until the next newline and answers `-32700` with id null.
- **Rationale**: bounded memory (T05), P3 error with unreadable id.

## D3 Logs
- **Decision**: a log sink callback; the executable prints `midigenesis_mcp <level>: <text>` to stderr and flushes. Default
  level info for startup/shutdown lines; `--verbose` adds per-request debug lines; `--quiet` errors only.
- **Rationale**: P5 (stderr logging allowed, stdout only messages); P10 (Desktop captures stderr in `mcp-server-NAME.log`).

## D4 Dual-era dispatch
- **Decision**: `initialize` → legacy path; otherwise modern `_meta` wins per request; without `_meta` legacy semantics apply only
  after initialize; `ping` always works; `server/discover` only with modern metadata.
- **Rationale**: P2 dual-era server selection rules; MG-182 clarification.

## D5 Shutdown
- **Decision**: exit 0 at stdin EOF (after answering a final unterminated line) and when stdout writes fail.
- **Rationale**: P5 "Servers SHOULD exit promptly when their standard input is closed"; P7 stdio shutdown.

## D6 Golden fixtures
- **Decision**: golden outputs produced once by the implementation and **reviewed line by line** against the protocol record
  before commit; structural checks in the CMake script are independent of the goldens.
- **Alternatives**: hand-writing every expected byte of the tool list (error-prone; the review gives the same assurance).
