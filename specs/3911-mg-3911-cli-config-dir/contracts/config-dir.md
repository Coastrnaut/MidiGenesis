# Contract: `CLAUDE_CONFIG_DIR` in factory runs

| Place | Set, same folder | Differs from the consent (set against not set included) | Relative path |
|---|---|---|---|
| `factory consent` | recorded; prints `Claude Code config folder: PATH` | recorded anew: this is how a person changes the login | `factory.config_dir_invalid`, exit 2, nothing written |
| `factory run`, `rerun`, `--detach` | goes on | `factory.config_dir_changed`, exit 2, nothing started | `factory.config_dir_invalid`, exit 2 |
| `factory interleave` | goes on | same code, checked for every run before the first send | same |
| before each send; after a wait | goes on | the run pauses with `factory.config_dir_changed`, exit 4 | cannot happen after the start |

Mock arms are not checked. The value goes unchanged to Claude Code for sends and for `-p /usage`; an empty value is not
passed. An API-key variable refuses as before (`cli.usage.api_key_set`, `cli.api_key_env`).
