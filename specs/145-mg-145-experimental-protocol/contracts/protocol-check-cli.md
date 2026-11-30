# Contract: scripts/protocol_check.py
- `python -I scripts/protocol_check.py check [--root DIR]` → exit 0 clean; 1 with `PROTOCOL <where> <problem>` lines; 2 IO/JSON error.
- `python -I scripts/protocol_check.py freeze VERSION [--root DIR] [--by NAME]` → records sha256 and status frozen in index.json; exit 1 `REFUSED already frozen` if frozen, or if the version fails `check`.
- `python -I scripts/protocol_check.py manifest FILE [--root DIR]` → exit 0 valid; 1 `MANIFEST <field> <problem>`.
