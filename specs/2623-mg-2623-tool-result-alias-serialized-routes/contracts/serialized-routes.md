# Contract: withheld names on the wire (MG-2623)

| Route | Bytes inspected | Names withheld (default) | Names shared |
|---|---|---|---|
| Claude Messages | messages body | no "alexandra", no "marta"; "lead 1", "drums 1" present | names present |
| Local chat completions | chat body | same | names present |
| Claude Code program | none (refuses tool turns: cli.unsupported_request) | n/a | n/a |
