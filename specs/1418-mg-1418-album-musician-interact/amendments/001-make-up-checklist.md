# Amendment 001: requirements gaps found by the make-up checklist (2026-12-13)

Found by `checklists/make-up.md` (CHK005-CHK009, CHK012) during the Spec Kit make-up run the lead asked for on
2026-12-13 01:09. They state what the code already does; the gated spec text is left as it was and this amendment
adds to it.

- **FR-007 (corrected, CHK007)**: the user profile ranks the orders; it does not filter them. Each order's profile
  breaks (adjacent pairs outside a band) are weighted above every relation and seam count, so whenever an order meets
  every band the chosen order does; when none does, the order with the fewest breaks is chosen and `user_profile`
  lists its breaks (`chosen_breaks`) with `chosen_meets_bands` false. The words "keep only orders whose adjacent pairs meet the profile's seam bands" in FR-007 are
  replaced by this.
- **FR-006/FR-007 (CHK008)**: "analysis and CLI lanes: requested" is superseded by the 2026-12-12 amendment: the report
  label, the user profile and `song-from-source` were built in this feature (tasks T013-T015).
- **AC-3 refusals (CHK005)**: a file that cannot be read, or is larger than 64 KiB, is refused with `studio.io.album`;
  `ws.album.order_profile_file` refuses a file that is not valid JSON, a schema
  other than `mg.album.order_profile/1`, a name outside 1..64 characters, a missing `bands` object, a band name other
  than `energy_step`, `tempo_ratio`, `key_distance`, a band that is not `[low, high]` of finite numbers with
  low <= high, and a profile with no band.
- **AC-2 refusals (CHK006)**: `song-from-source` refuses a malformed plan with exit 5 and `[song_from_source.bad_plan]`
  naming the field (not an object with a `sections` array, unknown role, bad `channels`, `additive_groups` or
  `hats_per_unit`).
- **Contract (CHK009)**: in the relations report the key is written only on a marked seam (`"intended": true` with
  `intended_note`), as AC-1 of the 2026-12-12 amendment says; the contract's "`true|false`" per seam is superseded.
- **SC-005 (new, CHK012)**: for a planted album where exactly one order meets every band of a user profile, the chosen
  order is that one and `user_profile` gives `chosen_meets_bands` true and no `chosen_breaks`; with an unmeetable band
  `chosen_meets_bands` is false and every break is listed. Covered by `cli.studio.album_sequence_user_profile`
  (tests/cli/studio/album_export/studio_album_export_check.cpp; written, not run).
