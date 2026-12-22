# Contract: pickup rule for move and duplicate (MG-3009a)

`previewSectionEdit(song, r)` with `r.pickups == PickupRule::LeadsInto` and `r.notes == FollowSection`:
- Move: pickup notes into the moved section end up in the last beat before its new start. Pickup notes into the section that started at the old end bar end up in front of that section's new start.
- Duplicate: the copy is preceded by a copy of the pickup into the original; the section after the copy keeps its own pickup in front of it; the original is unchanged.
- Bar 1: the notes that cannot precede tick 0 are left out and counted in `pickupsDropped`, with a notice.
- Locks: unchanged rules (section.locked when a locked note moves).
- `r.notes == StayInPlace`: the pickup rule has no effect.
- With `r.pickups == ByOnset` (the default) the result and summary are byte-identical to the MG-437 result for every request.

Tests (mg_core_tests section_edit_check):
- `core.section_edit` keeps passing unchanged (default rule).
- `backlog.cap_3009.ac01_pickup_and_return_kept`: fixture intro/verse/chorus/bridge with melody pickups into chorus and bridge; move chorus before verse; duplicate chorus; bar-1 move. Planted: the same checks run with ByOnset must fail (the check asserts they do).
