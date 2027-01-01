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
- `layers.order_unknown`: a list of `{channel, tick, bar, beat, offset}`, usually empty. A place is listed when two tracks that use one
  channel at one tick conflict there (FR-004b, a to d), in either file, and the tracks and their events don't stand in the same order in
  both files. A place where SysEx stands in another order is listed too, with channel -1 (FR-004e). One entry is enough that the outcome
  isn't `identical`: without a heard change it is `order_unknown`.
- `layers.not_compared`: always `["release_velocity", "end_of_track", "time_signature_clocks", "unmatched_note_off",
  "note_off_order"]`. `identical` holds apart from these. `note_off_order` is the order of note-offs
  among themselves and against a note-on of another pitch; the second can be heard on a sound that plays one voice (mono).
- A note that never ends has the value `[channel, pitch, start, null, velocity]`.
- A changed order within a tick is one `changed` entry of the programs layer (when a program or bank in force differs), the notes
  layer (a note-off and a note-on of one key changed places) or the controllers layer (every other value); `a` and `b` are the events of that channel and tick that both files have, in
  file order; with several tracks on the channel, all of them in the order of the tracks, and `track` is the first that differs.
