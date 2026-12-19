# Quickstart: MG-3750

```sh
midigenesis chart-morph --help            # usage: / two lines / exit codes: ; exit 0
midigenesis chart-morph                   # stderr: error + the block; exit 2
midigenesis chart-morph --catalog | awk '{print length}' | sort -n | tail -1   # <= 4096
ctest --preset agent-ninja-release -R cli.help_output
```
