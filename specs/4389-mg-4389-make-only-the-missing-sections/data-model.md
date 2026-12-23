# Data model: MG-4389

**Event** `compose.time_stopped` in the song's store; subject: the song. Payload:

| Field | Meaning |
|---|---|
| schema | `mg.compose_stop/1` |
| branch, revision, hash | the draft that holds the written parts, as it was at the stop |
| record | hash of the blob below |
| continued_from | the draft that this run continued, when it did |

**Blob**: `mg.compose_stop.record/1`

| Field | Meaning |
|---|---|
| request | the request as `requestToJson` writes it, defaults included; the reference study is stored like any other |
| planned_song_sha256 | fingerprint of the whole planned song |
| made_by | `built_in` or `ai` |
| remaining | the parts that the time limit left, in plan order: section, track, from_bar, to_bar, stage, key |
| missing_otherwise | parts missing for another reason, with reason and code |
| time_limit_ms | for the text only |

**Event** `compose.continued`, in the same store, after a continuation: the stopped draft and its hash, the new draft and its hash. It answers "was this draft continued already?"; it counts only while the new draft exists and the stopped one is unchanged.

**States of a stopped draft**

| Draft | `--continue` |
|---|---|
| as at the stop | writes the remaining parts |
| edited, same form, the parts empty | writes them; the edits stay |
| edited, notes in a missing part | writes the others, names this one |
| edited, other form | refused |
| continued already, unchanged | nothing is written, the result is named |
| stopped again | the new draft has its own record; the old one stays as it was |

**Section hash** (tests): SHA-256 over the section's chords and, track by track, over all its notes with start, length, pitch, velocity and number.
