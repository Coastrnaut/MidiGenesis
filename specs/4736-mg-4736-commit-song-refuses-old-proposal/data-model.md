# Data model (MG-4736)

No field is added. The fields that decide:

| Item | Field | Meaning |
|---|---|---|
| Proposal (`SongProposal`) | `id` | `q_` and 32 hex digits |
| | `baseToken` | the song revision the proposal was made on; set by `revise_song`, never changed |
| | `envelope` | the whole song after the change |
| Song (`SessionSong`) | head of the branch `writing` | the song's current revision |

Rule: a proposal can be committed only while `baseToken` equals the song's current revision.

States of a proposal: made (kept) -> committed (removed). A refusal changes no state. Once the song has moved on, an older proposal stays
kept and can no longer be committed; it goes when the session closes.
