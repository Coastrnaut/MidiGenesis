# Data model: MG-1709

- **Plan size limit**: 262144 (bytes of UTF-8 plan text). One constant, read by the CLI and the MCP tools.
- **Plan size refusal**: code `mgl.plan_too_large`; message
  `the MGL plan is N bytes; the limit is 262144 bytes (256 KiB); shorten the plan or split it into sections`
  (N = the plan's size in bytes, decimal). Issued when N > 262144; never when N <= 262144.
- **Parity case** (test only): name, plan bytes, CLI outcome (exit code, error line), MCP outcome (isError, first text
  line). Cases: at-limit (262144), over-limit (262145), multibyte (262146 bytes in 87382 characters).
