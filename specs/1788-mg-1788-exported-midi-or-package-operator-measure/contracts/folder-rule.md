# Contract: the export folder rule

For the five commands in data-model.md:
1. Missing folders of the destination are created (no flag), unless `--dry-run`.
2. Created folders are removed again when the export fails.
3. An existing destination is refused with exit 7 and the listed code, unless `--overwrite` (where offered); production MIDI is
   never replaced.
4. A folder that cannot be created: exit 3 (`ws.cli.io` / `studio.io.output`), nothing left behind.
