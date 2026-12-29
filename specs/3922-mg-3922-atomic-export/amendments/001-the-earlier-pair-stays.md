# Amendment 001: a part clip's earlier pair stays until the new one is complete (MG-3922)

Status: draft. Written 2026-12-25 (66f0feb5fa), never joined; taken over by meaning onto newer code on 2026-12-29. Not built or run yet.

## Why

`score part-clip` writes two files that belong together, NAME.mid and NAME.wav. T004 put each on the atomic writer, but the pair was not
safe: when the second file failed, the new NAME.mid was removed, and with it the clip of an earlier export of the same part. The person was
left with the old sound file alone. FR-001 (the target keeps its old bytes) did not hold for this export; T004 and the converge table's
FR-005 row were ticked from the change to the writer, and no test exported a clip twice.

## Requirements

- **FR-007**: A part clip's two files MUST both be complete under working names before an earlier file is replaced. When any step fails, the
  earlier pair MUST stay byte for byte, or, in a folder without one, no file MUST remain. The message MUST say that no file was changed.
- **FR-008**: When even putting the earlier clip back fails, its copy MUST stay, and the message MUST name the file that holds it. A working
  name never overwrites a file that is already there.
- **SC-004**: At each failing step of a second export (sound file not written, sound file not replaced, a write-protected sound file), both
  earlier files are identical and the folder holds the same names.

- **FR-009**: The copy of the earlier clip MUST be on the disk before NAME.mid is replaced. An earlier NAME.mid that can't be looked at MUST
  refuse the export; it is not the same as no earlier clip.
- **FR-010**: After an export that was cut off, the next export of the clip in that folder MUST name each file that was left beside the
  pair, and leave it there, whether that export succeeds or fails.

Limit: a program that ends between the two replacements leaves the new NAME.mid, the old NAME.wav, the earlier clip as `NAME.mid.old-part`
and the new sound file as `NAME.wav.new-part`. Nothing is lost, but the pair is mixed, and nothing tells the person before the next export of
this clip. Another export of the same clip that runs at the same moment is named as cut off as well.

## Tasks

- [ ] A001 writePartClip: both files under working names, the earlier clip put back when the second replacement fails (FR-007, FR-008)
- [ ] A002 Test `backlog.cap_0502.part_clip_pair_kept` (SC-004)
- [ ] A003 FR-009: the copy through the atomic writer; an error while looking for the earlier clip refuses
- [ ] A004 FR-010 and its tests: the same test program (the export ends between the two names) and `cli.part_clip` steps 5 and 6

Red on main: `part_clip_pair_kept` uses names that main does not have, so main fails to compile it, which proves nothing. The fault on old code
is shown by `cli.part_clip` step 5 (Windows): a write-protected sound file makes the old program remove the earlier clip. The other steps
of `part_clip_pair_kept` have no run on old code that shows their fault.
