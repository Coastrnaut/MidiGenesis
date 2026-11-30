# Data model: MG-198

## HostConfigRequest

| Field | Type | Rules |
|---|---|---|
| host | enum claude-code, mcp-json, claude-desktop, all | required |
| name | string | `^[A-Za-z0-9_-]{1,64}$`, default `midigenesis` |
| exe | string | absolute Windows path (`X:\...`), no `"`, no control characters |
| roots | list of string | each absolute, same character rules; order kept |
| grants | list of string | each in `launchGrantable()` (candidate.write, export.render); order kept, duplicates removed |
| scope | enum local, project, user | Claude Code only, default local |

## HostConfigOutput

| Field | Content |
|---|---|
| text | stdout text: sections per host, each with a heading comment line, the command or JSON, and notes |
| warnings | stderr lines (build-tree executable, no roots) |
| error | `mcp.hostconfig.*` code + message (bad_host, bad_name, relative_path, bad_path, bad_grant) |

## Host tool name

`mcp__` + name + `__` + tool name with every character outside `[A-Za-z0-9_-]` replaced by `_`; must be <= 128 characters.
