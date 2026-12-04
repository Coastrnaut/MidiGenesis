# Contract: structural MCP stdio golden (tests/cmake/mcp_stdio_test.cmake)

Variables: EXE, INPUT (required); SERVER_ARGS (`|`-separated), VERSION, EXPECTED, EXPECT_LINES, EXPECT_EXIT,
MIN_STDERR_LINES, MAKE_OVERSIZED (unchanged meaning); TOOLS_CATALOG (catalogue golden; required when EXPECTED contains a
tools line), HEADER_DIR (include root; enables hash masking), WRITE_EXPECTED / WRITE_TOOLS (write mode).

Compare mode outcome: `message(STATUS "mcp stdio: ...")` and exit 0, or `FATAL_ERROR` naming one of: shape violation
(line N ...), `line N differs`, `tool catalogue differs: added [...] removed [...] changed [...]`, missing header constant.
Write mode: same shape checks, then writes files and prints `mcp stdio: wrote <lines> lines, <tools> tools`.
