# Data Model: MG-3014

## ProposalChange (computed, never stored)

| Field | Type | Rule |
|---|---|---|
| kind | notes \| sound \| both \| other \| nothing \| unknown | FR-002 |
| notes | count | added + removed + moved + modified notes of the diff |
| sound_tracks | list of {track id, fields} | tracks whose changed fields include a sound field; fields sorted |
| other | list of names | those that apply among chords, constraints, locks, plan, renumbered_notes, sections, song, source_route, track_groups, track_names, tracks, unnamed, written_by; sorted |
| song_fields | list of names | changed song settings: key, key_changes, meters, ppq, setting:<name>, tempos, title; sorted |
| reason | text | only when kind is unknown: "no base version", "candidate unreadable: <code>", "base unreadable: <code>" |
| base | revision id | the base used |

Classification: notes>0 and sound_tracks empty -> notes; notes==0 and sound_tracks non-empty -> sound; both non-empty -> both;
both empty and other non-empty -> other; both content hashes equal -> nothing; hashes differ and nothing named -> other with "unnamed"; read failure -> unknown.

## Proposal decision (existing)

`state` (staged | accepted | rejected) and `accepted_revision`, from the latest studio.proposal.* event; unchanged.
