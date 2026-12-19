# Contract: idea clips into a form

## `arrange::resolveClips(ws::WorkspaceService&, const std::vector<IdeaClip>&)`

Reads each clip's version: a `rev_` id, else a named version, else a branch head. Errors: `arrange.clip_unknown`,
`arrange.clip_range` (startBar < 0, bars outside 1..64, range past the version's last bar), duplicate ids
(`arrange.clip_unknown`). Writes nothing.

## `arrange::arrangeClips(const Composition& head, const std::vector<ClipSource>&, const std::vector<FormSlot>&)`

- Slot i starts at bar sum(bars of slots < i); its section has the slot's type, the given name or "<Type> <n>" (n counts
  that type), startBar and the clip's bars.
- Notes of each clip track starting in the clip range move by (section start tick - clip start tick); a note past the clip
  end is shortened to it (counted). Chords starting in the range move the same way. Tracks matched by stable id; a clip
  track missing from the head is added with the clip's settings and no other notes.
- Head tempo, key, metre and track settings kept; head notes, chords and sections replaced.
- `form`: letter per distinct clip by first use.
- Errors: `arrange.form_empty`, `arrange.form_limit` (> 64 slots or > 1,024 bars), `arrange.clip_unknown` (slot names no
  clip), `arrange.clip_meter` (a clip bar's metre differs from the head's metre at bar 0, or the head changes metre).

## `arrange::storeClipArrangement(ws::DocumentBridge&, std::string_view baseToken, const ClipArrangement&)`

One manual_edit version by the person, reason "arrange clips: form <letters>"; bridge refusals store nothing.

## Test

`backlog.cap_0223.ac02_clips_arranged_into_form` prints `clip_form_check: OK`.
