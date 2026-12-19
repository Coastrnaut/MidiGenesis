# Contract: transmitted bytes and the factory transmit check (MG-3719)

## Composition rule (shared)
`cliTransmittedText(system, stdin)`:
- system empty: the bytes are `stdin` exactly.
- otherwise: `system` + `"\n\n"` + `stdin`, with no trimming of either part.

Users: the CLI invoker's `checkTransmitted` argument (system = the `--system-prompt` value on the built command line),
the factory CLI route's expected bytes (system = planned `system.txt`, stdin = planned `request.txt`), and the studio
preview's `transmittedText()` (its `outboundSha256`).

## Factory transmit check
- Equal bytes: the send proceeds.
- Any difference: refused, `factory.transmit_mismatch`, kind PolicyRefused, message "the bytes about to be sent differ
  from the planned request; nothing was started". The program is not started.

## Record facts (CLI route)
- `reached_model` = the program started.
- `model_served` = the model the stream reported, else `""`.
- Refused before the start: usage 0/0.

## Dry run (`factory plan`)
When cell 1 has a system text, before the outbound block:
```
cell <N> system text (exact bytes, between the lines):
-----
<system text>
-----
```
