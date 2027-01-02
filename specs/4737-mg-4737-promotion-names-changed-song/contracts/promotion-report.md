# Contract: what a promotion says about the song since the draft (MG-4737)

## Report fields

The report of a promotion (MCP `song.promote`, `midigenesis_ws promote --json`, `studio branch promote`, `report` of `studio proposals
accept`) gets these fields, each only when it is not empty. Merge reports do not change,
not even for tracks on the percussion channel.

| Field | Content |
|---|---|
| `interference` | MG-1240 findings: kind, track, track_name, bars, draft_chords, main_chords, key |
| `stale_parts` | MG-3050 items: track, track_name, from ("draft"), kinds, bars |
| `plan_changes` | names, such as `tempo`, `section Chorus`, `plan added`, `plan removed` |
| `newer_notes` | `since_version` (number), `since_revision`, `parts`: track, track_name, bars, notes |
| `changed_since_draft` | the sentences below, joined with a space |

The text output of `midigenesis_ws promote` prints the same text on one line, in the preview, after a refusal for conflicts and after applying.

## Sentences

1. The song's chords have changed since this draft was written; its notes may not fit in: Bass (bars 3-4). (existing)
2. Look at these parts again: Lead, bar 9 (key). (existing)
3. The song's plan has changed since this draft was written: tempo, section Chorus. (new)
4. This draft takes out newer notes of the song: Lead, bars 3-4 (2 notes). It has none of the changes made to the song's notes since version 3. (new)

Sentence 4 comes first when there are several, because it is about lost work.

## Window

The same sentences, translatable. Each list names at most 5 items and counts the rest. Shown in: the question of Promote draft and its result,
the question of Promote candidate, the preview text of Accept part, the question of the A/B panel.

Run controls, when the draft has changed while the question was open (code `ws.service.stale`, nothing is written):

"Not promoted: the draft has changed since the question was shown; nothing was promoted, promote again to see what is new."

A song that changed meanwhile is asked about with MG-5308's question. `promoteDraft` itself refuses both in the same words ("the song").
