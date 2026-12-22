# Contract: standard-input request read (MG-2215)

Applies to `midigenesis_ws command DIR --request -`, `midigenesis_ws studio ... --request -` and
`midigenesis_studio_core studio ... --request -`.

- The command reads at most 1,048,576 bytes plus one. On the byte after the limit it stops reading and refuses:
  `ws.command.size`, exit 4, "the request is larger than 1 MiB; nothing was executed".
- The command waits at most 30 seconds from the start of the read for end of input. Then it stops and refuses:
  `ws.command.timeout`, exit 4, "the request did not arrive on standard input within 30 seconds; nothing was executed".
- In both cases no workspace, lock or song file is opened or changed, and the process ends promptly.
- `--request FILE` is unchanged. Requests within both limits behave exactly as before.
- With `--json` (always for `command`), the refusal is the usual envelope / error document with the code above.
