# Contract: studio smf diff --what layers (MG-3335)

`studio smf diff --a A.mid --b B.mid --what layers [--json]` replies with mg.smf.diff/1. The reply has:
- schema, what, inputs;
- identical;
- outcome: identical or different;
- layers: an mg.smf.layers/1 object (see data-model.md).

Rules:
- `outcome` is `identical` exactly when `layers.layer_outcome` is `identical`.
- Every text (meta 0x01) that begins with "mg:" counts as notation.
- `--events` and `--drop-report` with layers: exit 2, studio.usage.events and studio.usage.drop_report, as today.
- An unknown `what`: exit 2, studio.usage.what, with the message "--what must be events, notes, maps or layers".
- Unreadable files: exit 3, as today.
- Every other `what` reply: byte-identical to today.
- `layers.order_unknown`: a list of `{channel, tick, bar, beat, offset}`, usually empty: places where one channel is used by two
  tracks at one tick and the two files differ in it, so no order is defined (FR-004b). It doesn't change the outcome.
- `layers.not_compared`: always `["release_velocity", "end_of_track", "time_signature_clocks", "unmatched_note_off",
  "note_off_order", "sysex_order"]`. `identical` holds apart from these.
- A note that never ends has the value `[channel, pitch, start, null, velocity]`.
- A changed order within a tick is one `changed` entry of the programs layer (when a program or bank in force differs) or the
  controllers layer (every other value); `a` and `b` are the events of that track, channel and tick in file order.
