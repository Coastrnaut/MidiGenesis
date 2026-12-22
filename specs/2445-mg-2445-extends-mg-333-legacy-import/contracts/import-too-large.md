# Contract: `ws import` too-large refusal (MG-2445)

Command: `midigenesis_ws import SOURCE --into DIR [--journal FILE] [--json]`

When SOURCE is a project file over 256 MiB:
- exit 5; error code `ws.import.too_large`;
- message: "The project file is larger than 256 MiB, the most a project file may hold; nothing was imported."

When the song read from SOURCE (any format) is over 64 MiB once stored:
- exit 5; error code `ws.import.too_large`;
- message: "The song is larger than 64 MiB once stored, the most one song may hold; nothing was imported."

In both cases: no directory path in stdout or stderr (text or `--json`); DIR does not exist afterwards, or stays empty
if it existed empty; SOURCE and any `--journal` file are unchanged.

Under both limits: unchanged from MG-333 (exit 0, same stored song).
