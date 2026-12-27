# Contract: studio smf diff --what layers (MG-3335)

`studio smf diff --a A.mid --b B.mid --what layers [--json]` replies with mg.smf.diff/1. The reply has:
- schema, what, inputs;
- identical;
- outcome: identical or different;
- layers: an mg.smf.layers/1 object (see data-model.md).

Rules:
- `outcome` is `identical` exactly when `layers.layer_outcome` is `identical`.
- The song-mark prefixes counted as notation are "mg:chord ", "mg:role " and "mg:key ".
- `--events` and `--drop-report` with layers: exit 2, studio.usage.events and studio.usage.drop_report, as today.
- An unknown `what`: exit 2, studio.usage.what, with the message "--what must be events, notes, maps or layers".
- Unreadable files: exit 3, as today.
- Every other `what` reply: byte-identical to today.
